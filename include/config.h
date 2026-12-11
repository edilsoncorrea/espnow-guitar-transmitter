// Shared configuration for the transmitter and the receiver.
// Both boards must be built with the same values.
#pragma once

#include <stdint.h>

// ---------------------------------------------------------------------------
// Audio
// ---------------------------------------------------------------------------

// Sample rate in Hz. 32 kHz leaves headroom on the single-core ESP32-C3.
// 48000 also works if the radio link is clean.
#define AUDIO_SAMPLE_RATE 32000

// Samples per radio packet. 64 samples at 32 kHz = 2 ms of audio per packet.
// Smaller frames lower latency but send more packets per second.
#define FRAME_SAMPLES 64

// Which PCM1808 input the guitar is wired to: 0 = left (VINL), 1 = right (VINR).
#define INPUT_CHANNEL 0

// Output level on the receiver. The PCM1808 full scale is about 3 Vpp
// (at 5 V) and the PCM5102A full scale is about 5.6 Vpp (2 Vrms), so
// 0.53 gives roughly unity gain from guitar to amp. Raise it for a hotter
// signal, lower it if the amp input clips.
#define OUTPUT_GAIN 0.53f

// ---------------------------------------------------------------------------
// Radio
// ---------------------------------------------------------------------------

// Wi-Fi channel (1-13). Pick the quietest channel where you play.
#define WIFI_CHANNEL 6

// PHY rate used for the audio packets. 12 Mbps OFDM keeps each 160-byte
// packet well under 0.2 ms on air while staying robust.
// Other options: WIFI_PHY_RATE_6M, WIFI_PHY_RATE_24M, WIFI_PHY_RATE_11M_L ...
#define ESPNOW_PHY_RATE WIFI_PHY_RATE_12M

// ---------------------------------------------------------------------------
// Receiver jitter buffer
// ---------------------------------------------------------------------------

// Frames held before playback. Each frame adds FRAME_SAMPLES / rate of
// latency (2 ms with the defaults). 2 is a good start; try 1 in a clean
// RF environment, 3 or 4 if you hear dropouts.
#define JITTER_TARGET_FRAMES 2

// Ring buffer size in frames (power of two).
#define JITTER_SLOTS 16

// ---------------------------------------------------------------------------
// Pins (ESP32-C3 SuperMini). Avoid GPIO 2, 8 and 9: they are strapping pins.
// ---------------------------------------------------------------------------

// Transmitter -> PCM1808
#define PIN_ADC_MCLK 3   // PCM1808 SCK (system clock, 256 x fs)
#define PIN_ADC_BCK  4   // PCM1808 BCK
#define PIN_ADC_LRCK 5   // PCM1808 LRC
#define PIN_ADC_DOUT 6   // PCM1808 OUT (data into the ESP32)

// Receiver -> PCM5102A
#define PIN_DAC_BCK  4   // PCM5102A BCK
#define PIN_DAC_LRCK 5   // PCM5102A LCK
#define PIN_DAC_DIN  6   // PCM5102A DIN (data out of the ESP32)

// On-board LED of the SuperMini (active low).
#define PIN_LED 8

// ---------------------------------------------------------------------------
// Secrets (encryption key and transmitter MAC), kept out of git.
// ---------------------------------------------------------------------------
#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Missing include/secrets.h: copy include/secrets.example.h to include/secrets.h and set your own key (see README)."
#endif
