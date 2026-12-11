// Over-the-air packet format, shared by both boards.
#pragma once

#include <stdint.h>
#include "config.h"

#define PACKET_MAGIC   0x4754  // "GT"
#define PACKET_VERSION 1

// Header is sent in the clear. The audio payload is encrypted with AES-128-CTR.
// The CTR nonce is built from (session, seq), so it never repeats:
//   - session: random 64-bit value chosen at every transmitter boot
//   - seq:     packet counter, +1 per packet
struct __attribute__((packed)) AudioPacketHeader {
    uint16_t magic;
    uint8_t  version;
    uint8_t  flags;      // reserved, 0
    uint64_t session;
    uint32_t seq;
};

struct __attribute__((packed)) AudioPacket {
    AudioPacketHeader header;
    int16_t samples[FRAME_SAMPLES];   // mono, 16-bit, encrypted
};

static_assert(sizeof(AudioPacket) <= 250, "ESP-NOW payload is limited to 250 bytes");
