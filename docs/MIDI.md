# MIDI module for MES (DIN / TRS, 3.3 V)

Draft · [Deutsch](MIDI.de.md) · for MES mini (ESP32-S3-DevKitC-1 N16R8) and MES pro (Waveshare ESP32-P4 4.3")

This module adds classic MIDI to MES: **MIDI IN** through an optocoupler and **MIDI OUT** through a transistor stage. It is designed for 3.3 V logic following the current MIDI specification. It is built on stripboard (18 × 11 holes, about 46 × 28 mm), with either DIN-5 or 3.5 mm TRS (type A) sockets. USB MIDI over the native USB port is not affected.

The circuit is calculated and the layout has been checked against the netlist by script, but it has not been built yet. Labels inside the drawings are in German.

![Stripboard, component side](midi/stripboard-top.svg)

---

## Contents

1. [Overview](#1-overview)
2. [Ready-made alternatives](#2-ready-made-alternatives)
3. [Schematic](#3-schematic)
4. [Netlist](#4-netlist)
5. [Stripboard layout](#5-stripboard-layout)
6. [Parts list](#6-parts-list)
7. [Socket wiring DIN / TRS](#7-socket-wiring-din--trs)
8. [Connection to the ESP32-S3](#8-connection-to-the-esp32-s3)
9. [Firmware (ESP-IDF)](#9-firmware-esp-idf)
10. [Using it with the ESP32-P4](#10-using-it-with-the-esp32-p4)
11. [Assembly and bring-up](#11-assembly-and-bring-up)

---

## 1. Overview

| Property | Value |
|---|---|
| Logic level | 3.3 V |
| Supply | 3V3 from the ESP32 board, a few mA |
| Interface to the ESP32 | UART, 31 250 baud, 8N1 |
| Pins | TX = GPIO17, RX = GPIO18 (ESP32-S3, configurable) |
| MIDI IN | H11L1 optocoupler, galvanically isolated |
| MIDI OUT | BC547B NPN transistor, short-circuit proof, TX inverted |
| Board | stripboard 18 × 11 holes, 3 track cuts, 2 wire links |
| Sockets | DIN-5 (180°) or 3.5 mm stereo jack TRS type A |

**Important:** cheap “Arduino MIDI shields” are usually designed for 5 V and do not fit the ESP32 directly. The classic 220 Ω resistors on MIDI OUT are for 5 V only; at 3.3 V use 33 Ω and 10 Ω.

---

## 2. Ready-made alternatives

If you do not want to build it yourself, any of these 3.3 V boards can be connected over UART (3V3, GND, TX, RX):

| Board | Features | Note |
|---|---|---|
| **Adafruit MIDI FeatherWing Kit** (product 4740) | DIN in + out, 3 V optocoupler, TX/RX LEDs, pads for 3.5 mm TRS sockets | about $7, needs soldering, sometimes out of stock |
| **Data Point “MIDI Serial Interface (3.3v)”** (Tindie/Lectronz) | fully assembled, H11L1, DIN in + out | ships from the UK |
| **Elektor MIDI I/O Breakout (190070)** | one board per port (in, out or thru), 3.3 V/5 V selectable, DIN, 3.5 or 2.5 mm TRS | bare PCB, self-assembly |

Sources:
- https://www.adafruit.com/product/4740 and https://learn.adafruit.com/adafruit-midi-featherwing
- https://www.tindie.com/products/data_point_ltd/midi-serial-interface-33v
- https://www.elektormagazine.com/articles/midi-i-o-breakout-board-supports-din-and-trs-connectors

The module below is cheaper, smaller and made for MES (TRS, flat case, boot protection on the output).

---

## 3. Schematic

### 3.1 MIDI IN

![MIDI IN](midi/midi-in.svg)

- **R1 220 Ω** limits the current through the optocoupler LED.
- **D1** sits anti-parallel to the LED (cathode to pin 1, anode to pin 2) and protects it from a miswired cable (e.g. TRS type B).
- **Pin 2 of the IN socket stays unconnected**, otherwise the galvanic isolation is lost (ground loops).
- **R2 1 kΩ** is the pull-up for the H11L1's open-collector output. Idle: RX = high, as the UART expects. When MIDI current flows (logic 0), the H11L1 pulls RX low.

### 3.2 MIDI OUT

![MIDI OUT](midi/midi-out.svg)

- **R4 33 Ω (½ W) and R5 10 Ω** are the MIDI specification values for 3.3 V senders. R4 is ½ W because a short from pin 4 to GND draws about 100 mA.
- **Q1** switches the current loop. The GPIO only supplies the base current (about 2.6 mA through R6) and is protected from shorts at the socket.
- **R7 10 kΩ** keeps Q1 off while the ESP32 boots and the pin is still floating, so the module sends no garbage at power-up.
- Because Q1 inverts the signal, **TX is inverted in firmware** (see section 9). Idle: TX pin low → Q1 off → no current = MIDI “1” (idle).

### 3.3 Supply and connector J1

![Supply and J1](midi/power.svg)

C1 sits on the board right next to the optocoupler, C2 buffers the 3V3 line.

---

## 4. Netlist

Part pins: resistors/capacitors 1 = top, 2 = bottom (as placed); Q1: 1 = E, 2 = B, 3 = C; D1: 1 = cathode, 2 = anode; C2: 1 = plus.

| Net | Connections |
|---|---|
| 3V3 | J1.2, R4.1, U1.6, R2.1, C1.1, C2.+ |
| GND | J1.4, J3.pin2, Q1.E, R7.1, U1.4, C1.2, C2.− |
| OUT4 | J3.pin4, R4.2 |
| OUT5 | J3.pin5, R5.1 |
| COLL | R5.2, Q1.C |
| BASE | Q1.B, R7.2, R6.1 |
| TX | R6.2, J1.1 |
| OPTO_A | R1.1, D1.K, U1.1 |
| IN5 | J2.pin5, D1.A, U1.2 |
| NC | J2.pin2, U1.3 (both unconnected) |
| IN4 | J2.pin4, R1.2 |
| RX | U1.5, R2.2, J1.3 |

The stripboard layout was checked against this netlist by script: all 12 nets match, no stray connections.

---

## 5. Stripboard layout

Strips run **horizontally** (rows A–K), columns 1–18, 2.54 mm pitch. Positions are given as row/column, e.g. H/7. The component side is shown in the picture at the top.

![Solder side, mirrored, with track cuts](midi/stripboard-bottom.svg)

Text version (component side):

```
        1   2   3   4   5   6   7   8   9  10  11  12  13  14  15  16  17  18
  A     ·   ·   ·  R4   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·  W1   ·   ·    3V3
  B    J3   ·   ·  R4   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·    OUT4
  C    J3   ·   ·   ·   ·  R5   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·    OUT5
  D    J3   ·   ·   ·   ·   ·   ·  Q1   ·  R7   ·   ·   ·   ·   ·   ·  W2   ·    GND
  E     ·   ·   ·   ·   ·   ·   ·  Q1   ·  R7   ·  R6   ·   ·   ·   ·   ·   ·    BASE
  F     ·   ·   ·   ·   ·  R5   ·  Q1   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·    COLL
  G     ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·  R6   ·   ·   ·   ·   ·  J1    TX
  H     ·   ·  R1  D1   ·  U1  XX   ·  U1  R2   ·  C1   ·  C2   ·  W1   ·  J1    OPTO_A | 3V3
  I    J2   ·   ·  D1   ·  U1  XX   ·  U1  R2   ·   ·   ·   ·   ·   ·   ·  J1    IN5    | RX
  J    J2   ·   ·   ·   ·  U1  XX   ·  U1   ·   ·  C1   ·  C2   ·   ·  W2  J1    NC     | GND
  K    J2   ·  R1   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·   ·    IN4
```

`XX` = track cut (break the copper strip). In rows H, I and J the input net is left of the cut, the optocoupler's output net is right of it.

### 5.1 Track cuts (solder side)

| Row | Column | Purpose |
|---|---|---|
| H | 7 | separates U1 pin 1 (A) from pin 6 (VCC) |
| I | 7 | separates U1 pin 2 (K) from pin 5 (VO) |
| J | 7 | separates U1 pin 3 (n.c.) from pin 4 (GND) |

Seen from the solder side, column 7 is mirrored (12th hole from the left with 18 columns). Turn a 3–4 mm drill bit by hand in the hole and check with a magnifier or continuity tester.

### 5.2 Placement

| Part | Value | Position | Note |
|---|---|---|---|
| J3 | pin header 1×3, MIDI OUT | B/1 – D/1 | pin 4 top (B), 5 (C), 2 bottom (D) |
| R4 | 33 Ω ½ W | A/4 – B/4 | standing |
| R5 | 10 Ω | C/6 – F/6 | standing |
| Q1 | BC547B | D/8, E/8, F/8 | E top (D), B middle (E), C bottom (F) |
| R7 | 10 kΩ | D/10 – E/10 | standing |
| R6 | 1 kΩ | E/12 – G/12 | standing |
| U1 | H11L1 in socket | H/6 – J/9 | pin 1 top left (H/6), notch up |
| J2 | pin header 1×3, MIDI IN | I/1 – K/1 | pin 5 top (I), 2 (J), 4 bottom (K) |
| R1 | 220 Ω | H/3 – K/3 | standing |
| D1 | 1N4148 | H/4 – I/4 | band (cathode) up in H |
| R2 | 1 kΩ | H/10 – I/10 | standing |
| C1 | 100 nF | H/12 – J/12 | |
| C2 | 10 µF / 16 V | H/14 – J/14 | plus up in H |
| J1 | pin header 1×4, ESP32 | G/18 – J/18 | from top: TX, 3V3, RX, GND |
| W1 | wire link 3V3 | A/16 – H/16 | insulated wire |
| W2 | wire link GND | D/17 – J/17 | insulated wire |

---

## 6. Parts list

Also as [midi/bom.csv](midi/bom.csv) (German).

| Ref. | Qty | Part | Package | Note |
|---|---|---|---|---|
| U1 | 1 | Optocoupler H11L1 (H11L1M) | DIP-6 | Schmitt-trigger output, works from 3 V |
| – | 1 | IC socket, 6 pins | DIP-6 | optional, recommended |
| Q1 | 1 | NPN transistor BC547B | TO-92 | BC548/BC550 also work; 2N3904 has E-B-C → insert rotated by 180° |
| D1 | 1 | Diode 1N4148 | DO-35 | reverse protection for the opto LED |
| R1 | 1 | Resistor 220 Ω | ¼ W, metal film | |
| R2, R6 | 2 | Resistor 1 kΩ | ¼ W | RX pull-up / base resistor |
| R4 | 1 | Resistor 33 Ω | ½ W | short-circuit proof |
| R5 | 1 | Resistor 10 Ω | ¼ W | |
| R7 | 1 | Resistor 10 kΩ | ¼ W | boot protection |
| C1 | 1 | Ceramic capacitor 100 nF | 5.08 mm pitch | |
| C2 | 1 | Electrolytic 10 µF / 16 V | radial | |
| J1 | 1 | Pin header 1×4 | 2.54 mm | or JST-XH 4-pin |
| J2, J3 | 2 | Pin header 1×3 | 2.54 mm | cable to the case sockets |
| – | 2 | 3.5 mm stereo jack socket **or** DIN socket 5-pin 180° | panel mount | TRS is flatter and fits the MES case better |
| – | 1 | Stripboard | 2.54 mm | cut to 18 × 11 holes |
| W1, W2 | – | Insulated hook-up wire | 0.5 mm | wire links |
| – | optional | Adapter cable TRS type A ↔ DIN | | for DIN devices |

All standard through-hole parts (e.g. Reichelt, Conrad, BerryBase).

**Substitute for the H11L1:** a 6N138 also works at 3.3 V but needs a different circuit – not a drop-in replacement.

---

## 7. Socket wiring DIN / TRS

| Signal | DIN 5-pin | TRS type A (MIDI standard) | On the module (J2/J3) |
|---|---|---|---|
| Current source | pin 4 | tip | “4” |
| Current sink | pin 5 | ring | “5” |
| Shield / GND | pin 2 | sleeve | “2” |

- On **MIDI IN**, pin 2 / sleeve stays unconnected.
- On **MIDI OUT**, pin 2 / sleeve goes to GND.
- Some older devices use **TRS type B** (tip and ring swapped). Adapters exist; D1 protects the input if they are mixed up.
- Recommended for the flat MES case: two 3.5 mm sockets (TRS type A), DIN devices via adapter cable.

---

## 8. Connection to the ESP32-S3

| J1 | Signal | ESP32-S3-DevKitC-1 |
|---|---|---|
| 1 | TX | GPIO17 |
| 2 | 3V3 | 3V3 |
| 3 | RX | GPIO18 |
| 4 | GND | GND |

GPIO17/18 are the usual UART1 pins and do not clash with the 8Encoder (GPIO1/2), display (GPIO9–14), LEDs (GPIO38/48) or the [CV/gate module](CV-GATE.md) (GPIO4–7, 15/16).

Do not use on the N16R8:

| GPIO | Used by |
|---|---|
| 19, 20 | USB (USB audio/USB MIDI) |
| 26–32 | flash |
| 33–37 | octal PSRAM |
| 43, 44 | UART0 / console |
| 0, 3, 45, 46 | strapping pins (better avoid) |

---

## 9. Firmware (ESP-IDF)

The firmware supports the module in `main/midi_din.c` (UART1, 31 250 baud, 8N1). Tested on the PC, not yet with assembled hardware.

| | MES mini (ESP32-S3) | MES pro (ESP32-P4) | menuconfig |
|---|---|---|---|
| TX (MIDI OUT) | GPIO17 | GPIO49 | `SYNTH_MIDI_DIN_TX` |
| RX (MIDI IN) | GPIO18 | GPIO50 | `SYNTH_MIDI_DIN_RX` |

Setting both pins to -1 switches the MIDI sockets off. Without a connected module the defaults do no harm.

- **MIDI IN** is always active and works like USB MIDI: notes, controllers, Bank Select, Program Change, pitch bend, clock/start/stop, on all channels. SysEx is skipped.
- **MIDI OUT** optionally sends the notes of the sequencer and arpeggiator (channel 1) and forwards the input (thru, without SysEx). Both settings are in the web interface under "Arpeggiator & play aids" and are off by default. The MES does not send a clock of its own yet.
- **Clock:** if MIDI clock arrives over USB and the socket at the same time, the first source applies until it has been silent for 0.5 s.
- **TX is inverted** (transistor stage), RX is not (the H11L1 already delivers the right level). `uart_set_line_inverse` must come before `uart_set_pin`, otherwise the pin briefly sends a garbage byte.
- The log on the UART port names the pins in use at boot. While data is flowing it shows every 2 s how many messages were received and sent.

---

## 10. Using it with the ESP32-P4

The module works on the ESP32-P4 **without any change to the board**:

- The P4 also uses 3.3 V logic and can route any UART to free pins through the GPIO matrix.
- The module only needs 3V3, GND and two GPIOs.
- The code is the same ESP-IDF UART driver; just with other pins (TX GPIO49, RX GPIO50, preset).
- On the **Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3** many GPIOs are taken by display, touch, audio and camera. According to [CV-GATE.md](CV-GATE.md), GPIO2–5, 32 and 46–52 stay free for I²S ([audio extension](AUDIO-EXTENSION.md)) and MIDI. MIDI uses GPIO49 (pin 32) and GPIO50 (pin 34) of the 40-pin header, see [BASEBOARD.md](BASEBOARD.md).
- Do not use: GPIO7/8 (I²C), GPIO21/22/28–31 (CV/gate), GPIO24/25 (USB), GPIO34–38 (strapping, GPIO35 = BOOT).
- The board's 3V3 supply is enough; the module draws only a few mA.

---

## 11. Assembly and bring-up

### 11.1 Soldering order

1. Cut the board to 18 × 11 holes, drill the cuts at H/7, I/7, J/7 and check them.
2. Wire links W1 (A/16 → H/16) and W2 (D/17 → J/17).
3. Resistors standing, then D1 (band up), then the IC socket.
4. C1, C2 (plus up), Q1 (base in the middle, row E).
5. Pin headers J1–J3, then the H11L1 in its socket (pin 1 top left).
6. Before connecting for the first time: there must be **no** short between 3V3 and GND.

### 11.2 Test

1. **Measure without the IC:** 3.3 V between socket pin 6 and pin 4; J3 pin 4 is at 3.3 V through 33 Ω.
2. **Idle levels:** with the IC fitted and no MIDI cable, RX is at about 3.3 V. Q1 is off, J3 pin 5 has no connection to GND.
3. **Loopback:** connect MIDI OUT to MIDI IN with a cable, switch on "Send notes to the MIDI socket" in the web interface (leave thru off, otherwise the notes circulate endlessly) and start the sequencer. In the log on the UART port, "empfangen" (received) and "gesendet" (sent) must rise at the same rate.
4. **With a real device:** keyboard to IN, synth to OUT. If nothing arrives, check TRS type A/B and the output setting first.

### 11.3 Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| Nothing arrives (IN) | TRS type B or cable swapped | A/B adapter, check wiring |
| Garbage at power-up (OUT) | TX active before inversion | is R7 fitted? |
| Receiver does not react (OUT) | output not switched on or Q1 turned round | switch on "Send notes to the MIDI socket", check E/B/C |
| Hum in the audio | pin 2 on IN connected to GND | leave pin 2 / sleeve on IN unconnected |
| RX stuck low | opto inserted wrong way / D1 reversed | check notch and diode band |
