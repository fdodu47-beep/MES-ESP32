# Prototype board MIDI + audio (4 × 6 cm perfboard)

Draft · **English** · [Deutsch](PROTOBOARD.de.md)

A small board for the MES pro console. It carries the MIDI circuit (IN with optocoupler, OUT with transistor) and distributes power and I²S to the two audio modules. Only one bundle of 11 wires comes from the P4. Circuit: [MIDI.md](MIDI.md) and [AUDIO-EXTENSION.md](AUDIO-EXTENSION.md), pins: [BASEBOARD.md](BASEBOARD.md).

**Status:** the layout has been checked against the circuit by script (`tools/gen_protoboard.py`) but has not been built. The firmware does not support MIDI over UART or the external I²S modules yet; until then only voltages and wiring can be tested.

![Component side](protoboard/top.svg)

## 1. Board and mounting

- 4 × 6 cm perfboard with single pads, 14 × 20 holes at 2.54 mm pitch. Letters A–T run along the long side, numbers 1–14 along the short side. Lay it landscape, A on the left, row 1 towards the sockets.
- The letters are printed on the board. If your numbers differ, the drawing applies.
- **Mounting:** 4 × M2×6 through the corner holes into the posts (Ø 5 mm, 1.6 mm core hole) on the shelf of the connector plate. The holes of a board that looks identical are 2.0 mm in diameter and 55.2 × 35.2 mm apart; measure your own. If the screw binds, drill to 2.2 mm.
- The four corner pads of the grid (A1, T1, A14, T14) stay free. There are 3 mm below the board: cut wire ends short. Parts at most 12 mm high: the display board above leaves only about 18 mm (front) to 21 mm (rear), so upright pin headers with Dupont sockets do not fit.

## 2. Placement

| Part | Value | Holes | Note |
| --- | --- | --- | --- |
| J1 | angled pin header (90°) 1×11, pins pointing outwards | C14 – M14 | to the P4 |
| J2 | 4 wires, soldered directly | B1 – E1 | MIDI IN |
| J3 | 4 wires, soldered directly | I1 – L1 | MIDI OUT |
| J4 | 6 wires, soldered directly | N1 – S1 | PCM5102 (AUDIO OUT) |
| J5 | angled pin header (90°) 1×7, pins pointing outwards | T5 – T11 | PCM1808 (AUDIO IN) |
| U1 | optocoupler H11L1 + DIP-6 socket | C8 – C10, F8 – F10 | pin 1 at C8, notch towards row 1 |
| Q1 | BC547B | M5, M6, M7 | E at M5, B at M6, C at M7; flat side towards J5 |
| D1 | 1N4148 | B7 – B10 | band at B7 |
| R1 | 220 Ω | C3 – C7 |  |
| R2 | 1 kΩ | A13 – E13 |  |
| R4 | 33 Ω, ½ W | G4 – L4 | short-circuit proof |
| R5 | 10 Ω | L3 – P3 |  |
| R6 | 1 kΩ | K6 – K10 |  |
| R7 | 10 kΩ | O6 – O10 |  |
| R8 | 33 Ω | R8 – R12 | MCLK |
| R9 | 33 Ω | O5 – S5 | BCLK |
| R10 | 33 Ω | L8 – L12 | WS |
| C1 | 100 nF | G8 – G10 |  |
| C4 | 100 nF | M10 – M12 |  |
| C2 | electrolytic 10 µF / 16 V | H6, H7 | plus at H6 |
| C3 | electrolytic 10 µF / 16 V | Q11, P11 | plus at Q11 |

Resistors lie flat, about 1 mm above the board, so that their leads touch no other pads on the top side. A 2N3904 has the reverse pin order and must be turned by 180°.

## 3. Wiring on the solder side

![Solder side](protoboard/solder.svg)

**Bare wire** (e.g. 0.5 mm tinned copper), soldered to every pad it crosses:

| Net | Path |
| --- | --- |
| MIDI IN, isolated | B7 → C7 → C8<br>C3 → C2 → D2 → D1<br>B10 → B9 → D9 → D3 → E3 → E1 |
| RX | A13 → D13 → D14<br>D13 → D12 → F12 → F10 |
| 3V3 | E13 → E14<br>F8 → G8 → G4<br>G6 → H6 |
| GND | F9 → M9 → M10 → S10 → S9 → T9<br>F14 → F13 → H13 → H7 → I7 → I1<br>G9 → G10<br>H13 → H14<br>I5 → N5 → N1<br>N2 → R2 → R1<br>P10 → P11 |
| MIDI OUT | K1 → K4 → L4<br>L1 → L3<br>K6 → O6<br>M7 → P7 → P3 |
| 5V | M12 → Q12 → Q11 → T11 |
| I²S clocks | S5 → T5<br>R8 → T8<br>M14 → R14 → R12<br>L8 → Q8 → Q7 → T7<br>K14 → K13 → L13 → L12 |

**Insulated wire** (wire-wrap or enamelled wire), numbers as in the picture:

| No. | Signal | from | to |
| --- | --- | --- | --- |
| 1 | TX | C14 | K10 |
| 2 | 3V3 | F8 | E13 |
| 3 | 3V3 | G8 | T10 |
| 4 | 5V | G14 | M12 |
| 5 | 5V | T11 | S1 |
| 6 | DOUT | J14 | P1 |
| 7 | DIN | I14 | T6 |
| 8 | BCLK | L14 | O5 |
| 9 | BCLK | S5 | O1 |
| 10 | WS | T7 | Q1 |

Two grid steps stay clear between MIDI IN (purple) and all other lines. Do not route anything else there, or the galvanic isolation is lost.

## 4. Connections

Cables: J1 and J5 plug on sideways with Dupont sockets. At J2, J3 and J4 the wires are soldered in directly, because the socket boards sit right in front of that edge. At the modules and socket boards solder from the top. I²S cables at most 15 cm.

### J1 – to the P4 (or ESP32-S3)

| Hole | Signal | P4 header, pin | ESP32-S3 |
| --- | --- | --- | --- |
| C14 | MIDI_TX | 32 (GPIO49) | GPIO17 |
| D14 | MIDI_RX | 34 (GPIO50) | GPIO18 |
| E14 | 3.3 V | 2 | 3V3 |
| F14 | GND | 33 | GND |
| G14 | 5 V | 1 | 5V |
| H14 | GND | 40 | GND |
| I14 | I2S_DIN (from the ADC) | 38 (GPIO52) | GPIO39 |
| J14 | I2S_DOUT (to the DAC) | 36 (GPIO51) | GPIO42 |
| K14 | I2S_WS | 39 (GPIO48) | GPIO41 |
| L14 | I2S_BCLK | 37 (GPIO47) | GPIO40 |
| M14 | I2S_MCLK | 35 (GPIO46) | GPIO21 |

### J2 / J3 – DIN-5 socket boards

| Pin | J2 MIDI IN | J3 MIDI OUT |
| --- | --- | --- |
| 2 | B1, **do not connect** | I1, GND (shield) |
| 3 | C1, unused | J1, unused |
| 4 | D1 | K1 |
| 5 | E1 | L1 |

The order matches the 2–5 printed on the socket board; 1 and S stay unused. Check with a continuity tester before first use: seen from the front, pins 4 and 5 are directly to the left and right of the middle pin 2.

### J4 – PCM5102 (AUDIO OUT)

| Hole | Module | Signal |
| --- | --- | --- |
| N1 | SCK | GND |
| O1 | BCK | BCLK |
| P1 | DIN | DOUT |
| Q1 | LCK | WS |
| R1 | GND | GND |
| S1 | VIN | 5 V |

### J5 – PCM1808 (AUDIO IN)

| Hole | Module | Signal |
| --- | --- | --- |
| T5 | BCK | BCLK |
| T6 | OUT | DIN |
| T7 | LRC | WS |
| T8 | SCK | MCLK |
| T9 | GND | GND |
| T10 | 3.3V | 3.3 V |
| T11 | +5V | 5 V, on the other side of the module |

- The product picture hides the module's 5 V pad. Check the print first, then connect T11: 5 V on the 3.3 V pin destroys the converter.
- Tie FMY, MD0 and MD1 on the module to GND if it has no pull-downs of its own.
- The input socket (TRRS board) goes **directly** to the PCM1808, not through this board: TIP → LIN, RING1 → RIN, RING2 and SLEEVE → GND. Keep it short and away from MIDI and USB.

## 5. Checks before power-up

1. Without U1 and without cables: no continuity between 3V3 (E14), 5V (G14) and GND (F14). The electrolytics charge briefly while measuring.
2. No continuity between D1 or E1 (MIDI IN) and GND.
3. Continuity from U1 socket pin 6 to E14, pin 5 to F14, pin 4 to D14.
4. Connect J1 only and power up: 3.3 V between socket pins 6 and 5, 5 V at S1 and T11, 3.3 V at T10.
5. Switch off, insert U1, then connect modules and sockets one by one (solder the wires of J2 to J4 only now). Without a MIDI cable RX (D14) is at about 3.3 V.
