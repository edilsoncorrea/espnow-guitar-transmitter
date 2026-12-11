# Wiring

Pin numbers below match the defaults in [`include/config.h`](../include/config.h).
If you change a pin there, change it here too.

## Transmitter

### Input buffer

![Transmitter input buffer](schematics/tx-input-buffer.svg)

The guitar pickups need to see a high impedance (about 1 MΩ), otherwise the tone gets dull.
U1A is a unity-gain buffer running from a single 5 V supply:

- **R2 (1 MΩ)** sets the input impedance and biases the op-amp input at **VREF = 2.5 V**, the middle of the supply, so the signal can swing both ways.
- **C1** blocks DC from the guitar; **C2** blocks the 2.5 V bias from the ADC input (the PCM1808 biases its own input internally).
- The PCM1808 full scale is about 3 Vpp at 5 V. Passive pickups rarely exceed 1–2 Vpp, so unity gain leaves headroom. For very quiet pickups, turn U1A into a non-inverting amplifier with gain 2 (10 kΩ from output to −, 10 kΩ + 10 µF in series from − to VREF).
- Keep the input wiring short and use shielded cable from the jack.

### PCM1808 to ESP32-C3

![PCM1808 to ESP32-C3](schematics/tx-adc-wiring.svg)

| PCM1808 module | ESP32-C3 SuperMini | Signal |
|---|---|---|
| SCK | GPIO3 | Master clock, 256 × fs = 8.192 MHz |
| BCK | GPIO4 | Bit clock, 64 × fs = 2.048 MHz |
| LRC | GPIO5 | Word clock, fs = 32 kHz |
| OUT | GPIO6 | Audio data into the ESP32 |
| FMT, MD0, MD1 | GND | Slave mode, I2S format |
| 3.3V | 3V3 | Digital supply |
| +5V | +5VA | Analog supply (filtered, see power) |
| GND | GND | |
| VINL | from C2 | Audio input |
| VINR | not connected | |

The ESP32 is the I2S master and generates all clocks; the PCM1808 runs as a slave.

## Receiver

![ESP32-C3 to PCM5102A](schematics/rx-dac-wiring.svg)

| ESP32-C3 SuperMini | PCM5102A module | Signal |
|---|---|---|
| GPIO4 | BCK | Bit clock |
| GPIO5 | LCK | Word clock |
| GPIO6 | DIN | Audio data out of the ESP32 |
| GND | SCK | SCK tied to GND: the DAC uses its internal PLL |
| 5V | VIN | The module has its own regulators |
| GND | GND | |

Solder jumpers on the back of the GY-PCM5102 module:

| Jumper | Setting | Meaning |
|---|---|---|
| H1 (FLT) | **H** | Low-latency digital filter (saves about 0.5 ms) |
| H2 (DEMP) | L | De-emphasis off |
| H3 (XSMT) | **H** | Soft mute off. If this is low, the DAC stays silent |
| H4 (FMT) | L | I2S format |

Output: take **LOUT** (or the left channel of the module's 3.5 mm jack) through R1 to the tip of the 6.35 mm output jack, with R2 to ground. The firmware sends the same signal to both channels. The output level is set by `OUTPUT_GAIN` in `config.h`.

## Power

![Power](schematics/power.svg)

The same circuit powers both boards. The receiver can also run straight from the ESP32's USB-C port.

- Set the MT3608 to **5.0 V** with its trimmer **before** connecting anything else.
- The boost converter is electrically noisy. On the transmitter, the analog parts (PCM1808 +5V, MCP6002, VREF divider) get their 5 V through the **R6/C5/C6** filter (+5VA). The ESP32 takes the unfiltered 5 V.
- Connect all grounds at one point near the PCM1808 to avoid ground loops.
- Keep the ESP32 antenna away from the input buffer; the radio bursts can couple into the high-impedance input as a buzz.
