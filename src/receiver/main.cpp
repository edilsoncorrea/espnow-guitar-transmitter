// Guitar receiver: ESP-NOW -> jitter buffer -> AES-CTR decrypt -> PCM5102A DAC.
//
// - The ESP-NOW callback only validates and stores packets (still encrypted)
//   in a small ring buffer indexed by sequence number.
// - The audio task is paced by the DAC clock: every i2s_channel_write() blocks
//   until there is room, so it consumes exactly one frame per frame period.
// - Missing packets are concealed by repeating the last frame with a fade.
// - The two boards' crystals never run at exactly the same speed, so the
//   buffer slowly fills or drains. The audio task watches the average fill
//   level and drops or repeats a single sample now and then to stay on target.

#include <Arduino.h>
#include <atomic>
#include <driver/i2s_std.h>
#include "config.h"
#include "protocol.h"
#include "audio_crypto.h"
#include "radio.h"

// ---------------------------------------------------------------------------
// Jitter buffer, shared by the ESP-NOW callback (Wi-Fi task) and the audio task
// ---------------------------------------------------------------------------

static_assert((JITTER_SLOTS & (JITTER_SLOTS - 1)) == 0, "JITTER_SLOTS must be a power of two");

struct Slot {
    uint32_t seq;
    bool full;
    AudioPacket pkt;
};

static Slot s_slots[JITTER_SLOTS];
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static uint64_t s_session = 0;
static bool s_have_session = false;
static uint32_t s_newest = 0;           // newest sequence number received
static bool s_have_packet = false;
static volatile bool s_resync = false;  // set when a new transmitter session starts

static uint8_t s_locked_mac[6];
static bool s_mac_locked = false;

// Statistics
static std::atomic<uint32_t> s_received{0};
static std::atomic<uint32_t> s_played{0};
static std::atomic<uint32_t> s_concealed{0};
static std::atomic<uint32_t> s_adjust_drop{0};
static std::atomic<uint32_t> s_adjust_insert{0};
static volatile bool s_playing_flag = false;

static bool mac_allowed(const uint8_t* src) {
    static const uint8_t zero[6] = {0};
    if (memcmp(TRANSMITTER_MAC, zero, 6) != 0) {
        return memcmp(src, TRANSMITTER_MAC, 6) == 0;
    }
    // No MAC configured: lock onto the first valid transmitter after boot.
    if (!s_mac_locked) {
        memcpy(s_locked_mac, src, 6);
        s_mac_locked = true;
    }
    return memcmp(src, s_locked_mac, 6) == 0;
}

static void on_recv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
    if (len != (int)sizeof(AudioPacket)) return;

    AudioPacketHeader h;
    memcpy(&h, data, sizeof(h));
    if (h.magic != PACKET_MAGIC || h.version != PACKET_VERSION) return;
    if (!mac_allowed(info->src_addr)) return;

    portENTER_CRITICAL(&s_mux);
    if (!s_have_session || h.session != s_session) {
        // Transmitter rebooted (new session): start over.
        s_session = h.session;
        s_have_session = true;
        s_have_packet = false;
        for (auto& sl : s_slots) sl.full = false;
        s_resync = true;
    }
    bool too_old = s_have_packet && (int32_t)(s_newest - h.seq) >= JITTER_SLOTS;
    if (!too_old) {
        Slot& sl = s_slots[h.seq & (JITTER_SLOTS - 1)];
        memcpy(&sl.pkt, data, sizeof(AudioPacket));
        sl.seq = h.seq;
        sl.full = true;
        if (!s_have_packet || (int32_t)(h.seq - s_newest) > 0) {
            s_newest = h.seq;
            s_have_packet = true;
        }
    }
    portEXIT_CRITICAL(&s_mux);
    s_received++;
}

static bool take_packet(uint32_t seq, AudioPacket* out) {
    bool ok = false;
    portENTER_CRITICAL(&s_mux);
    Slot& sl = s_slots[seq & (JITTER_SLOTS - 1)];
    if (sl.full && sl.seq == seq) {
        memcpy(out, &sl.pkt, sizeof(AudioPacket));
        sl.full = false;
        ok = true;
    }
    portEXIT_CRITICAL(&s_mux);
    return ok;
}

static bool newest_seq(uint32_t* seq) {
    portENTER_CRITICAL(&s_mux);
    bool have = s_have_packet;
    *seq = s_newest;
    portEXIT_CRITICAL(&s_mux);
    return have;
}

// ---------------------------------------------------------------------------
// DAC (PCM5102A) and audio task
// ---------------------------------------------------------------------------

static i2s_chan_handle_t s_tx_chan;
static AudioCipher s_cipher;

// PCM5102A with SCK tied to GND: it derives its clock from BCK with its
// internal PLL, so no MCLK is needed. 32-bit stereo slots, I2S format.
static void dac_begin() {
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = 2;                    // small DMA queue = low latency
    chan_cfg.dma_frame_num = FRAME_SAMPLES / 2;
    chan_cfg.auto_clear = true;                   // play silence if we ever underrun
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &s_tx_chan, NULL));

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = (gpio_num_t)PIN_DAC_BCK,
            .ws = (gpio_num_t)PIN_DAC_LRCK,
            .dout = (gpio_num_t)PIN_DAC_DIN,
            .din = I2S_GPIO_UNUSED,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(s_tx_chan, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(s_tx_chan));
}

static inline int32_t to_slot(float v) {
    if (v > 32767.0f) v = 32767.0f;
    if (v < -32768.0f) v = -32768.0f;
    return ((int32_t)v) << 16;   // 16-bit sample in the top of a 32-bit slot
}

static constexpr int MAX_CONCEALED_FRAMES = 3;    // fade out over 3 frames, then silence
static constexpr int LINK_LOST_FRAMES = 25;       // 50 ms without packets: mute and resync
static constexpr int ADJUST_COOLDOWN = 25;        // frames between drift corrections

static void audio_task(void*) {
    static int32_t out[(FRAME_SAMPLES + 1) * 2];
    static int16_t last[FRAME_SAMPLES];
    AudioPacket pkt;

    bool playing = false;
    int prefill = 0;
    uint32_t next = 0;
    int misses = 0;
    int cooldown = 0;
    bool have_last = false;
    float avg_fill = JITTER_TARGET_FRAMES;

    for (;;) {
        int n = FRAME_SAMPLES;
        float frame[FRAME_SAMPLES];
        bool have_audio = false;

        if (s_resync) {
            s_resync = false;
            playing = false;
        }

        uint32_t newest;
        bool have = newest_seq(&newest);

        if (!playing && have) {
            // Start: let JITTER_TARGET_FRAMES packets pile up before playing.
            playing = true;
            next = newest;
            prefill = JITTER_TARGET_FRAMES;
            misses = 0;
            have_last = false;
            avg_fill = JITTER_TARGET_FRAMES;
        }

        if (playing && prefill > 0) {
            prefill--;
        } else if (playing) {
            if (take_packet(next, &pkt)) {
                AudioPacketHeader h = pkt.header;
                s_cipher.apply(h.session, h.seq, (uint8_t*)pkt.samples, sizeof(pkt.samples));
                for (int i = 0; i < FRAME_SAMPLES; i++) {
                    last[i] = pkt.samples[i];
                    frame[i] = pkt.samples[i] * OUTPUT_GAIN;
                }
                have_last = true;
                have_audio = true;
                misses = 0;
                s_played++;
            } else {
                // Packet lost or late: repeat the last frame, fading to silence.
                misses++;
                if (have_last && misses <= MAX_CONCEALED_FRAMES) {
                    float g0 = 1.0f - (float)(misses - 1) / MAX_CONCEALED_FRAMES;
                    float g1 = 1.0f - (float)misses / MAX_CONCEALED_FRAMES;
                    for (int i = 0; i < FRAME_SAMPLES; i++) {
                        float g = g0 + (g1 - g0) * i / FRAME_SAMPLES;
                        frame[i] = last[i] * OUTPUT_GAIN * g;
                    }
                    have_audio = true;
                }
                s_concealed++;
                if (misses > LINK_LOST_FRAMES) playing = false;
            }
            next++;

            // Drift control: frames waiting in the buffer after this one.
            int32_t fill = (int32_t)(newest - next) + 1;
            avg_fill += 0.02f * ((float)fill - avg_fill);
            if (fill > JITTER_SLOTS / 2) {
                // Far behind (e.g. after a burst): jump back to the target.
                next = newest - JITTER_TARGET_FRAMES + 1;
                avg_fill = JITTER_TARGET_FRAMES;
            } else if (cooldown == 0 && avg_fill > JITTER_TARGET_FRAMES + 0.75f) {
                n = FRAME_SAMPLES - 1;   // drop one sample: buffer drains a little
                cooldown = ADJUST_COOLDOWN;
                s_adjust_drop++;
            } else if (cooldown == 0 && avg_fill < JITTER_TARGET_FRAMES - 0.75f) {
                n = FRAME_SAMPLES + 1;   // repeat one sample: buffer fills a little
                cooldown = ADJUST_COOLDOWN;
                s_adjust_insert++;
            }
            if (cooldown > 0) cooldown--;
        }

        if (!have_audio) {
            for (int i = 0; i < FRAME_SAMPLES; i++) frame[i] = 0.0f;
        }
        for (int i = 0; i < n; i++) {
            int32_t v = to_slot(frame[i < FRAME_SAMPLES ? i : FRAME_SAMPLES - 1]);
            out[2 * i] = v;       // left
            out[2 * i + 1] = v;   // right (same signal)
        }
        size_t written = 0;
        i2s_channel_write(s_tx_chan, out, n * 2 * sizeof(int32_t), &written, portMAX_DELAY);
        s_playing_flag = playing;
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, HIGH);   // off (active low)

    s_cipher.begin(AUDIO_KEY);
    dac_begin();

    if (!radio_begin() || esp_now_register_recv_cb(on_recv) != ESP_OK) {
        Serial.println("ESP-NOW init failed");
        for (;;) delay(1000);
    }

    xTaskCreate(audio_task, "audio_rx", 6144, NULL, configMAX_PRIORITIES - 2, NULL);

    Serial.printf("Guitar receiver ready. MAC %s, channel %d, %d Hz, jitter buffer %d frames\n",
                  WiFi.macAddress().c_str(), WIFI_CHANNEL, AUDIO_SAMPLE_RATE, JITTER_TARGET_FRAMES);
}

void loop() {
    static uint32_t last_rx = 0, last_played = 0, last_conc = 0;
    delay(1000);
    uint32_t rx = s_received, played = s_played, conc = s_concealed;
    digitalWrite(PIN_LED, s_playing_flag ? LOW : HIGH);
    Serial.printf("rx %lu pkt/s, played %lu, concealed %lu, drift fixes -%lu/+%lu, %s\n",
                  (unsigned long)(rx - last_rx), (unsigned long)(played - last_played),
                  (unsigned long)(conc - last_conc), (unsigned long)s_adjust_drop.load(),
                  (unsigned long)s_adjust_insert.load(), s_playing_flag ? "playing" : "waiting");
    last_rx = rx;
    last_played = played;
    last_conc = conc;
}
