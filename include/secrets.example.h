// Copy this file to include/secrets.h and change the values.
// include/secrets.h is listed in .gitignore: never commit it.
#pragma once

#include <stdint.h>

// AES-128 key shared by the transmitter and the receiver.
// Generate your own, for example:  python3 tools/genkey.py
static const uint8_t AUDIO_KEY[16] = {
    0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
    0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF,
};

// MAC address of YOUR transmitter. The receiver ignores packets from any
// other device. The transmitter prints its MAC on the serial monitor at boot.
// Leave all zeros to lock onto the first transmitter heard after power-up.
static const uint8_t TRANSMITTER_MAC[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
