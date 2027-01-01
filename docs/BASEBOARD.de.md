# MES-Basisboard: Prototyp-Träger für ESP32-S3 und ESP32-P4

Entwurf · [English](BASEBOARD.md) · gilt für MES mini (ESP32-S3-DevKitC-1 N16R8) und MES pro (Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3)

Das Basisboard ist eine Lochrasterplatine im Europaformat (160 × 100 mm), auf der **wahlweise** der ESP32-S3 (gesteckt) oder der ESP32-P4 (über ein 40-poliges Flachkabel) sitzt. Beide hängen an denselben Leitungen, dem **MES-Bus**. Daran gehen alle Zusatzplatinen über feste Stecker: CV/Gate, Audio In/Out, MIDI In/Out, 8Encoder (8-fach-Regler) und – nur beim S3 – das Display. Wer die Plattform wechselt, steckt nur das MCU-Board um und setzt zwei Jumper; die Module und ihre Kabel bleiben, die Firmware wählt die Pins nach Plattform.

Die Schaltung ist berechnet, aber noch nicht aufgebaut.

![Blockschaltbild](baseboard/block.de.svg)

> **Immer nur ein MCU-Board anschließen.** Steckt der S3 und hängt gleichzeitig der P4 am Flachkabel, treiben zwei Chips dieselben Leitungen gegeneinander.

---

## 1. MES-Bus: Signale und Pinbelegung

Jedes Bus-Signal ist dreimal verbunden: S3-Buchsenleiste, P4-Wannenstecker J_P4 und der Modulstecker. Die Belegungen von CV/Gate und MIDI sind unverändert aus [CV-GATE.de.md](CV-GATE.de.md) und [MIDI.de.md](MIDI.de.md) übernommen.

| Bus-Signal | ESP32-S3 | ESP32-P4 | J_P4 (= P4-Stiftleiste) | Modulstecker |
|---|---|---|---|---|
| SDA | GPIO1 | GPIO7 | Pin 4 | J_CVG-5, J_ENC-3, J_I2C-3 |
| SCL | GPIO2 | GPIO8 | Pin 6 | J_CVG-6, J_ENC-4, J_I2C-4 |
| GATE_OUT1 | GPIO4 | GPIO21 | Pin 15 | J_CVG-7 |
| GATE_OUT2 | GPIO5 | GPIO22 | Pin 17 | J_CVG-8 |
| GATE_OUT3 | GPIO6 | GPIO28 | Pin 16 | J_CVG-9 |
| GATE_OUT4 | GPIO7 | GPIO29 | Pin 20 | J_CVG-10 |
| GATE_IN1 | GPIO15 | GPIO30 | Pin 22 | J_CVG-11 |
| GATE_IN2 | GPIO16 | GPIO31 | Pin 24 | J_CVG-12 |
| MIDI_TX | GPIO17 | GPIO49 | Pin 32 | J_MIDI-1 |
| MIDI_RX | GPIO18 | GPIO50 | Pin 34 | J_MIDI-4 |
| I2S_MCLK | GPIO21 | GPIO46 | Pin 35 | J_AUD-5 |
| I2S_BCLK | GPIO40 | GPIO47 | Pin 37 | J_AUD-6 |
| I2S_WS | GPIO41 | GPIO48 | Pin 39 | J_AUD-7 |
| I2S_DOUT (zum DAC) | GPIO42 | GPIO51 | Pin 36 | J_AUD-9 |
| I2S_DIN (vom ADC) | GPIO39 | GPIO52 | Pin 38 | J_AUD-10 |
| RSV1 | GPIO8 | GPIO32 | Pin 31 | J_EXT-2 |
| RSV2 | GPIO47 | GPIO5 | Pin 11 | J_EXT-3 |
| DISP_DC | GPIO9 | – | – | J_DISP-6 |
| DISP_CS | GPIO10 | – | – | J_DISP-5 |
| DISP_DIN | GPIO11 | – | – | J_DISP-3 |
| DISP_CLK | GPIO12 | – | – | J_DISP-4 |
| DISP_BL | GPIO13 | – | – | J_DISP-8 |
| DISP_RST | GPIO14 | – | – | J_DISP-7 |
| 5V | 5V-Pin über JP1 | Pin 1 + 3 über JP2 | – | Schiene 5V |
| 3V3 | 3V3-Pin über JP4 | Pin 2 + 18 über JP5 | – | Schiene 3V3 |
| GND | alle GND-Pins | Pin 5, 10, 13, 19, 26, 29, 33, 40 | – | Schiene GND |

**Warum diese Pins**

- **ESP32-S3:** Alle Pins sind frei von Flash/PSRAM (GPIO26–37), USB (19/20), Konsole (43/44), Strapping (0, 3, 45, 46) und RGB-LED (38/48). GPIO39–42 sind die JTAG-Pins; MES nutzt das eingebaute USB-JTAG, daher sind sie frei.
- **ESP32-P4:** Gemieden werden I²C/Touch (7/8 nur als Bus), USB (24/25, USBD), die Strapping-Pins GPIO34–38 (GPIO35 = BOOT, GPIO37/38 = Konsole). Das Onboard-Audio (ES8311) nutzt GPIO9–13 und liegt nicht an der Stiftleiste, der externe I²S-Bus kommt ihm also nicht in die Quere.
- **I²S** liegt beim P4 auf Pin 35–39, direkt neben GND an Pin 33 und 40. Das hält die Takte im Flachkabel sauber.

---

## 2. Stecker

Alle Stecker sitzen am rechten Rand. Pin 1 ist auf der Platine mit einem Punkt markiert.

### J_CVG – CV/Gate-Modul (Wannenstecker 2×6)

1:1 wie J2 auf dem [CV/Gate-Modul](CV-GATE.de.md), also 12-poliges Flachkabel ohne Umverdrahtung.

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | 3V3 | 2 | GND |
| 3 | 5V | 4 | GND |
| 5 | SDA | 6 | SCL |
| 7 | GATE_OUT1 | 8 | GATE_OUT2 |
| 9 | GATE_OUT3 | 10 | GATE_OUT4 |
| 11 | GATE_IN1 | 12 | GATE_IN2 |

### J_AUD – Audio In/Out (Wannenstecker 2×5)

Für eine kleine Audio-Zusatzplatine mit PCM5102A (Line-Out) und PCM1808 (Line-In), Einstellungen der Module siehe [AUDIO-EXTENSION.de.md](AUDIO-EXTENSION.de.md). Das gilt jetzt für beide Plattformen: Auch der S3 kann damit Line-Out und Line-In bekommen.

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | 5V | 2 | 3V3 |
| 3 | GND | 4 | GND |
| 5 | I2S_MCLK | 6 | I2S_BCLK |
| 7 | I2S_WS | 8 | GND |
| 9 | I2S_DOUT | 10 | I2S_DIN |

- 33 Ω in Reihe in MCLK, BCLK und WS, direkt am MCU-Anschluss (dämpft Überschwinger auf dem Kabel). DOUT braucht keinen.
- Kabel zur Audio-Platine höchstens 15 cm.

### J_MIDI – MIDI-Modul (Stiftleiste 1×4)

1:1 wie J1 auf dem [MIDI-Modul](MIDI.de.md): **1 TX, 2 3V3, 3 GND, 4 RX**. Dupont-Kabel Buchse–Buchse.

### J_ENC – M5Stack 8Encoder (Grove HY2.0-4P)

**1 GND, 2 5V, 3 SDA, 4 SCL** (M5-Farben schwarz, rot, gelb, weiß). Statt der Grove-Buchse geht auch eine Stiftleiste 1×4 mit dem vorhandenen Grove2Dupont-Kabel.

### J_I2C – zweiter I²C-Anschluss (Grove HY2.0-4P)

Gleiche Belegung wie J_ENC, für weitere I²C-Geräte (z. B. zweiter 8Encoder mit anderer Adresse, OLED, Sensoren).

### J_DISP – Display, nur ESP32-S3 (Stiftleiste 1×8)

Reihenfolge wie am Kabel des Waveshare-1,3"-Moduls: **1 VCC (3V3), 2 GND, 3 DIN, 4 CLK, 5 CS, 6 DC, 7 RST, 8 BL**. Beim P4 bleibt der Stecker tot (die Leitungen hängen nur am S3).

### J_EXT – Reserve (Stiftleiste 1×4)

**1 3V3, 2 RSV1, 3 RSV2, 4 GND**. Für Taster, Fußschalter, Clock-Ausgang oder eine externe WS2812.

### J_P4 – ESP32-P4 (Wannenstecker 2×20)

Die Pinnummern in der Tabelle oben sind die des Waveshare-Boards. **Achtung: Waveshare zählt die beiden Reihen andersherum als ein Flachbandstecker (und der Raspberry Pi).** Ein durchgehendes Kabel vertauscht deshalb jedes Paar: Ader 1 trifft auf P4-Pin 2 (3V3), Ader 2 auf P4-Pin 1 (5V), Ader 3 auf Pin 4 und so weiter. J_P4 entsprechend verdrahten: Kontakt 1 des Wannensteckers bekommt das Signal von P4-Pin 2, Kontakt 2 das von Pin 1 und so weiter. Nach Nummern 1:1 verdrahtet wären 5 V und 3,3 V vertauscht. Verbunden wird mit einem Raspberry-Pi-GPIO-Flachkabel (Buchse–Buchse). Das Waveshare-Board hat laut Hersteller eine Buchsenleiste; dort steckt eine Stiftleiste 2×20 Stecker–Stecker als Adapter. **Rote Ader = Kontakt 1 = Aufdruck 3V3 am P4**, an beiden Enden prüfen.

### J_5V – externe 5 V (USB-C-Breakout, optional)

Nur für den Fall, dass die Module mehr Strom brauchen als das MCU-Board liefert. Speist ausschließlich die 5V-Schiene der Module, nicht das MCU-Board.

---

## 3. Versorgung und Jumper

| Jumper | Funktion | S3-Betrieb | P4-Betrieb |
|---|---|---|---|
| JP1 | 5V-Schiene ← 5V-Pin des S3 | **gesteckt** | offen |
| JP2 | 5V-Schiene ← P4 Pin 1/3 | offen | **gesteckt** |
| JP3 | 5V-Schiene ← J_5V extern | statt JP1/JP2 | statt JP1/JP2 |
| JP4 | 3V3-Schiene ← 3V3-Pin des S3 | **gesteckt** | offen |
| JP5 | 3V3-Schiene ← P4 Pin 2/18 | offen | **gesteckt** |
| JP6 (2×2) | I²C-Pull-ups 4,7 kΩ nach 3V3 | nur wenn der Scan nichts findet | offen (P4 hat eigene) |

- Von JP1–JP3 steckt **genau einer**, von JP4/JP5 der zur Plattform passende. So kann keine 5V- oder 3V3-Quelle in eine andere zurückspeisen.
- Puffer: 220 µF + 100 nF auf 5V, 47 µF + 100 nF auf 3V3 am Einspeisepunkt, zusätzlich 100 nF an jedem Modulstecker.
- Zwei LEDs (je 1 kΩ) zeigen 5V und 3V3.
- **Strombedarf** grob: 8Encoder 30–60 mA, PCM5102 + PCM1808 ca. 40 mA, CV/Gate-Modul mit DC/DC ca. 100–150 mA (alles 5V); Display, MIDI, ADC/DAC zusammen unter 60 mA an 3V3. Zusammen bleibt das unter 300 mA und passt an den USB-Anschluss des MCU-Boards. Läuft das CV/Gate-Modul am Eurorack-Netz, entfällt sein Anteil.
- Ob der 5V-Pin des DevKitC-1 Spannung führt, hängt von der genutzten USB-Buchse ab: vorher messen (wie im CV/Gate-Modul).
- GND aller Stecker an einer durchgehenden Schiene an der Unterkante. Audio-GND (J_AUD-3/4/8) nicht noch einmal separat mit Modul-GND verbinden, sonst entstehen Brummschleifen.

---

## 4. Aufbau auf Lochraster

![Bestückungsvorschlag](baseboard/perfboard.de.svg)

- Links der S3 auf zwei Buchsenleisten 1×22, USB-Buchsen zur Oberkante (Kabel kommen von oben). Den Reihenabstand am eigenen Board messen, bevor die Leisten eingelötet werden; die diymore-Klone weichen teils vom Original ab.
- Daneben J_P4. Die Bus-Leitungen laufen mit Fädel- oder Kupferlackdraht von der S3-Leiste zu J_P4 und weiter zum Modulstecker.
- Rechts alle Modulstecker, unten Versorgungsblock, Schienen aus Silberdraht für 5V, 3V3 und GND.
- Vier Bohrungen 3,2 mm für M3-Abstandsbolzen; passt später zu den Gewindeeinsätzen im Gehäuse.
- Tipp: Jede Bus-Leitung nach dem Löten sofort mit dem Durchgangsprüfer abhaken (Tabelle in Abschnitt 1 ausdrucken).

---

## 5. Teileliste

| Anz. | Bauteil | Zweck |
|---|---|---|
| 1 | Lochrasterplatine 160 × 100 mm, Lötpunkte, 2,54 mm | Basis |
| 2 | Buchsenleiste 1×22, 2,54 mm | Sockel ESP32-S3 |
| 1 | Wannenstecker 2×20, gerade | J_P4 |
| 1 | Flachkabel 40-polig Buchse–Buchse (Raspberry-Pi-GPIO-Kabel), 10–15 cm | zum P4 |
| 1 | Stiftleiste 2×20 Stecker–Stecker (lange Stifte) | Adapter am P4 |
| 1 / 1 | Wannenstecker 2×6 / 2×5 | J_CVG / J_AUD |
| 1 / 1 | Flachkabel 12-pol. / 10-pol. mit Pfostenbuchsen | zu CV/Gate / Audio |
| 2 | Grove-Buchse HY2.0-4P stehend (oder Stiftleiste 1×4) | J_ENC, J_I2C |
| 1 / 2 | Stiftleiste 1×8 / 1×4 | J_DISP / J_MIDI, J_EXT |
| 1 | USB-C-Breakout (nur Versorgung), optional | J_5V |
| 5 + 1 | Stiftleiste 1×2 / 2×2, dazu 7 Jumper | JP1–JP5 / JP6 |
| 1 / 1 | Elko 220 µF/10 V / 47 µF/10 V | Puffer 5V / 3V3 |
| 8 | Keramikkondensator 100 nF | Abblockung |
| 2 / 3 / 2 | Widerstand 4,7 kΩ / 33 Ω / 1 kΩ | I²C-Pull-ups / I²S-Takte / LEDs |
| 2 | LED 3 mm | 5V / 3V3 |
| 4 | Abstandsbolzen M3 | Befestigung |
| – | Fädeldraht, Silberdraht | Verdrahtung, Schienen |

Material grob 20–25 € (geschätzt), alles Standardteile (Reichelt, BerryBase).

---

## 6. Inbetriebnahme

1. **Ohne MCU:** Durchgang zwischen 5V, 3V3 und GND darf es nicht geben. Jede Bus-Leitung von S3-Pin über J_P4-Pin zum Modulstecker durchpiepen.
2. **S3 einstecken**, JP1 + JP4: 5V-Schiene 4,7–5,1 V, 3V3-Schiene 3,25–3,35 V, beide LEDs an.
3. **Module nacheinander** anstecken und testen:
   - I²C-Scan: 0x41 (8Encoder), 0x48 (ADS1115), 0x60 (MCP4728).
   - Display: Startbild.
   - MIDI: TRS-Out mit TRS-In verbinden, gesendete Noten kommen zurück.
   - Gates: Ausgänge schalten, beim Einschalten kein Aufblitzen.
   - Audio: Line-Out per Kabel auf Line-In, Testton im Pegelmesser der Weboberfläche.
4. **Umstecken auf P4:** S3 ziehen, Flachkabel stecken (Pin 1 prüfen), JP2 + JP5 statt JP1 + JP4. Gleiche Tests ohne Display. Der I²C-Scan zeigt zusätzlich Touch (0x5D oder 0x14), ES8311 (0x18) und ggf. ES7210 (0x40–0x43). Liegt der ES7210 auf 0x41, kollidiert er mit dem 8Encoder; dann dessen Adresse ändern oder J_I2C mit eigenem Bus nutzen (siehe Offen).

---

## 7. Firmware

Die Pins gehören in eine Board-Tabelle je Plattform statt verstreut in den Treibern:

```c
/* main/board_pins.h – MES-Bus */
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
#define BUS_HAS_DISPLAY 0        /* eigenes MIPI-Display */
#endif
```

- I²S im Vollduplex auf einem Controller, 48 kHz, MCLK = 256 × fs = 12,288 MHz (für den PCM1808).
- Beim S3 läuft I²S zusätzlich zu USB-Audio; die Weboberfläche bekommt eine Auswahl für den Audio-Ausgang (USB, Line, beide).
- Die bisherigen Pins in `menuconfig` bleiben als Standardwerte erhalten; das Basisboard ändert für den S3 nichts an Display, 8Encoder, MIDI und CV/Gate.

---

## 8. Offen

- [ ] Im Schaltplan des Waveshare-Boards bestätigen, dass GPIO46–52, 5 und 32 an der Stiftleiste wirklich frei sind
- [ ] I²S-MCLK auf beliebigem GPIO beim P4 im ersten Build prüfen (S3: geht)
- [ ] Reihenabstand der S3-Buchsenleisten am diymore-Board messen
- [ ] Prüfen, ob der 8Encoder eigene Pull-ups hat (dann JP6 beim S3 offen lassen)
- [ ] Optional: J_I2C beim P4 auf einen zweiten I²C-Controller (RSV1/RSV2) legen, falls der ES7210 auf 0x41 sitzt
- [ ] Platinen-Variante als KiCad-Projekt, wenn der Prototyp läuft
