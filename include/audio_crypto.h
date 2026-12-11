// AES-128-CTR encryption of the audio payload.
// Uses ESP-IDF's esp_aes API (the ESP32-C3 AES hardware), which is available
// on both ESP-IDF 5.x and 6.x. One packet costs a few microseconds.
//
// Note: CTR mode gives confidentiality only (nobody else can listen to the
// guitar). It does not authenticate packets; the receiver relies on the
// transmitter MAC filter and the packet header to reject foreign traffic.
#pragma once

#include <string.h>
#include "aes/esp_aes.h"

class AudioCipher {
public:
    void begin(const uint8_t key[16]) {
        esp_aes_init(&ctx_);
        esp_aes_setkey(&ctx_, key, 128);   // CTR uses the encrypt direction both ways
    }

    // Encrypts or decrypts `len` bytes in place (CTR is symmetric).
    void apply(uint64_t session, uint32_t seq, uint8_t* data, size_t len) {
        uint8_t counter[16];
        uint8_t stream[16];
        size_t offset = 0;
        // counter = session (8 bytes) | seq (4 bytes) | block index (4 bytes, starts at 0)
        memcpy(counter, &session, 8);
        memcpy(counter + 8, &seq, 4);
        memset(counter + 12, 0, 4);
        esp_aes_crypt_ctr(&ctx_, len, &offset, counter, stream, data, data);
    }

private:
    esp_aes_context ctx_;
};
