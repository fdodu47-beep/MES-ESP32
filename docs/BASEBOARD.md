# MES base board: prototype carrier for ESP32-S3 and ESP32-P4

Draft · [Deutsch](BASEBOARD.de.md) · for MES mini (ESP32-S3-DevKitC-1 N16R8) and MES pro (Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3)

The base board is a Eurocard-size perfboard (160 × 100 mm) that carries **either** the ESP32-S3 (plugged in) or the ESP32-P4 (via a 40-way ribbon cable). Both share the same lines, the **MES bus**. All add-on boards connect to it through fixed connectors: CV/gate, audio in/out, MIDI in/out, 8Encoder (eight-knob unit) and, on the S3 only, the display. To switch platforms you swap the MCU board and two jumpers; modules and cables stay, and the firmware picks the pins per platform.

The circuit is calculated but not yet built.

![Block diagram](baseboard/block.svg)

> **Connect only one MCU board at a time.** With the S3 plugged in and the P4 on the ribbon cable, two chips drive the same lines against each other.

---

## 1. MES bus: signals and pinout

Each bus signal is wired three times: S3 socket, P4 box header J_P4 and the module connector. The CV/gate and MIDI pinouts are unchanged from [CV-GATE.md](CV-GATE.md) and [MIDI.md](MIDI.md).

| Bus signal | ESP32-S3 | ESP32-P4 | J_P4 (= P4 header) | Module connector |
|---|---|---|---|---|
| SDA | GPIO1 | GPIO7 | pin 4 | J_CVG-5, J_ENC-3, J_I2C-3 |
| SCL | GPIO2 | GPIO8 | pin 6 | J_CVG-6, J_ENC-4, J_I2C-4 |
| GATE_OUT1 | GPIO4 | GPIO21 | pin 15 | J_CVG-7 |
| GATE_OUT2 | GPIO5 | GPIO22 | pin 17 | J_CVG-8 |
| GATE_OUT3 | GPIO6 | GPIO28 | pin 16 | J_CVG-9 |
| GATE_OUT4 | GPIO7 | GPIO29 | pin 20 | J_CVG-10 |
| GATE_IN1 | GPIO15 | GPIO30 | pin 22 | J_CVG-11 |
| GATE_IN2 | GPIO16 | GPIO31 | pin 24 | J_CVG-12 |
| MIDI_TX | GPIO17 | GPIO49 | pin 32 | J_MIDI-1 |
| MIDI_RX | GPIO18 | GPIO50 | pin 34 | J_MIDI-4 |
| I2S_MCLK | GPIO21 | GPIO46 | pin 35 | J_AUD-5 |
| I2S_BCLK | GPIO40 | GPIO47 | pin 37 | J_AUD-6 |
| I2S_WS | GPIO41 | GPIO48 | pin 39 | J_AUD-7 |
| I2S_DOUT (to DAC) | GPIO42 | GPIO51 | pin 36 | J_AUD-9 |
| I2S_DIN (from ADC) | GPIO39 | GPIO52 | pin 38 | J_AUD-10 |
| RSV1 | GPIO8 | GPIO32 | pin 31 | J_EXT-2 |
| RSV2 | GPIO47 | GPIO5 | pin 11 | J_EXT-3 |
| DISP_DC | GPIO9 | – | – | J_DISP-6 |
| DISP_CS | GPIO10 | – | – | J_DISP-5 |
| DISP_DIN | GPIO11 | – | – | J_DISP-3 |
| DISP_CLK | GPIO12 | – | – | J_DISP-4 |
| DISP_BL | GPIO13 | – | – | J_DISP-8 |
| DISP_RST | GPIO14 | – | – | J_DISP-7 |
| 5V | 5V pin via JP1 | pins 1 + 3 via JP2 | – | 5V rail |
| 3V3 | 3V3 pin via JP4 | pins 2 + 18 via JP5 | – | 3V3 rail |
| GND | all GND pins | pins 5, 10, 13, 19, 26, 29, 33, 40 | – | GND rail |

**Why these pins**

- **ESP32-S3:** all pins avoid flash/PSRAM (GPIO26–37), USB (19/20), console (43/44), strapping (0, 3, 45, 46) and the RGB LED (38/48). GPIO39–42 are the JTAG pins; MES uses the built-in USB-JTAG, so they are free.
- **ESP32-P4:** avoids I²C/touch (7/8 only as the bus), USB (24/25, USBD) and the strapping pins GPIO34–38 (GPIO35 = BOOT, GPIO37/38 = console). The onboard audio (ES8311) uses GPIO9–13, which are not on the header, so the external I²S bus does not interfere.
- On the P4, **I²S** sits on pins 35–39 next to GND on pins 33 and 40, which keeps the clocks clean in the ribbon cable.

---

## 2. Connectors

All connectors are on the right edge. Pin 1 is marked with a dot on the board.

### J_CVG – CV/gate module (box header 2×6)

1:1 like J2 on the [CV/gate module](CV-GATE.md): a straight 12-way ribbon cable.

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | 3V3 | 2 | GND |
| 3 | 5V | 4 | GND |
| 5 | SDA | 6 | SCL |
| 7 | GATE_OUT1 | 8 | GATE_OUT2 |
| 9 | GATE_OUT3 | 10 | GATE_OUT4 |
| 11 | GATE_IN1 | 12 | GATE_IN2 |

### J_AUD – audio in/out (box header 2×5)

For a small audio add-on board with PCM5102A (line out) and PCM1808 (line in); module settings in [AUDIO-EXTENSION.md](AUDIO-EXTENSION.md). This now works on both platforms, so the S3 gets line out and line in too.

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | 5V | 2 | 3V3 |
| 3 | GND | 4 | GND |
| 5 | I2S_MCLK | 6 | I2S_BCLK |
| 7 | I2S_WS | 8 | GND |
| 9 | I2S_DOUT | 10 | I2S_DIN |

- 33 Ω series resistors in MCLK, BCLK and WS right at the MCU side (damps ringing on the cable). DOUT needs none.
- Cable to the audio board 15 cm max.

### J_MIDI – MIDI module (pin header 1×4)

1:1 like J1 on the [MIDI module](MIDI.md): **1 TX, 2 3V3, 3 GND, 4 RX**. Female–female Dupont wires.

### J_ENC – M5Stack 8Encoder (Grove HY2.0-4P)

**1 GND, 2 5V, 3 SDA, 4 SCL** (M5 colours black, red, yellow, white). A 1×4 pin header with the existing Grove2Dupont cable works too.

### J_I2C – second I²C port (Grove HY2.0-4P)

Same pinout as J_ENC, for more I²C devices (a second 8Encoder at another address, OLED, sensors).

### J_DISP – display, ESP32-S3 only (pin header 1×8)

Same order as the Waveshare 1.3" module cable: **1 VCC (3V3), 2 GND, 3 DIN, 4 CLK, 5 CS, 6 DC, 7 RST, 8 BL**. Dead with the P4 (the lines go to the S3 only).

### J_EXT – spare (pin header 1×4)

**1 3V3, 2 RSV1, 3 RSV2, 4 GND**. For buttons, a footswitch, a clock output or an external WS2812.

### J_P4 – ESP32-P4 (box header 2×20)

The pin numbers in the table above are those of the Waveshare board. **Careful: Waveshare counts the two rows the other way round than a ribbon connector (and the Raspberry Pi).** A straight cable therefore swaps every pair: ribbon wire 1 meets P4 pin 2 (3V3), wire 2 meets P4 pin 1 (5V), wire 3 pin 4 and so on. Wire J_P4 accordingly: contact 1 of the box header gets the signal of P4 pin 2, contact 2 that of pin 1, and so on. Wired 1:1 by number, 5 V and 3.3 V would be swapped. Connect with a Raspberry Pi GPIO ribbon cable (female–female). According to Waveshare the board has a female header; plug a 2×20 male–male pin header into it as an adapter. **Red wire = contact 1 = print 3V3 on the P4**; check at both ends.

### J_5V – external 5 V (USB-C breakout, optional)

Only if the modules need more current than the MCU board can supply. Feeds the modules' 5V rail only, never the MCU board.

---

## 3. Power and jumpers

| Jumper | Function | S3 | P4 |
|---|---|---|---|
| JP1 | 5V rail ← S3 5V pin | **fitted** | open |
| JP2 | 5V rail ← P4 pin 1/3 | open | **fitted** |
| JP3 | 5V rail ← J_5V external | instead of JP1/JP2 | instead of JP1/JP2 |
| JP4 | 3V3 rail ← S3 3V3 pin | **fitted** | open |
| JP5 | 3V3 rail ← P4 pin 2/18 | open | **fitted** |
| JP6 (2×2) | I²C pull-ups 4.7 kΩ to 3V3 | only if the scan finds nothing | open (P4 has its own) |

- Fit **exactly one** of JP1–JP3 and the matching one of JP4/JP5, so no 5V or 3V3 source can back-feed another.
- Decoupling: 220 µF + 100 nF on 5V, 47 µF + 100 nF on 3V3 at the feed point, plus 100 nF at every module connector.
- Two LEDs (1 kΩ each) show 5V and 3V3.
- **Current**, roughly: 8Encoder 30–60 mA, PCM5102 + PCM1808 about 40 mA, CV/gate module with DC/DC about 100–150 mA (all 5V); display, MIDI, ADC/DAC together under 60 mA on 3V3. That stays under 300 mA and fits the MCU board's USB port. With the CV/gate module on Eurorack power, its share drops out.
- Whether the DevKitC-1 5V pin is live depends on which USB port is used: measure first (as for the CV/gate module).
- One continuous GND rail along the bottom edge. Don't tie audio GND (J_AUD-3/4/8) to module GND a second time, or you get hum loops.

---

## 4. Perfboard layout

![Suggested layout](baseboard/perfboard.svg)

- S3 on the left on two 1×22 female headers, USB ports towards the top edge (cables come from above). Measure the row spacing on your board before soldering; the diymore clones partly differ from the original.
- J_P4 next to it. Bus lines run in wire-wrap or enamelled wire from the S3 header to J_P4 and on to the module connector.
- Module connectors on the right, power block at the bottom, silver-wire rails for 5V, 3V3 and GND.
- Four 3.2 mm holes for M3 standoffs; matches the threaded inserts in the case later.
- Tip: tick off every bus line with the continuity tester right after soldering (print the table in section 1).

---

## 5. Parts list

| Qty | Part | Purpose |
|---|---|---|
| 1 | Perfboard 160 × 100 mm, pads, 2.54 mm | base |
| 2 | Female header 1×22, 2.54 mm | ESP32-S3 socket |
| 1 | Box header 2×20, straight | J_P4 |
| 1 | 40-way ribbon cable female–female (Raspberry Pi GPIO cable), 10–15 cm | to the P4 |
| 1 | Pin header 2×20 male–male (long pins) | adapter on the P4 |
| 1 / 1 | Box header 2×6 / 2×5 | J_CVG / J_AUD |
| 1 / 1 | Ribbon cable 12-way / 10-way with IDC sockets | to CV/gate / audio |
| 2 | Grove socket HY2.0-4P vertical (or pin header 1×4) | J_ENC, J_I2C |
| 1 / 2 | Pin header 1×8 / 1×4 | J_DISP / J_MIDI, J_EXT |
| 1 | USB-C breakout (power only), optional | J_5V |
| 5 + 1 | Pin header 1×2 / 2×2, plus 7 jumpers | JP1–JP5 / JP6 |
| 1 / 1 | Electrolytic 220 µF/10 V / 47 µF/10 V | bulk 5V / 3V3 |
| 8 | Ceramic capacitor 100 nF | decoupling |
| 2 / 3 / 2 | Resistor 4.7 kΩ / 33 Ω / 1 kΩ | I²C pull-ups / I²S clocks / LEDs |
| 2 | LED 3 mm | 5V / 3V3 |
| 4 | M3 standoffs | mounting |
| – | Wire-wrap wire, silver wire | wiring, rails |

Material roughly €20–25 (estimate), all standard parts (Reichelt, BerryBase).

---

## 6. Bring-up

1. **Without MCU:** no continuity between 5V, 3V3 and GND. Beep out every bus line from S3 pin via J_P4 pin to the module connector.
2. **Plug in the S3**, JP1 + JP4: 5V rail 4.7–5.1 V, 3V3 rail 3.25–3.35 V, both LEDs on.
3. **Add modules one by one** and test:
   - I²C scan: 0x41 (8Encoder), 0x48 (ADS1115), 0x60 (MCP4728).
   - Display: splash screen.
   - MIDI: loop TRS out to TRS in, sent notes come back.
   - Gates: outputs switch, no flash at power-up.
   - Audio: line out to line in with a cable, test tone in the web UI level meter.
4. **Switch to the P4:** remove the S3, plug in the ribbon cable (check pin 1), JP2 + JP5 instead of JP1 + JP4. Same tests without the display. The I²C scan also shows touch (0x5D or 0x14), ES8311 (0x18) and possibly ES7210 (0x40–0x43). If the ES7210 sits at 0x41 it clashes with the 8Encoder; then change its address or put J_I2C on its own bus (see open items).

---

## 7. Firmware

The pins belong in one board table per platform instead of being scattered across drivers:

```c
/* main/board_pins.h – MES bus */
#if CONFIG_IDF_TARGET_ESP32S3
#define BUS_SDA 1
#define BUS_SCL 2
#define BUS_GATE_OUT {4, 5, 6, 7}
#define BUS_GATE_IN  {15, 16}
#define BUS_MIDI_TX 17
#define BUS_MIDI_RX 18
#define BUS_I2S_MCLK 21
#define BUS_I2S_BCLK 40
#define BUS_I2S_WS   41
#define BUS_I2S_DOUT 42
#define BUS_I2S_DIN  39
#define BUS_RSV {8, 47}
#define BUS_HAS_DISPLAY 1        /* DC 9, CS 10, DIN 11, CLK 12, BL 13, RST 14 */
#elif CONFIG_IDF_TARGET_ESP32P4
#define BUS_SDA 7
#define BUS_SCL 8
#define BUS_GATE_OUT {21, 22, 28, 29}
#define BUS_GATE_IN  {30, 31}
#define BUS_MIDI_TX 49
#define BUS_MIDI_RX 50
#define BUS_I2S_MCLK 46
#define BUS_I2S_BCLK 47
#define BUS_I2S_WS   48
#define BUS_I2S_DOUT 51
#define BUS_I2S_DIN  52
#define BUS_RSV {32, 5}
#define BUS_HAS_DISPLAY 0        /* own MIPI display */
#endif
```

- Full-duplex I²S on one controller, 48 kHz, MCLK = 256 × fs = 12.288 MHz (for the PCM1808).
- On the S3, I²S runs alongside USB audio; the web UI gets an audio output selector (USB, line, both).
- The existing `menuconfig` pins stay as defaults; for the S3 the base board changes nothing for display, 8Encoder, MIDI and CV/gate.

---

## 8. Open items

- [ ] Confirm in the Waveshare schematic that GPIO46–52, 5 and 32 on the header are really free
- [ ] Check I²S MCLK on an arbitrary GPIO on the P4 in the first build (S3: works)
- [ ] Measure the row spacing of the S3 headers on the diymore board
- [ ] Check whether the 8Encoder has its own pull-ups (then leave JP6 open on the S3)
- [ ] Optional: on the P4, put J_I2C on a second I²C controller (RSV1/RSV2) if the ES7210 sits at 0x41
- [ ] PCB version as a KiCad project once the prototype works
