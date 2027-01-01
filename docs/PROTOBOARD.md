# Prototype board MIDI + audio (4 × 6 cm perfboard)

Draft · **English** · [Deutsch](PROTOBOARD.de.md)

A small board for the MES pro console. It carries the MIDI circuit (IN with optocoupler, OUT with transistor) and distributes power and I²S to the two audio modules. A 10-way ribbon cable carries all signals from the P4, three single wires bring 5 V, 3.3 V and ground. Circuit: [MIDI.md](MIDI.md) and [AUDIO-EXTENSION.md](AUDIO-EXTENSION.md), pins: [BASEBOARD.md](BASEBOARD.md).

**Status:** the layout has been checked against the circuit by script (`tools/gen_protoboard.py`) but has not been built. The firmware does not support MIDI over UART or the external I²S modules yet; until then only voltages and wiring can be tested.

![Component side](protoboard/top.svg)

## 1. Board and mounting

- 4 × 6 cm perfboard with single pads, 14 × 20 holes at 2.54 mm pitch. Letters A–T run along the long side, numbers 1–14 along the short side. Lay it landscape, A on the left, row 1 towards the sockets.
- The letters are printed on the board. If your numbers differ, the drawing applies.
- **Mounting:** 4 × M2×6 through the corner holes into the posts (Ø 5 mm, 1.6 mm core hole) on the shelf of the connector plate. The holes of a board that looks identical are 2.0 mm in diameter and 55.2 × 35.2 mm apart; measure your own. If the screw binds, drill to 2.2 mm.
- The four corner pads of the grid (A1, T1, A14, T14) stay free. There are 3 mm below the board: cut wire ends short. Parts at most 12 mm high. In the console the display board sits about 17 mm (row 14) to 25 mm (row 1) above it, and under the display bar (columns G–L) only about 9 to 17 mm are free. Upright headers with plugs do not fit there, so J1 and J5 are right-angle types.

## 2. Placement

| Part | Value | Holes | Note |
| --- | --- | --- | --- |
| J1 | box header 2×5, right-angle (IDC, 2.54 mm) | S7 – S11, T7 – T11 | ribbon from the P4; opening to the right, notch on top, pin 1 at S7 |
| J2 | 4 wires, soldered directly | B1 – E1 | MIDI IN |
| J3 | 4 wires, soldered directly | I1 – L1 | MIDI OUT |
| J4 | 6 wires, soldered directly | N1 – S1 | PCM5102 (AUDIO OUT) |
| J5 | angled pin header (90°) 1×7, pins pointing outwards | J14 – P14 | PCM1808 (AUDIO IN) |
| J6 | 3 wires, soldered directly | H14, I14, L13 | 3.3 V, 5 V and GND from the P4 |
| U1 | optocoupler H11L1 + DIP-6 socket | D7 – D9, G7 – G9 | pin 1 at D7, notch towards row 1 |
| Q1 | BC547B | L6, L7, L8 | C at L6, B at L7, E at L8; flat side towards U1 |
| D1 | 1N4148 | C4 – C7 | band at C7 |
| R1 | 220 Ω | D2 – D6 |  |
| R2 | 1 kΩ | H9 – H13 |  |
| R4 | 33 Ω, ½ W | J2 – J7 | short-circuit proof |
| R5 | 10 Ω | M1 – M5 |  |
| R6 | 1 kΩ | N7 – R7 |  |
| R7 | 10 kΩ | N2 – N6 |  |
| R8 | 33 Ω | M13 – Q13 | MCLK |
| R9 | 33 Ω | O2 – O6 | BCLK |
| R10 | 33 Ω | N12 – R12 | WS |
| C1 | 100 nF | H6 – H8 |  |
| C4 | 100 nF | I11 – I13 |  |
| C2 | electrolytic 10 µF / 16 V | H3, H4 | plus at H4 |
| C3 | electrolytic 10 µF / 16 V | R3, S3 | plus at S3 |

Resistors lie flat, about 1 mm above the board, so that their leads touch no other pads on the top side. A 2N3904 has the reverse pin order and must be turned by 180°.

## 3. Wiring on the solder side

![Solder side](protoboard/solder.svg)

**Bare wire** (e.g. 0.5 mm tinned copper), soldered to every pad it crosses:

| Net | Path |
| --- | --- |
| MIDI IN, isolated | D1 → D2<br>D6 → D7 → C7<br>E1 → E3 → C3 → C4 → B4 → B8 → D8 |
| RX | G9 → H9 |
| 3V3 | K14 → K13 → J13 → J12 → F12 → F7 → H7 → H4<br>H7 → J7<br>H12 → H14 |
| GND | R1 → R3 → K3 → K8 → L8 → L11 → S11<br>I1 → H1 → H3 → K3<br>N1 → N3<br>G8 → I8 → K8<br>I8 → I11<br>L11 → L14 |
| MIDI OUT | K1 → K2 → J2<br>L1 → M1<br>M5 → M6 → L6<br>L7 → N7 → N6<br>R7 → S7 |
| 5V | S1 → S3<br>I13 → I14 → J14 |
| I²S clocks | M13 → M14<br>O1 → O2<br>N12 → N14<br>R12 → T12 → T11 |

**Insulated wire** (wire-wrap or enamelled wire), numbers as in the picture:

| No. | Signal | from | to |
| --- | --- | --- | --- |
| 1 | RX | S8 | H9 |
| 2 | 5V | S3 | I13 |
| 3 | GND | S11 | T8 |
| 4 | DOUT | S9 | P1 |
| 5 | DIN | S10 | O14 |
| 6 | MCLK | T9 | Q13 |
| 7 | BCLK | T10 | O6 |
| 8 | BCLK | O2 | P14 |
| 9 | WS | Q1 | N12 |

Two grid steps stay clear between MIDI IN (purple) and all other lines. Do not route anything else there, or the galvanic isolation is lost.

## 4. Connections

Cables: J5 plugs on sideways with Dupont sockets. At J2, J3, J4 and J6 the wires are soldered in directly. At the modules and socket boards solder from the top. I²S cables and the ribbon at most 15 cm.

### J1 – ribbon cable to the P4

- **Cable:** 10-way ribbon, 1.27 mm pitch, with a 2×5 IDC socket (2.54 mm) at both ends, 10 to 15 cm. Ready-made ones are sold as "IDC 10-pin cable".
- **At the P4:** the board has a female header. Put a 2×5 pin header with its short pins into the last five rows, the end where the board says **48 and GND**. The other end of these five rows is **32 and 49**. The cable socket goes onto the long pins.
- **Direction:** the red wire (wire 1) belongs to the row **32 / 49**, not to the end 48 / GND. At this board the box header's notch takes care of it.
- **Wire number is not the P4 pin number:** Waveshare counts the two rows the other way round than a ribbon connector, so each pair is swapped. The table already takes this into account.

| Ribbon wire | Hole | Signal | Print on the P4 | P4 pin |
| --- | --- | --- | --- | --- |
| 1 | S7 | MIDI_TX | 49 | 32 |
| 2 | T7 | free | 32 | 31 |
| 3 | S8 | MIDI_RX | 50 | 34 |
| 4 | T8 | GND | GND | 33 |
| 5 | S9 | I2S_DOUT (to the DAC) | 51 | 36 |
| 6 | T9 | I2S_MCLK | 46 | 35 |
| 7 | S10 | I2S_DIN (from the ADC) | 52 | 38 |
| 8 | T10 | I2S_BCLK | 47 | 37 |
| 9 | S11 | GND | GND | 40 |
| 10 | T11 | I2S_WS | 48 | 39 |

There is no supply voltage on these five rows. **Never plug it into the other end of the header:** 5V and 3V3 are there, which destroys this board or the P4. Plug the cable only with the power off and check before power-up (section 5).

With an ESP32-S3 instead of the P4: TX GPIO17, RX GPIO18, DOUT GPIO42, MCLK GPIO21, DIN GPIO39, BCLK GPIO40, WS GPIO41, with single wires.

### J6 – power from the P4

| Hole | Signal | Print on the P4 | P4 pin |
| --- | --- | --- | --- |
| H14 | 3.3 V | 3V3 (last row, inner side) | 2 |
| I14 | 5 V | 5V (last row, board edge) | 1 |
| L13 | GND | GND (third row, board edge) | 5 |

The three sockets are at the other end of the header, 5V and 3V3 right next to each other. Use different colours (red for 5 V, orange for 3.3 V, black for GND) and measure before the modules are connected: swapped, they destroy the modules. Do not leave out the GND wire, even though the ribbon carries ground as well.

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
| J14 | +5V | 5 V, on the other side of the module |
| K14 | 3.3V | 3.3 V |
| L14 | GND | GND |
| M14 | SCK | MCLK |
| N14 | LRC | WS |
| O14 | OUT | DIN |
| P14 | BCK | BCLK |

- The product picture hides the module's 5 V pad. Check the print first, then connect J14: 5 V on the 3.3 V pin destroys the converter.
- Tie FMY, MD0 and MD1 on the module to GND if it has no pull-downs of its own.
- The input socket (TRRS board) goes **directly** to the PCM1808, not through this board: TIP → LIN, RING1 → RIN, RING2 and SLEEVE → GND. Keep it short and away from MIDI and USB.

## 5. Checks before power-up

1. Without U1 and without cables: no continuity between 3V3 (H14), 5V (I14) and GND (L14). The electrolytics charge briefly while measuring.
2. No continuity between D1 or E1 (MIDI IN) and GND.
3. Continuity from U1 socket pin 6 to H14, pin 5 to L14, pin 4 to S8.
4. Plug in the ribbon with the P4 switched off, J6 still open at the P4: continuity from L14 to the metal shell of a USB socket on the P4 and from S7 to the print 49, none from L14 to 5V or 3V3.
5. Connect J1 and J6 only and power up: 3.3 V between socket pins 6 and 5, 5 V at S1 and J14, 3.3 V at K14.
6. Switch off, insert U1, then connect modules and sockets one by one (solder the wires of J2 to J4 only now). Without a MIDI cable RX (S8) is at about 3.3 V.
