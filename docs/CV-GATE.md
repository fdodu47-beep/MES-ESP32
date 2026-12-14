# CV/gate module for MES

Draft · [Deutsch](CV-GATE.de.md)

An add-on board that connects MES mini (ESP32-S3) or MES pro (ESP32-P4) to modular systems through the existing I²C bus and six free GPIOs. It runs from the ESP32's USB supply or from the Eurorack bus and can be built entirely on perfboard. The circuit is calculated but has not been built yet. Labels inside the drawings are in German.

![Block diagram](cv-gate/block.svg)

## Specs

| Function | Count | Range | Parts |
| --- | --- | --- | --- |
| CV out, unipolar (pitch 1 V/oct) | 2 (CV 1/2) | 0–10 V, 2.44 mV/step ≈ 2.9 cents | MCP4728 + TL074 |
| CV out, bipolar (modulation) | 2 (CV 3/4) | −5…+5 V | MCP4728 + TL074 + LM4040 |
| Gate out | 4 | 0 / ≈ 8.2 V | TL074, gain 2.5 |
| CV in | 2 | ±10 V | divider + TL072 + ADS1115 |
| Gate in | 2 | threshold ≈ 1.4 V, tolerates ±12 V | 2N3904 |
| Power | – | USB 5 V → DC/DC ±12 V or Eurorack ±12 V | A0512S-2WR3, Schottky diodes |

Material: roughly €40–55 (estimate).

## Schematic

Identical net names are connected. All op-amps run on ±12 V (TL074: pin 4 +, pin 11 −; TL072: pin 8 +, pin 4 −), each with 100 nF to GND right at the pin.

### Power

![Power](cv-gate/power.svg)

Both sources feed the same rails through Schottky diodes. JP1 enables the DC/DC converter; it can stay open in a case. U2 provides 5.000 V for the offsets.

### Digital section and connector J2

![Digital section](cv-gate/digital.svg)

| J2 | Signal | ESP32-S3 |
| --- | --- | --- |
| 1 / 2 | 3V3 / GND | 3V3 / GND |
| 3 / 4 | 5V / GND | 5V pin (USB mode only) |
| 5 / 6 | SDA / SCL | GPIO1 / GPIO2 (shared with 8Encoder 0x41) |
| 7–10 | Gate out 1–4 | GPIO4–7 |
| 11 / 12 | Gate in 1 / 2 | GPIO15 / GPIO16 |

I²C addresses: MCP4728 0x60, ADS1115 0x48. The pins don't clash with the display (GPIO9–14), LEDs (GPIO38/48) or the planned MIDI UART (GPIO17/18).

#### Pinout for MES pro (ESP32-P4)

The board works unchanged with the Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3. Only the cable and the firmware pins change. The 40-pin header is laid out differently from the S3, so use Dupont wires or a small adapter (2×20 socket to 2×6 header).

| J2 | Signal | P4 header |
| --- | --- | --- |
| 1 | 3V3 | pin 2 |
| 2 / 4 | GND | pin 5 / pin 10 |
| 3 | 5V | pin 1 |
| 5 / 6 | SDA / SCL | pin 4 (GPIO7) / pin 6 (GPIO8) |
| 7 / 8 | Gate out 1 / 2 | pin 15 (GPIO21) / pin 17 (GPIO22) |
| 9 / 10 | Gate out 3 / 4 | pin 16 (GPIO28) / pin 20 (GPIO29) |
| 11 / 12 | Gate in 1 / 2 | pin 22 (GPIO30) / pin 24 (GPIO31) |

- GPIO34–38 are P4 strapping pins (GPIO35 = BOOT button) and stay free so gates can't disturb boot.
- GPIO2–5, 32 and 46–52 stay free for the I²S lines of the [audio extension](AUDIO-EXTENSION.md) and MIDI over UART. Pins 21/23 (GPIO24/25) and 25/27 are USB.
- The I²C bus on GPIO7/8 is shared with the GT911 touch controller (0x5D or 0x14), the ES8311 codec (0x18) and the camera if fitted (0x36); the DAC and ADC don't clash. Run an I²C scan: depending on the board, the ES7210 can sit at 0x40–0x43, possibly 0x41 like the 8Encoder.

### CV out, unipolar 0–10 V

![CV out unipolar](cv-gate/cv-out-unipolar.svg)

`V = V_DAC × (1 + (R12 + RV1) / R11)`, target gain 4.883.

### CV out, bipolar ±5 V

![CV out bipolar](cv-gate/cv-out-bipolar.svg)

`V = V_DAC × (2 + R32 / (R31 + RV3)) − 5 V` with R32 = R34. Code 0 gives −5 V, code 4095 gives +5 V.

### Gate out

![Gate out](cv-gate/gate-out.svg)

Non-inverting; R51 holds the output at 0 V during boot.

### CV in ±10 V

![CV in](cv-gate/cv-in.svg)

`V_ADC = 1.647 V + 0.1548 × V_in` → ±10 V maps to 0.10…3.19 V. Input impedance ≈ 118 kΩ.

### Gate in

![Gate in](cv-gate/gate-in.svg)

Inverted logic: gate on → GPIO LOW.

## Perfboard prototype

![Placement](cv-gate/perfboard.svg)

- Perfboard 100 × 80 mm. Analog section on top, power and digital at the bottom, silver-wire rails in between.
- Jacks sit in the front panel and are wired to the pads at the top; all sleeves to GND.
- 100 nF directly at the supply pins of U3, U4, U5.
- M1/M2 on female headers. Breakout pin order differs between makers.
- Join GND from J1 and J2 at a single point.

## Netlist

| Net | Connections |
| --- | --- |
| +12V | D1 K, D3 K, C2 +, R1, U3-4, U4-4, U5-8, 100 nF each to GND (C14, C56, C95) |
| −12V | D2 A, D4 A, C3 −, U3-11, U4-11, U5-4, 100 nF each to GND (C15, C57, C96) |
| GND | J1-3…8, J2-2/4, U1 −Vin/0V, C1 −, C2 −, C3 +, C4, C5 −, C6, C7, C8, U2 A, R11, R21, RV3/RV4 end, R51/61/71/81, R52/62/72/82, R93, R103, D92/D102 A, C91, C101, D111/D121 A, R112, R122, Q1/Q2 E, LED cathodes, M1 GND + LDAC, M2 GND + ADDR, all jack sleeves |
| VREF +5V | R1, U2 K, C4, R34, R44, R92, R102 |
| 3V3 | J2-1, M1 VCC, M2 VDD, C5 +, C6, D91 K, D101 K, R113, R123 |
| 5V_USB | J2-3 → JP1-1; JP1-2 → U1 +Vin, C1 + |
| EUR ±12 | J1-9/10 → D1 A; J1-1/2 → D2 K |
| DCDC ±12 | U1 +Vo → C7, D3 A; U1 −Vo → C8, D4 K |
| SDA / SCL | J2-5 / J2-6 → M1, M2 |
| DAC A…D | M1 VA → U3-3, VB → U3-5, VC → U3-10, VD → U3-12 |
| CV1 | U3-2: R11, R12, C11 · U3-1: RV1, C11, R13 · R12–RV1 in series · R13 → jack CV1 |
| CV2 | U3-6: R21, R22, C21 · U3-7: RV2, C21, R23 · R23 → CV2 |
| CV3 | U3-9: R31, R32, R34, C31 · U3-8: R32, C31, R33 · R31–RV3–GND · R33 → CV3 |
| CV4 | U3-13: R41, R42, R44, C41 · U3-14: R42, C41, R43 · R41–RV4–GND · R43 → CV4 |
| Gate out 1 | J2-7 → U4-3, R51 · U4-2: R52, R53 · U4-1: R53, R54, R55 · R54 → GO1 · R55 → D55 A |
| Gate out 2 | J2-8 → U4-5, R61 · U4-6: R62, R63 · U4-7: R63, R64, R65 · R64 → GO2 |
| Gate out 3 | J2-9 → U4-10, R71 · U4-9: R72, R73 · U4-8: R73, R74, R75 · R74 → GO3 |
| Gate out 4 | J2-10 → U4-12, R81 · U4-13: R82, R83 · U4-14: R83, R84, R85 · R84 → GO4 |
| CV in 1 | jack → R91 · node R91, R92, R93, U5-3 · U5-2 = U5-1 · U5-1 → R94 → M2 A0, D91 A, D92 K, C91 |
| CV in 2 | jack → R101 · node R101, R102, R103, U5-5 · U5-6 = U5-7 · U5-7 → R104 → M2 A1, D101 A, D102 K, C101 |
| Gate in 1 | jack → R111 · base: R111, R112, D111 K, Q1 B · Q1 C: R113, J2-11 |
| Gate in 2 | jack → R121 · base: R121, R122, D121 K, Q2 B · Q2 C: R123, J2-12 |

## Bill of materials

Full list as [bom.csv](cv-gate/bom.csv) (semicolon-separated, German).

| Qty | Reference | Part |
| --- | --- | --- |
| 1 | U1 | DC/DC 5 V → ±12 V, 2 W, Mornsun A0512S-2WR3 |
| 1 | U2 | LM4040AIZ-5.0 |
| 2 | U3, U4 | TL074CN |
| 1 | U5 | TL072CP |
| 1 | M1 | MCP4728 breakout |
| 1 | M2 | ADS1115 module |
| 2 | Q1, Q2 | 2N3904 |
| 4 / 4 / 2 | D1–D4 / D91, D92, D101, D102 / D111, D121 | 1N5817 / BAT85 / 1N4148 |
| 4 | D55–D85 | 3 mm LED (optional) |
| 10 | R51, R61, R71, R81, R91, R101, R111, R112, R121, R122 | 100 kΩ |
| 2 / 2 / 2 | R92, R102 / R12, R22 / R93, R103 | 47 kΩ / 36 kΩ / 30 kΩ |
| 4 | R32, R34, R42, R44 | 20 kΩ, 1 % |
| 4 | R53, R63, R73, R83 | 15 kΩ |
| 8 | R11, R21, R52, R62, R72, R82, R113, R123 | 10 kΩ |
| 2 | R31, R41 | 6.8 kΩ |
| 5 | R1, R55, R65, R75, R85 | 2.2 kΩ |
| 6 | R54, R64, R74, R84, R94, R104 | 1 kΩ |
| 4 | R13, R23, R33, R43 | 470 Ω |
| 2 / 2 | RV1, RV2 / RV3, RV4 | multiturn trimmer 5 kΩ / 1 kΩ (Bourns 3296W) |
| 2 | C2, C3 | 47 µF / 25 V |
| 4 | C1, C5, C7, C8 | 10 µF / 25 V |
| 1 | C4 | 1 µF |
| 7 | C6, C14, C15, C56, C57, C95, C96 | 100 nF |
| 2 | C91, C101 | 10 nF |
| 4 | C11, C21, C31, C41 | 100 pF C0G |
| 12 | J10–J41 | Thonkiconn PJ398SM |
| 1 / 1 / 1 | J1 / J2 / JP1 | shrouded header 2×5 (Eurorack) / shrouded header 2×6 / pin header 1×2 + jumper |

For Eurorack-only use, leave out U1, D3, D4, JP1, C1, C7, C8.

## Bring-up and calibration

1. Power up without ICs and breakouts: rails ≈ ±11.7 V, VREF 5.00 V, 3V3 at J2-1.
2. Fit ICs and breakouts, run an I²C scan: 0x41, 0x48, 0x60.
3. CV 1/2: code 2048 → set RV1/RV2 for 5.000 V. Then store a two-point calibration at 1 V and 9 V in MES.
4. CV 3/4: code 4095 → set RV3/RV4 for +5.00 V; check code 0 (≈ −5 V), software corrects the rest.
5. CV inputs by loopback: patch CV OUT 1 → CV IN 1, output 0 V and 8 V, MES computes slope and offset.
6. Gates: high ≈ 8.2 V, low 0 V, no glitch at power-up.

**Notes**

- At ±11.7 V a TL074 typically reaches about +10.2 V. If the top value clips, limit to 9.9 V or fit a rail-to-rail part (e.g. OPA4197 on an SO-14 adapter).
- Whether the DevKitC-1 5V pin is live depends on which USB port is used: measure first.
- Hum in Eurorack mode: ground loop through J2; use the same power strip or a USB isolator.

## Firmware

| Quantity | Formula (nominal; replaced by calibration values in NVS) |
| --- | --- |
| CV 1/2 | `V = code × 2.048 / 4096 × 4.883` |
| CV 3/4 | `V = code × 2.048 / 4096 × 4.883 − 5` |
| CV in | `V_in = (raw × 4.096 / 32768 − 1.647) / 0.1548` |
| Gate in | `gate = !gpio_get_level(15)` |

- MCP4728: internal 2.048 V reference (VREF = 1), gain ×1, LDAC tied to GND.
- ADS1115: PGA ±4.096 V, single-ended A0/A1, 860 SPS → ≈ 430 readings/s per channel (modulation, not audio).
- GPIO4–7 as outputs, LOW after reset. GPIO15/16 as inputs (external pull-ups R113/R123).
