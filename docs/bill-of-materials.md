# Bill of materials

Prices were checked in December 2026 and change often; treat them as a rough guide.
The AliExpress and Mercado Livre links are search pages, not specific listings.

Estimated total for one transmitter and one receiver: **US$ 25–40** (estimate, not a checked price).

## Parts

| Part | Qty | Used for | AliExpress | Other references |
|---|---|---|---|---|
| ESP32-C3 SuperMini | 3 (2 + 1 spare) | Microcontroller and radio, one per side | [search](https://pt.aliexpress.com/w/wholesale-esp32-c3-supermini.html) | [Mercado Livre BR](https://lista.mercadolivre.com.br/esp32-c3-super-mini) (about R$ 36) · [Ubuy BR, 3-pack](https://www.ubuy.com.br/pt/product/JOAHG562K-esp32-c3-development-board-esp32-supermini-development-board-esp32-development-board-wifi-bluetooth-3pcs) |
| PCM1808 module (I2S ADC, 24-bit) | 2 (1 + 1 spare) | Digitizes the guitar signal (transmitter) | [search](https://pt.aliexpress.com/w/wholesale-pcm1808-module.html) | [Mercado Livre BR](https://lista.mercadolivre.com.br/pcm1808) · [Walmart US](https://www.walmart.com/ip/PCM1808-Audio-Decoder-Module-24-bit-ADC-Board-for-Audio-Signal-Development/20564312909) (about US$ 9) |
| PCM5102A module (I2S DAC, GY-PCM5102) | 1 | Converts the audio back to analog (receiver) | [search](https://pt.aliexpress.com/w/wholesale-pcm5102a-module.html) | [Mercado Livre BR](https://lista.mercadolivre.com.br/pcm5102a) |
| MCP6002 dual op-amp, DIP-8 | 2 | High-impedance input buffer | [search](https://pt.aliexpress.com/w/wholesale-mcp6002-dip8.html) | [Mercado Livre BR](https://lista.mercadolivre.com.br/mcp6002) |
| 6.35 mm (1/4") mono jack, female | 2 | Guitar input (TX), amp output (RX) | [search](https://pt.aliexpress.com/w/wholesale-6.35mm-mono-jack-female.html) | |
| LiPo 1S battery + TP4056 charger board | 2 sets | Power for each side | [search](https://pt.aliexpress.com/w/wholesale-tp4056-lipo-1s.html) | |
| MT3608 boost converter | 2 | 5 V from the battery | [search](https://pt.aliexpress.com/w/wholesale-mt3608.html) | |
| Slide switch | 2 | Power switch | [search](https://pt.aliexpress.com/w/wholesale-slide-switch-spdt.html) | |
| Resistor and capacitor kits | 1 each | Buffer, filters, decoupling (values below) | [search](https://pt.aliexpress.com/w/wholesale-resistor-capacitor-kit.html) | |

## Passive parts

Transmitter ([schematic](schematics/tx-input-buffer.svg)):

| Ref | Value | Notes |
|---|---|---|
| R1 | 1 kΩ | Input protection / RF stopper |
| R2 | 1 MΩ | Input impedance seen by the guitar pickups |
| R3 | 100 Ω | Isolates the op-amp output from the cable/ADC input |
| R4, R5 | 100 kΩ | VREF divider (2.5 V) |
| R6 | 10 Ω | RC filter for the analog 5 V |
| C1 | 100 nF film | Input coupling |
| C2 | 1 µF film or ceramic | Output coupling to the PCM1808 |
| C3 | 10 µF electrolytic | VREF filter |
| C4, C6 | 100 nF ceramic | Decoupling |
| C5 | 100 µF electrolytic | Analog 5 V filter |

Receiver ([schematic](schematics/rx-dac-wiring.svg)):

| Ref | Value | Notes |
|---|---|---|
| R1 | 100 Ω | Output series resistor |
| R2 | 100 kΩ | Output pull-down (keeps the jack quiet when unplugged) |

## Notes

- **Op-amp choice.** The buffer runs from a single 5 V supply, so it needs a rail-to-rail CMOS op-amp. The MCP6002 is cheap and comes in DIP-8; the TLV9062 (SOIC) is quieter if you can solder SMD. A TL072 does **not** work well at 5 V: it needs at least 9–10 V and its inputs cannot reach the lower rail.
- Make sure the DAC listing says **PCM5102A**. The older PCM5102 (no "A") is not recommended for new designs.
- The PCM1808 is the hardest part to find outside China; order a spare.
- Some PCM1808 modules already have input coupling capacitors and a 3.5 mm jack. That is fine: C2 can stay.

## Buying from Brazil

Orders up to **US$ 50** (goods + shipping + insurance) on stores in the *Remessa Conforme* program (AliExpress, for example) pay no federal import tax since May 2026, only the state ICMS (17–20%). Outside the program the import tax is 60% plus ICMS. Check at checkout that the tax shows as included, and split the order if it goes over US$ 50.
