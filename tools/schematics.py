#!/usr/bin/env python3
"""Generate the schematic SVGs in docs/schematics/.

    pip install schemdraw
    python3 tools/schematics.py
"""
from pathlib import Path

import schemdraw
import schemdraw.elements as elm

OUT = Path(__file__).resolve().parent.parent / "docs" / "schematics"
OUT.mkdir(parents=True, exist_ok=True)
schemdraw.config(fontsize=11, bgcolor="white", margin=1.5)


def save(d: schemdraw.Drawing, name: str) -> None:
    d.save(str(OUT / name))
    print("wrote", OUT / name)


# ---------------------------------------------------------------------------
# 1. Transmitter input buffer: guitar -> MCP6002 follower -> PCM1808 VINL
# ---------------------------------------------------------------------------
def tx_input_buffer() -> None:
    with schemdraw.Drawing(show=False) as d:
        d.config(unit=2.5)
        j1 = elm.Dot(open=True).label("J1 tip\n(guitar in)", loc="left")
        elm.Resistor().right().label("R1\n1 kΩ")
        elm.Capacitor().right().label("C1\n100 nF\nfilm")
        node_a = elm.Dot()
        elm.Line().right(0.75)
        op = elm.Opamp(leads=True).anchor("in2").label("U1A\nMCP6002", loc="center", ofst=(-0.1, 0))

        # Bias resistor from the + input to VREF
        elm.Resistor().at(node_a.center).down().label("R2\n1 MΩ", loc="bottom")
        elm.Dot()
        elm.Label().label("VREF", loc="bottom")

        # Unity-gain feedback: output -> inverting input
        elm.Line().at(op.out).up(1.6)
        elm.Line().tox(op.in1)
        elm.Line().toy(op.in1)

        # Output to the ADC
        elm.Line().at(op.out).right(0.5)
        elm.Resistor().right().label("R3\n100 Ω")
        elm.Capacitor().right().label("C2\n1 µF\nfilm")
        elm.Dot(open=True).label("to PCM1808\nVINL", loc="right")

        # J1 sleeve
        elm.Dot(open=True).at((j1.center[0], j1.center[1] - 3.2)).label("J1 sleeve", loc="left")
        elm.Ground()

        # VREF divider (mid-supply bias for the single-supply op-amp)
        x0 = 0.0
        y0 = -6.5
        elm.Vdd().at((x0, y0)).label("+5VA")
        elm.Resistor().down().label("R4\n100 kΩ")
        vref = elm.Dot().label("VREF\n2.5 V", loc="left", halign="right", ofst=(-0.2, 0))
        elm.Resistor().down().label("R5\n100 kΩ")
        elm.Ground()
        elm.Line().at(vref.center).right(2.5)
        elm.Capacitor(polar=True).down().label("C3\n10 µF", loc="bottom")
        elm.Ground()

        # Op-amp supply and decoupling
        elm.Vdd().at((7.5, y0)).label("+5VA")
        elm.Line().down(0.5)
        sup = elm.Dot()
        elm.Line().down(0.6)
        elm.Label().label("U1 pin 8 (V+)", loc="bottom")
        elm.Line().at(sup.center).right(2.2)
        elm.Capacitor().down().label("C4\n100 nF", loc="bottom")
        elm.Ground()
        elm.Label().at((6.0, -3.6)).label("U1 = MCP6002 (DIP-8). U1A: pin 3 = +, pin 2 = −, pin 1 = out\nPin 4 (V−) → GND.  U1B unused: pin 5 → VREF, pin 6 → pin 7", loc="right", halign="left")
    save(d, "tx-input-buffer.svg")


# ---------------------------------------------------------------------------
# 2. Transmitter digital wiring: PCM1808 module <-> ESP32-C3 SuperMini
# ---------------------------------------------------------------------------
def tx_adc_wiring() -> None:
    sig_pos = (0.8, 0.65, 0.5, 0.35)   # same height on both chips -> straight wires
    with schemdraw.Drawing(show=False) as d:
        adc = elm.Ic(
            size=(4, 7),
            pins=[
                elm.IcPin(name="VINL", side="left", pos=0.9),
                elm.IcPin(name="VINR", side="left", pos=0.78),
                elm.IcPin(name="+5V", side="left", pos=0.6),
                elm.IcPin(name="3.3V", side="left", pos=0.48),
                elm.IcPin(name="GND", side="left", pos=0.36),
                elm.IcPin(name="FMT", side="left", pos=0.24),
                elm.IcPin(name="MD0", side="left", pos=0.15),
                elm.IcPin(name="MD1", side="left", pos=0.06),
                elm.IcPin(name="SCK", side="right", pos=sig_pos[0]),
                elm.IcPin(name="BCK", side="right", pos=sig_pos[1]),
                elm.IcPin(name="LRC", side="right", pos=sig_pos[2]),
                elm.IcPin(name="OUT", side="right", pos=sig_pos[3]),
            ],
            leadlen=1.0,
        ).anchor("center").at((0, 0)).label("PCM1808 module", loc="top")

        esp = elm.Ic(
            size=(4, 7),
            pins=[
                elm.IcPin(name="GPIO3", side="left", pos=sig_pos[0]),
                elm.IcPin(name="GPIO4", side="left", pos=sig_pos[1]),
                elm.IcPin(name="GPIO5", side="left", pos=sig_pos[2]),
                elm.IcPin(name="GPIO6", side="left", pos=sig_pos[3]),
                elm.IcPin(name="5V", side="right", pos=0.8),
                elm.IcPin(name="3V3", side="right", pos=0.6),
                elm.IcPin(name="GND", side="right", pos=0.4),
            ],
            leadlen=1.0,
        ).anchor("center").at((12, 0)).label("ESP32-C3 SuperMini", loc="top")

        for a, b, net in (("SCK", "GPIO3", "MCLK  8.192 MHz"), ("BCK", "GPIO4", "BCK  2.048 MHz"),
                          ("LRC", "GPIO5", "LRCK  32 kHz"), ("OUT", "GPIO6", "DATA")):
            elm.Line().at(getattr(adc, a)).to(getattr(esp, b)).label(net, loc="top", fontsize=9)

        # Mode pins tied together to GND: slave mode, I2S format
        x = adc.FMT[0] - 0.8
        for p in ("FMT", "MD0", "MD1"):
            elm.Line().at(getattr(adc, p)).tox(x)
        elm.Line().at((x, adc.FMT[1])).toy(adc.MD1)
        elm.Ground().at((x, adc.MD1[1]))
        elm.Label().at((adc.center[0], adc.MD1[1] - 1.6)).label(
            "FMT, MD0, MD1 to GND = slave mode, I2S format", loc="center")

        for pin, txt in (("GND", "GND"), ("+5V", "+5VA (filtered)"),
                         ("3.3V", "+3V3 (ESP32 3V3 pin)"), ("VINL", "audio from buffer (C2)")):
            elm.Line().at(adc[pin]).left(0.8)
            elm.Label().label(txt, loc="left", halign="right")
        elm.NoConnect().at(adc.VINR)

        for pin, txt in (("5V", "+5V (boost or USB)"), ("3V3", "+3V3 out → PCM1808 3.3V"), ("GND", "GND")):
            elm.Line().at(esp[pin]).right(0.8)
            elm.Label().label(txt, loc="right", halign="left")
    save(d, "tx-adc-wiring.svg")


# ---------------------------------------------------------------------------
# 3. Power (same on both boards; the receiver can also run from USB-C)
# ---------------------------------------------------------------------------
def power() -> None:
    with schemdraw.Drawing(show=False) as d:
        d.config(unit=2.5)
        bat = elm.BatteryCell().up().label("LiPo 1S\n3.7 V", loc="bottom")
        elm.Line().right(0.75)
        chg = elm.Ic(size=(3.2, 1.6),
                     pins=[elm.IcPin(name="B+", side="left"), elm.IcPin(name="OUT+", side="right")],
                     leadlen=0.6).anchor("B+").label("TP4056\ncharger\n(USB in)", loc="top")
        elm.Switch().right().at(chg["OUT+"]).label("SW1\npower")
        boost = elm.Ic(size=(3.2, 1.6),
                       pins=[elm.IcPin(name="VIN", side="left"), elm.IcPin(name="VOUT", side="right")],
                       leadlen=0.6).anchor("VIN").label("MT3608\nboost\nset to 5.0 V", loc="top")
        elm.Line().right(0.6).at(boost.VOUT)
        v5 = elm.Dot().label("+5V", loc="top")
        elm.Line().right(1.0)
        elm.Label().label("ESP32 5V pin\n(digital)", loc="right", halign="left")

        # RC filter for the analog 5 V (transmitter only)
        elm.Line().at(v5.center).down(1.5)
        elm.Resistor().right().label("R6 10 Ω", loc="bottom")
        a5 = elm.Dot().label("+5VA", loc="top")
        elm.Capacitor(polar=True).down().at(a5.center).label("C5\n100 µF", loc="bottom")
        elm.Ground()
        elm.Capacitor().down().at((a5.center[0] + 2.0, a5.center[1])).label("C6\n100 nF", loc="bottom")
        elm.Ground()
        elm.Line().at(a5.center).right(2.0)
        elm.Label().at((a5.center[0] + 2.4, a5.center[1] - 0.2)).label(
            "+5VA → PCM1808 +5V,\nMCP6002, VREF", loc="right", halign="left")

        elm.Line().at(bat.start).down(0.4)
        elm.Ground()
    save(d, "power.svg")


# ---------------------------------------------------------------------------
# 4. Receiver: ESP32-C3 SuperMini -> PCM5102A module -> P10 output
# ---------------------------------------------------------------------------
def rx_dac_wiring() -> None:
    sig_pos = (0.8, 0.65, 0.5)
    with schemdraw.Drawing(show=False) as d:
        esp = elm.Ic(
            size=(4, 6),
            pins=[
                elm.IcPin(name="5V", side="left", pos=0.8),
                elm.IcPin(name="GND", side="left", pos=0.6),
                elm.IcPin(name="GPIO4", side="right", pos=sig_pos[0]),
                elm.IcPin(name="GPIO5", side="right", pos=sig_pos[1]),
                elm.IcPin(name="GPIO6", side="right", pos=sig_pos[2]),
            ],
            leadlen=1.0,
        ).anchor("center").at((0, 0)).label("ESP32-C3 SuperMini", loc="top")

        dac = elm.Ic(
            size=(4, 6),
            pins=[
                elm.IcPin(name="BCK", side="left", pos=sig_pos[0]),
                elm.IcPin(name="LCK", side="left", pos=sig_pos[1]),
                elm.IcPin(name="DIN", side="left", pos=sig_pos[2]),
                elm.IcPin(name="SCK", side="left", pos=0.25),
                elm.IcPin(name="LOUT", side="right", pos=0.8),
                elm.IcPin(name="AGND", side="right", pos=0.65),
                elm.IcPin(name="VIN", side="right", pos=0.35),
                elm.IcPin(name="GND", side="right", pos=0.2),
            ],
            leadlen=1.0,
        ).anchor("center").at((11, 0)).label("PCM5102A module (GY-PCM5102)", loc="top")

        for a, b, net in (("GPIO4", "BCK", "BCK  2.048 MHz"), ("GPIO5", "LCK", "LRCK  32 kHz"),
                          ("GPIO6", "DIN", "DATA")):
            elm.Line().at(getattr(esp, a)).to(getattr(dac, b)).label(net, loc="top", fontsize=9)

        elm.Line().at(dac.SCK).left(1.2)
        elm.Ground()
        elm.Label().at((dac.SCK[0] - 1.4, dac.SCK[1])).label("SCK → GND\n(internal PLL)", loc="left", halign="right")

        for pin, txt in (("5V", "+5V (USB-C or boost)"), ("GND", "GND")):
            elm.Line().at(esp[pin]).left(0.8)
            elm.Label().label(txt, loc="left", halign="right")
        for pin, txt in (("VIN", "+5V"), ("GND", "GND")):
            elm.Line().at(dac[pin]).right(0.8)
            elm.Label().label(txt, loc="right", halign="left")

        # Output to the amp: series resistor and a pull-down on the jack
        elm.Line().at(dac.LOUT).right(0.6)
        elm.Resistor().right().label("R1 100 Ω")
        out = elm.Dot()
        elm.Line().right(1.5)
        tip = elm.Dot(open=True).label("J2 tip\n(to amp)", loc="right")
        elm.Resistor().at(out.center).down().label("R2\n100 kΩ", loc="top")
        elm.Ground()
        elm.Line().at(dac.AGND).right(0.6)
        elm.Label().label("GND", loc="right", halign="left")
        elm.Dot(open=True).at((tip.center[0], tip.center[1] - 2.2)).label("J2 sleeve", loc="right")
        elm.Ground()

        elm.Label().at((11, -4.6)).label(
            "Solder jumpers on the back of the module:\n"
            "H1 FLT → H (low latency),  H2 DEMP → L,  H3 XSMT → H (unmute),  H4 FMT → L (I2S)", loc="center")
    save(d, "rx-dac-wiring.svg")


if __name__ == "__main__":
    tx_input_buffer()
    tx_adc_wiring()
    power()
    rx_dac_wiring()
