# ESP-NOW Guitar Transmitter

A low-latency, encrypted, digital wireless system for electric guitar, built from two **ESP32-C3** boards and two cheap I2S audio modules. Total parts cost is around US$ 30.

```
TRANSMITTER (on the guitar strap)
Guitar ─► Input buffer ─► PCM1808 ADC ─► ESP32-C3 ─┐
          (MCP6002, 1 MΩ)  (I2S, 24-bit)            │  2.4 GHz ESP-NOW broadcast
                                                    │  AES-128-CTR encrypted
RECEIVER (next to the amp)                          ▼
Amp ◄── 6.35 mm jack ◄── PCM5102A DAC ◄── ESP32-C3 (jitter buffer)
```

> **Status: untested prototype.** The firmware passes a compile check against Arduino-ESP32 4.0 (ESP-IDF 6.1) and the jitter buffer logic was checked in a simulation, but the hardware has not been built and measured yet. Expect to tune things. Issues and pull requests are welcome.

## Features

- **Latency of about 8–10 ms** end to end with the defaults (estimate, see below).
- **Encrypted audio**: AES-128-CTR with a key shared by both boards, using the ESP32-C3 AES hardware.
- **No retries, no ACKs**: packets go out as ESP-NOW broadcast, so a lost packet is concealed instead of arriving late.
- **Packet loss concealment**: the last frame is repeated and faded out, so short dropouts don't click.
- **Clock drift compensation**: the receiver drops or repeats a single sample now and then to keep its buffer at the target size.
- **Transmitter lock**: the receiver only plays audio from your transmitter's MAC address.

## Hardware

| Side | Parts |
|---|---|
| Transmitter | ESP32-C3 SuperMini, PCM1808 ADC module, MCP6002 op-amp buffer, 6.35 mm input jack, LiPo + TP4056 + MT3608 |
| Receiver | ESP32-C3 SuperMini, PCM5102A DAC module (GY-PCM5102), 6.35 mm output jack, USB-C or LiPo power |

- Full parts list with links: [docs/bill-of-materials.md](docs/bill-of-materials.md)
- Schematics and wiring tables: [docs/wiring.md](docs/wiring.md)

| Input buffer | ADC wiring |
|---|---|
| ![Input buffer](docs/schematics/tx-input-buffer.svg) | ![ADC wiring](docs/schematics/tx-adc-wiring.svg) |

| Receiver wiring | Power |
|---|---|
| ![Receiver](docs/schematics/rx-dac-wiring.svg) | ![Power](docs/schematics/power.svg) |

Why external converters? The ESP32's built-in ADC and DAC are too noisy and non-linear for audio.

## Firmware

The firmware is one [PlatformIO](https://platformio.org/) project with two environments, `transmitter` and `receiver`, built on the Arduino-ESP32 core (3.x or newer) through the [pioarduino](https://github.com/pioarduino/platform-espressif32) platform.

```
include/
  config.h            shared settings: sample rate, frame size, pins, channel, buffer
  protocol.h          packet format
  audio_crypto.h      AES-128-CTR wrapper (mbedtls, hardware accelerated)
  radio.h             Wi-Fi / ESP-NOW setup
  secrets.example.h   template for your key and transmitter MAC
src/transmitter/      I2S capture -> encrypt -> broadcast
src/receiver/         receive -> jitter buffer -> decrypt -> I2S playback
tools/genkey.py       generates a random AES key
tools/schematics.py   regenerates the schematic SVGs (schemdraw)
```

### Getting started

1. **Create your secrets file** (it is git-ignored):

   ```sh
   cp include/secrets.example.h include/secrets.h
   python3 tools/genkey.py      # paste the output over AUDIO_KEY in include/secrets.h
   ```

2. **Flash the transmitter** and open the serial monitor:

   ```sh
   pio run -e transmitter -t upload
   pio device monitor
   ```

   It prints its MAC address at boot. Copy it into `TRANSMITTER_MAC` in `include/secrets.h`.
   (If you leave it all zeros, the receiver locks onto the first transmitter it hears.)

3. **Flash the receiver** with the same `secrets.h`:

   ```sh
   pio run -e receiver -t upload
   ```

4. Both boards print statistics once per second: packets per second, concealed frames and drift corrections. The transmitter also prints the input peak level, which helps you check the buffer gain.

### Main settings (`include/config.h`)

| Setting | Default | Notes |
|---|---|---|
| `AUDIO_SAMPLE_RATE` | 32000 | 48000 also works on a clean channel. |
| `FRAME_SAMPLES` | 64 | Samples per packet (2 ms). Smaller = lower latency, more packets per second. |
| `JITTER_TARGET_FRAMES` | 2 | Frames buffered on the receiver. 1 for minimum latency, 3–4 if you hear dropouts. |
| `WIFI_CHANNEL` | 6 | Pick the quietest channel where you play. |
| `ESPNOW_PHY_RATE` | 12 Mbps | Higher rate = less time on air, slightly less range. |
| `OUTPUT_GAIN` | 0.53 | About unity gain from guitar to amp. |

## How it works

### Latency budget (estimate)

| Stage | Time |
|---|---|
| Filling one packet (64 samples at 32 kHz) | 2.0 ms |
| ADC + DAC digital filters (PCM5102A in low-latency mode) | ~1.0 ms |
| Radio (160-byte packet at 12 Mbps, plus queueing) | < 0.5 ms |
| Receiver jitter buffer (2 frames) | ~4.0 ms |
| DAC DMA buffering | ~1.0 ms |
| **Total** | **~8–10 ms** |

For comparison, commercial digital guitar systems are around 2–3 ms. Most players don't notice delays below about 10 ms (sound travels about 3 m in 10 ms). Lowering `JITTER_TARGET_FRAMES` to 1 and `FRAME_SAMPLES` to 32 brings the estimate down to about 4–5 ms if the radio link is clean.

### Packet format

```
offset  size  field
0       2     magic 0x4754
2       1     version (1)
3       1     flags (reserved)
4       8     session (random, new at every transmitter boot)
12      4     seq (packet counter)
16      128   64 x int16 mono samples, AES-128-CTR encrypted
```

The CTR counter block is `session (8 bytes) | seq (4 bytes) | block index (4 bytes)`, so it never repeats with the same key: the session changes at every boot and `seq` changes at every packet.

### Why broadcast and not unicast?

ESP-NOW unicast waits for an acknowledgement and retries lost packets. For live audio a retried packet usually arrives too late to be played, and the retries cause latency spikes. Broadcast sends each packet once. The downside is that ESP-NOW's own encryption only works for unicast, which is why the payload is encrypted with AES-CTR in the firmware instead. Encryption costs a few microseconds per packet, which is negligible next to the 2 ms frame.

### Security notes

- CTR mode keeps the audio **confidential**: without the key, nobody can listen in. It does **not authenticate** packets. Someone who knows your transmitter's MAC could inject packets that decode as noise. For a guitar link this risk is low; adding a truncated MAC (e.g. AES-CMAC) would close it.
- Never commit `include/secrets.h`. If a key is ever pushed by mistake, generate a new one: deleting the file does not remove it from the git history.

### Known limitations and ideas

- The ESP32-C3 has a single core shared by the radio and the audio. If you hear glitches at 48 kHz, go back to 32 kHz or move to an ESP32-S3 (two cores).
- 2.4 GHz is shared with Wi-Fi and Bluetooth. Crowded venues will cause more concealed frames.
- Possible next step: a custom protocol on raw 802.11 frames (`esp_wifi_80211_tx`) with forward error correction, keeping the same encryption.

## License

[MIT](LICENSE). Copyright (c) 2026 Edilson Correa.

The hardware design is provided as is, without warranty. Build it at your own risk.
