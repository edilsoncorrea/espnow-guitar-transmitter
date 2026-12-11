#!/usr/bin/env python3
"""Print a random AES-128 key formatted for include/secrets.h."""
import secrets

key = secrets.token_bytes(16)
body = ", ".join(f"0x{b:02X}" for b in key)
print("static const uint8_t AUDIO_KEY[16] = {")
print(f"    {body}")
print("};")
