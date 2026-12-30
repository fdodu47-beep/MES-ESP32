# MIDI-Modul für MES (DIN / TRS, 3,3 V)

Entwurf · [English](MIDI.md) · gilt für MES mini (ESP32-S3-DevKitC-1 N16R8) und MES pro (Waveshare ESP32-P4 4,3")

Dieses Modul ergänzt MES um klassisches MIDI: **MIDI IN** über einen Optokoppler und **MIDI OUT** über eine Transistorstufe. Es ist für 3,3-V-Logik nach der aktuellen MIDI-Spezifikation ausgelegt. Aufgebaut wird es auf Streifenraster (18 × 11 Löcher, ca. 46 × 28 mm), an die Buchsen kommen wahlweise DIN-5 oder 3,5-mm-TRS (Typ A). USB-MIDI über den nativen USB-Anschluss bleibt davon unberührt.

Die Schaltung ist berechnet und das Layout per Skript gegen die Netzliste geprüft, aber noch nicht aufgebaut.

![Streifenraster, Bestückungsseite](midi/stripboard-top.svg)

---

## Inhalt

1. [Überblick](#1-überblick)
2. [Fertige Alternativen](#2-fertige-alternativen)
3. [Schaltplan](#3-schaltplan)
4. [Netzliste](#4-netzliste)
5. [Streifenraster-Layout](#5-streifenraster-layout)
6. [Teileliste](#6-teileliste)
7. [Buchsenbelegung DIN / TRS](#7-buchsenbelegung-din--trs)
8. [Anschluss am ESP32-S3](#8-anschluss-am-esp32-s3)
9. [Firmware (ESP-IDF)](#9-firmware-esp-idf)
10. [Nutzung mit dem ESP32-P4](#10-nutzung-mit-dem-esp32-p4)
11. [Aufbau und Inbetriebnahme](#11-aufbau-und-inbetriebnahme)

---

## 1. Überblick

| Eigenschaft | Wert |
|---|---|
| Logikpegel | 3,3 V |
| Versorgung | 3V3 vom ESP32-Board, wenige mA |
| Schnittstelle zum ESP32 | UART, 31 250 Baud, 8N1 |
| Pins | TX = GPIO17, RX = GPIO18 (ESP32-S3, anpassbar) |
| MIDI IN | Optokoppler H11L1, galvanisch getrennt |
| MIDI OUT | NPN-Transistor BC547B, kurzschlussfest, TX invertiert |
| Platine | Streifenraster 18 × 11 Löcher, 3 Trennstellen, 2 Drahtbrücken |
| Buchsen | DIN-5 (180°) oder 3,5-mm-Stereoklinke TRS Typ A |

**Wichtig:** Billige „Arduino-MIDI-Shields“ sind meist für 5 V ausgelegt und passen nicht direkt an den ESP32. Die klassischen 220-Ω-Widerstände am MIDI OUT gelten nur für 5 V; bei 3,3 V gehören 33 Ω und 10 Ω hinein.

---

## 2. Fertige Alternativen

Wer nicht selbst bauen möchte, kann auch eines dieser 3,3-V-tauglichen Boards per UART anschließen (3V3, GND, TX, RX):

| Board | Merkmale | Hinweis |
|---|---|---|
| **Adafruit MIDI FeatherWing Kit** (Produkt 4740) | DIN In + Out, 3-V-Optokoppler, LEDs für TX/RX, Lötpunkte für 3,5-mm-TRS-Buchsen | ca. 7 $, Lötarbeit nötig, zeitweise ausverkauft |
| **Data Point „MIDI Serial Interface (3.3v)“** (Tindie/Lectronz) | fertig aufgebaut, H11L1, DIN In + Out | aus Großbritannien |
| **Elektor MIDI I/O Breakout (190070)** | eine Platine je Port (In, Out oder Thru), 3,3 V/5 V einstellbar, DIN, 3,5- oder 2,5-mm-TRS | Leerplatine, Selbstbestückung |

Quellen:
- https://www.adafruit.com/product/4740 und https://learn.adafruit.com/adafruit-midi-featherwing
- https://www.tindie.com/products/data_point_ltd/midi-serial-interface-33v
- https://www.elektormagazine.com/articles/midi-i-o-breakout-board-supports-din-and-trs-connectors

Das eigene Modul unten ist günstiger, kleiner und genau auf MES zugeschnitten (TRS, flaches Gehäuse, Boot-Schutz am Ausgang).

---

## 3. Schaltplan

### 3.1 MIDI IN

![MIDI IN](midi/midi-in.svg)

- **R1 220 Ω** begrenzt den Strom durch die LED im Optokoppler.
- **D1** liegt antiparallel zur LED (Kathode an Pin 1, Anode an Pin 2) und schützt sie bei falsch belegtem Kabel (z. B. TRS Typ B).
- **Pin 2 der IN-Buchse bleibt offen**, sonst wäre die galvanische Trennung aufgehoben (Brummschleifen).
- **R2 1 kΩ** ist der Pull-up für den Open-Collector-Ausgang des H11L1. Ruhezustand: RX = high, wie es der UART erwartet. Fließt MIDI-Strom (logisch 0), zieht der H11L1 RX auf low.

### 3.2 MIDI OUT

![MIDI OUT](midi/midi-out.svg)

- **R4 33 Ω (½ W) und R5 10 Ω** sind die Werte der MIDI-Spezifikation für 3,3-V-Sender. R4 ist ½ W, weil bei einem Kurzschluss von Pin 4 nach GND ca. 100 mA fließen.
- **Q1** schaltet die Stromschleife. Der GPIO liefert nur den Basisstrom (ca. 2,6 mA über R6) und ist vor Kurzschlüssen an der Buchse geschützt.
- **R7 10 kΩ** hält Q1 sicher aus, solange der ESP32 bootet und der Pin noch hochohmig ist. Dadurch sendet das Modul beim Einschalten keinen Datenmüll.
- Weil Q1 das Signal invertiert, wird **TX in der Firmware invertiert** (siehe Abschnitt 9). Ruhezustand: TX-Pin low → Q1 aus → kein Strom = MIDI „1“ (Idle).

### 3.3 Versorgung und Anschluss J1

![Versorgung und J1](midi/power.svg)

C1 sitzt auf der Platine direkt am Optokoppler, C2 puffert die 3V3-Leitung.

---

## 4. Netzliste

Bauteil-Pins: Widerstände/Kondensatoren 1 = oben, 2 = unten (in Layout-Lage); Q1: 1 = E, 2 = B, 3 = C; D1: 1 = Kathode, 2 = Anode; C2: 1 = Plus.

| Netz | Verbindungen |
|---|---|
| 3V3 | J1.2, R4.1, U1.6, R2.1, C1.1, C2.+ |
| GND | J1.4, J3.Pin2, Q1.E, R7.1, U1.4, C1.2, C2.− |
| OUT4 | J3.Pin4, R4.2 |
| OUT5 | J3.Pin5, R5.1 |
| COLL | R5.2, Q1.C |
| BASE | Q1.B, R7.2, R6.1 |
| TX | R6.2, J1.1 |
| OPTO_A | R1.1, D1.K, U1.1 |
| IN5 | J2.Pin5, D1.A, U1.2 |
| NC | J2.Pin2, U1.3 (beide unbeschaltet) |
| IN4 | J2.Pin4, R1.2 |
| RX | U1.5, R2.2, J1.3 |

Das Streifenraster-Layout wurde per Skript gegen diese Netzliste geprüft: alle 12 Netze stimmen, keine Fremdverbindungen.

---

## 5. Streifenraster-Layout

Streifen laufen **waagerecht** (Reihen A–K), Spalten 1–18. Rastermaß 2,54 mm. Positionen werden als Reihe/Spalte angegeben, z. B. H/7. Die Bestückungsseite zeigt das Bild oben.

![Lötseite, gespiegelt, mit Trennstellen](midi/stripboard-bottom.svg)

Textfassung (Bestückungsseite):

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

`XX` = Trennstelle (Kupferstreifen unterbrechen). In den Reihen H, I, J ist links von der Trennstelle das Eingangsnetz, rechts das Ausgangsnetz des Optokopplers.

### 5.1 Trennstellen (Lötseite)

| Reihe | Spalte | Zweck |
|---|---|---|
| H | 7 | trennt U1 Pin 1 (A) von Pin 6 (VCC) |
| I | 7 | trennt U1 Pin 2 (K) von Pin 5 (VO) |
| J | 7 | trennt U1 Pin 3 (n.c.) von Pin 4 (GND) |

Von der Lötseite gesehen liegt Spalte 7 spiegelbildlich (12. Loch von links bei 18 Spalten). Loch mit einem 3–4-mm-Bohrer von Hand aufdrehen und mit Lupe oder Durchgangsprüfer kontrollieren.

### 5.2 Bestückung

| Teil | Wert | Position | Hinweis |
|---|---|---|---|
| J3 | Stiftleiste 1×3, MIDI OUT | B/1 – D/1 | Pin 4 oben (B), 5 (C), 2 unten (D) |
| R4 | 33 Ω ½ W | A/4 – B/4 | stehend |
| R5 | 10 Ω | C/6 – F/6 | stehend |
| Q1 | BC547B | D/8, E/8, F/8 | E oben (D), B Mitte (E), C unten (F) |
| R7 | 10 kΩ | D/10 – E/10 | stehend |
| R6 | 1 kΩ | E/12 – G/12 | stehend |
| U1 | H11L1 in Fassung | H/6 – J/9 | Pin 1 oben links (H/6), Kerbe nach oben |
| J2 | Stiftleiste 1×3, MIDI IN | I/1 – K/1 | Pin 5 oben (I), 2 (J), 4 unten (K) |
| R1 | 220 Ω | H/3 – K/3 | stehend |
| D1 | 1N4148 | H/4 – I/4 | Ring (Kathode) oben in H |
| R2 | 1 kΩ | H/10 – I/10 | stehend |
| C1 | 100 nF | H/12 – J/12 | |
| C2 | 10 µF / 16 V | H/14 – J/14 | Plus oben in H |
| J1 | Stiftleiste 1×4, ESP32 | G/18 – J/18 | von oben: TX, 3V3, RX, GND |
| W1 | Drahtbrücke 3V3 | A/16 – H/16 | isolierter Draht |
| W2 | Drahtbrücke GND | D/17 – J/17 | isolierter Draht |

---

## 6. Teileliste

Auch als [midi/bom.csv](midi/bom.csv).

| Ref. | Menge | Bauteil | Bauform | Hinweis |
|---|---|---|---|---|
| U1 | 1 | Optokoppler H11L1 (H11L1M) | DIP-6 | Schmitt-Trigger-Ausgang, läuft ab 3 V |
| – | 1 | IC-Fassung 6-polig | DIP-6 | optional, empfohlen |
| Q1 | 1 | NPN-Transistor BC547B | TO-92 | BC548/BC550 gehen auch; 2N3904 hat E-B-C → um 180° gedreht einsetzen |
| D1 | 1 | Diode 1N4148 | DO-35 | Verpolschutz der Opto-LED |
| R1 | 1 | Widerstand 220 Ω | ¼ W, Metallschicht | |
| R2, R6 | 2 | Widerstand 1 kΩ | ¼ W | Pull-up RX / Basiswiderstand |
| R4 | 1 | Widerstand 33 Ω | ½ W | kurzschlussfest |
| R5 | 1 | Widerstand 10 Ω | ¼ W | |
| R7 | 1 | Widerstand 10 kΩ | ¼ W | Boot-Schutz |
| C1 | 1 | Keramikkondensator 100 nF | RM 5,08 | |
| C2 | 1 | Elko 10 µF / 16 V | radial | |
| J1 | 1 | Stiftleiste 1×4 | RM 2,54 | oder JST-XH 4-polig |
| J2, J3 | 2 | Stiftleiste 1×3 | RM 2,54 | Kabel zu den Gehäusebuchsen |
| – | 2 | 3,5-mm-Stereoklinkenbuchse **oder** DIN-Buchse 5-pol. 180° | Einbau | TRS ist flacher, passt besser ins MES-Gehäuse |
| – | 1 | Streifenrasterplatine | 2,54 mm | auf 18 × 11 Löcher zuschneiden |
| W1, W2 | – | Schaltdraht, isoliert | 0,5 mm | Drahtbrücken |
| – | optional | Adapterkabel TRS Typ A ↔ DIN | | für DIN-Geräte |

Alles bedrahtete Standardteile (z. B. Reichelt, Conrad, BerryBase).

**Ersatz für den H11L1:** Ein 6N138 funktioniert auch an 3,3 V, braucht aber eine andere Beschaltung – kein 1:1-Tausch.

---

## 7. Buchsenbelegung DIN / TRS

| Signal | DIN 5-pol. | TRS Typ A (MIDI-Standard) | Am Modul (J2/J3) |
|---|---|---|---|
| Strom-Quelle | Pin 4 | Tip (Spitze) | „4“ |
| Strom-Senke | Pin 5 | Ring | „5“ |
| Schirm / GND | Pin 2 | Sleeve (Schaft) | „2“ |

- Am **MIDI IN** bleibt Pin 2 / Sleeve unbeschaltet.
- Am **MIDI OUT** liegt Pin 2 / Sleeve an GND.
- Einige ältere Geräte nutzen **TRS Typ B** (Tip und Ring vertauscht). Dafür gibt es Adapter; D1 schützt den Eingang bei Verwechslung.
- Empfehlung für das flache MES-Gehäuse: zwei 3,5-mm-Buchsen (TRS Typ A), DIN-Geräte über Adapterkabel.

---

## 8. Anschluss am ESP32-S3

| J1 | Signal | ESP32-S3-DevKitC-1 |
|---|---|---|
| 1 | TX | GPIO17 |
| 2 | 3V3 | 3V3 |
| 3 | RX | GPIO18 |
| 4 | GND | GND |

GPIO17/18 sind die üblichen UART1-Pins und kollidieren nicht mit 8Encoder (GPIO1/2), Display (GPIO9–14), LEDs (GPIO38/48) und dem [CV/Gate-Modul](CV-GATE.de.md) (GPIO4–7, 15/16).

Am N16R8 nicht verwenden:

| GPIO | Belegt durch |
|---|---|
| 19, 20 | USB (USB-Audio/USB-MIDI) |
| 26–32 | Flash |
| 33–37 | Octal-PSRAM |
| 43, 44 | UART0 / Konsole |
| 0, 3, 45, 46 | Strapping-Pins (besser meiden) |

---

## 9. Firmware (ESP-IDF)

Die Firmware unterstützt das Modul in `main/midi_din.c` (UART1, 31 250 Baud, 8N1). Am PC getestet, noch nicht mit aufgebauter Hardware.

| | MES mini (ESP32-S3) | MES pro (ESP32-P4) | menuconfig |
|---|---|---|---|
| TX (MIDI OUT) | GPIO17 | GPIO49 | `SYNTH_MIDI_DIN_TX` |
| RX (MIDI IN) | GPIO18 | GPIO50 | `SYNTH_MIDI_DIN_RX` |

Beide Pins auf -1 schaltet die MIDI-Buchsen ab. Ohne angeschlossenes Modul stören die Voreinstellungen nicht.

- **MIDI IN** ist immer aktiv und wirkt wie USB-MIDI: Noten, Regler, Bank Select, Program Change, Pitchbend, Clock/Start/Stop, auf allen Kanälen. SysEx wird überlesen.
- **MIDI OUT** sendet auf Wunsch die Noten von Sequencer und Arpeggiator (Kanal 1) und reicht den Eingang durch (Thru, ohne SysEx). Beides steht in der Weboberfläche unter „Arpeggiator & Spielhilfen“ und ist standardmäßig aus. Einen eigenen Takt sendet der MES noch nicht.
- **Takt:** Kommt MIDI-Clock über USB und Buchse zugleich, gilt die erste Quelle, bis sie 0,5 s schweigt.
- **TX ist invertiert** (Transistorstufe), RX nicht (der H11L1 liefert bereits den richtigen Pegel). `uart_set_line_inverse` muss vor `uart_set_pin` stehen, sonst sendet der Pin kurz ein Störbyte.
- Das Protokoll an der UART-Buchse nennt beim Start die benutzten Pins. Laufen Daten, zeigt es alle 2 s, wie viele Nachrichten empfangen und gesendet wurden.

---

## 10. Nutzung mit dem ESP32-P4

Das Modul funktioniert am ESP32-P4 **ohne Änderung an der Platine**:

- Der P4 arbeitet ebenfalls mit 3,3-V-Logik und kann jeden UART per GPIO-Matrix auf freie Pins legen.
- Das Modul braucht nur 3V3, GND und zwei GPIOs.
- Der Code ist derselbe ESP-IDF-UART-Treiber, nur mit anderen Pins (TX GPIO49, RX GPIO50, voreingestellt).
- Beim **Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3** sind viele GPIOs durch Display, Touch, Audio und Kamera belegt. Laut [CV-GATE.de.md](CV-GATE.de.md) bleiben GPIO2–5, 32 und 46–52 für I²S ([Audio-Erweiterung](AUDIO-EXTENSION.de.md)) und MIDI frei. MIDI nutzt davon GPIO49 (Pin 32) und GPIO50 (Pin 34) der 40-poligen Stiftleiste, siehe [BASEBOARD.de.md](BASEBOARD.de.md).
- Nicht verwenden: GPIO7/8 (I²C), GPIO21/22/28–31 (CV/Gate), GPIO24/25 (USB), GPIO34–38 (Strapping, GPIO35 = BOOT).
- Die 3V3-Versorgung des Boards reicht, das Modul zieht nur wenige mA.

---

## 11. Aufbau und Inbetriebnahme

### 11.1 Reihenfolge beim Löten

1. Platine auf 18 × 11 Löcher zuschneiden, Trennstellen H/7, I/7, J/7 bohren und prüfen.
2. Drahtbrücken W1 (A/16 → H/16) und W2 (D/17 → J/17).
3. Widerstände stehend, dann D1 (Ring nach oben), dann IC-Fassung.
4. C1, C2 (Plus nach oben), Q1 (Basis in der Mitte, Reihe E).
5. Stiftleisten J1–J3, dann H11L1 in die Fassung (Pin 1 oben links).
6. Vor dem ersten Anschließen: zwischen 3V3 und GND darf **kein** Kurzschluss sein.

### 11.2 Test

1. **Ohne IC messen:** 3,3 V zwischen Fassung Pin 6 und Pin 4; J3 Pin 4 liegt über 33 Ω an 3,3 V.
2. **Ruhepegel:** mit IC und ohne MIDI-Kabel liegt RX bei ca. 3,3 V. Q1 ist aus, J3 Pin 5 hat keine Verbindung zu GND.
3. **Loopback:** MIDI OUT per Kabel mit MIDI IN verbinden, in der Weboberfläche „Noten an die MIDI-Buchse“ einschalten (Thru aus lassen, sonst kreisen die Noten endlos) und den Sequencer starten. Im Protokoll an der UART-Buchse müssen „empfangen“ und „gesendet“ gleich schnell steigen.
4. **Mit echtem Gerät:** Keyboard an IN, Synth an OUT. Kommt nichts an, zuerst TRS Typ A/B und die Einstellung für den Ausgang prüfen.

### 11.3 Fehlersuche

| Symptom | Ursache | Abhilfe |
|---|---|---|
| Nichts kommt an (IN) | TRS Typ B oder Kabel vertauscht | Adapter Typ A/B, Belegung prüfen |
| Datenmüll beim Einschalten (OUT) | TX vor Invertierung aktiv | R7 vorhanden? |
| Empfänger reagiert nicht (OUT) | Ausgang nicht eingeschaltet oder Q1 verdreht | „Noten an die MIDI-Buchse“ einschalten, E/B/C prüfen |
| Brummen im Audio | Pin 2 am IN mit GND verbunden | Pin 2 / Sleeve am IN offen lassen |
| RX dauerhaft low | Opto falsch herum / D1 verpolt | Kerbe und Diodenring prüfen |
