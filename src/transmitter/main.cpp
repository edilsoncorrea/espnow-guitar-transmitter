// Guitar transmitter: PCM1808 ADC -> ESP32-C3 -> encrypted ESP-NOW broadcast.
//
// Flow, every FRAME_SAMPLES samples (2 ms with the defaults):
//   1. i2s_channel_read() blocks until the DMA has one frame from the PCM1808.
//   2. Take one channel, keep the top 16 bits of each 24-bit sample.
//   3. Encrypt the samples with AES-128-CTR (nonce = session + seq).
//   4. Send the packet to the broadcast address (no ACK, no retries).

#include <Arduino.h>
#include <atomic>
#include <driver/i2s_std.h>
#include <esp_random.h>
#include "config.h"
#include "protocol.h"
#include "audio_crypto.h"
#include "radio.h"

static i2s_chan_handle_t s_rx_chan;
static AudioCipher s_cipher;
static uint64_t s_session;

// Statistics, printed once per second from loop().
static std::atomic<uint32_t> s_sent{0};
static std::atomic<uint32_t> s_send_errors{0};
static volatile int16_t s_peak = 0;

// PCM1808 in slave mode (MD0 = MD1 = low) with I2S format (FMT = low).
// The ESP32 is the I2S master and drives SCK (MCLK = 256 x fs), BCK (64 x fs)
// and LRCK. Data arrives as 24 bits, MSB first, in 32-bit stereo slots.
static void adc_begin() {
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = 2;               // keep DMA buffering (and latency) small
    chan_cfg.dma_frame_num = FRAME_SAMPLES;
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, NULL, &s_rx_chan));

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = (gpio_num_t)PIN_ADC_MCLK,
            .bclk = (gpio_num_t)PIN_ADC_BCK,
            .ws = (gpio_num_t)PIN_ADC_LRCK,
            .dout = I2S_GPIO_UNUSED,
            .din = (gpio_num_t)PIN_ADC_DOUT,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    std_cfg.clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;

    ESP_ERROR_CHECK(i2s_channel_init_std_mode(s_rx_chan, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(s_rx_chan));
}

static void audio_task(void*) {
    static int32_t raw[FRAME_SAMPLES * 2];   // interleaved L/R, 32-bit slots
    AudioPacket pkt = {};
    pkt.header.magic = PACKET_MAGIC;
    pkt.header.version = PACKET_VERSION;
    pkt.header.session = s_session;
    uint32_t seq = 0;

    for (;;) {
        size_t got = 0;
        if (i2s_channel_read(s_rx_chan, raw, sizeof(raw), &got, portMAX_DELAY) != ESP_OK ||
            got != sizeof(raw)) {
            continue;
        }

        int16_t peak = 0;
        for (int i = 0; i < FRAME_SAMPLES; i++) {
            int16_t s = (int16_t)(raw[2 * i + INPUT_CHANNEL] >> 16);
            pkt.samples[i] = s;
            int16_t a = (s < 0) ? (int16_t)(-(s + 1)) : s;
            if (a > peak) peak = a;
        }
        if (peak > s_peak) s_peak = peak;

        pkt.header.seq = seq;
        s_cipher.apply(s_session, seq, (uint8_t*)pkt.samples, sizeof(pkt.samples));
        seq++;

        if (esp_now_send(BROADCAST_ADDR, (const uint8_t*)&pkt, sizeof(pkt)) == ESP_OK) {
            s_sent++;
        } else {
            s_send_errors++;   // usually a full TX queue: drop this frame, never wait
        }
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, HIGH);   // LED off (active low)

    if (!radio_begin() || !radio_add_broadcast_peer()) {
        Serial.println("ESP-NOW init failed");
        for (;;) delay(1000);
    }

    // The RNG is a true RNG once the radio is running.
    s_session = ((uint64_t)esp_random() << 32) | esp_random();
    s_cipher.begin(AUDIO_KEY);

    adc_begin();
    xTaskCreate(audio_task, "audio_tx", 4096, NULL, configMAX_PRIORITIES - 2, NULL);

    Serial.printf("Guitar transmitter ready. MAC %s, channel %d, %d Hz, %d samples/packet\n",
                  WiFi.macAddress().c_str(), WIFI_CHANNEL, AUDIO_SAMPLE_RATE, FRAME_SAMPLES);
    Serial.println("Copy this MAC into TRANSMITTER_MAC in the receiver's secrets.h.");
}

void loop() {
    static uint32_t last_sent = 0;
    delay(1000);
    uint32_t sent = s_sent;
    int16_t peak = s_peak;
    s_peak = 0;
    // Blink the LED while packets are going out.
    digitalWrite(PIN_LED, (sent != last_sent) ? LOW : HIGH);
    Serial.printf("sent %lu pkt/s, send errors %lu, input peak %d%%\n",
                  (unsigned long)(sent - last_sent), (unsigned long)s_send_errors.load(),
                  (int)(peak * 100L / 32767));
    last_sent = sent;
}
