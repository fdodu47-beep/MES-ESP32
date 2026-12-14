# CV/Gate-Modul für MES

Entwurf · [English](CV-GATE.md)

Eine Zusatzplatine, die MES mini (ESP32-S3) oder MES pro (ESP32-P4) über den vorhandenen I²C-Bus und sechs freie GPIOs mit Modularsystemen verbindet. Sie läuft am USB-Netz des ESP32 oder am Eurorack-Bus und lässt sich komplett auf Lochraster aufbauen. Die Schaltung ist berechnet, aber noch nicht aufgebaut.

![Blockschaltbild](cv-gate/block.svg)

## Eckdaten

| Funktion | Anzahl | Bereich | Baustein |
| --- | --- | --- | --- |
| CV-Ausgang unipolar (Tonhöhe 1 V/Okt) | 2 (CV 1/2) | 0–10 V, 2,44 mV/Schritt ≈ 2,9 Cent | MCP4728 + TL074 |
| CV-Ausgang bipolar (Modulation) | 2 (CV 3/4) | −5…+5 V | MCP4728 + TL074 + LM4040 |
| Gate-Ausgang | 4 | 0 / ≈ 8,2 V | TL074, Verstärkung 2,5 |
| CV-Eingang | 2 | ±10 V | Teiler + TL072 + ADS1115 |
| Gate-Eingang | 2 | Schwelle ≈ 1,4 V, verträgt ±12 V | 2N3904 |
| Versorgung | – | USB 5 V → DC/DC ±12 V oder Eurorack ±12 V | A0512S-2WR3, Schottky-Dioden |

Material: grob 40–55 € (geschätzt).

## Schaltplan

Gleiche Netznamen sind verbunden. Alle Op-Amps hängen an ±12 V (TL074: Pin 4 +, Pin 11 −; TL072: Pin 8 +, Pin 4 −), jeweils mit 100 nF direkt am Pin nach GND.

### Versorgung

![Versorgung](cv-gate/power.svg)

Beide Quellen speisen über Schottky-Dioden dieselben Schienen. JP1 schaltet den DC/DC-Wandler zu, im Case kann er offen bleiben. U2 liefert 5,000 V für die Offsets.

### Digitalteil und Stecker J2

![Digitalteil](cv-gate/digital.svg)

| J2 | Signal | ESP32-S3 |
| --- | --- | --- |
| 1 / 2 | 3V3 / GND | 3V3 / GND |
| 3 / 4 | 5V / GND | 5V-Pin (nur für USB-Betrieb) |
| 5 / 6 | SDA / SCL | GPIO1 / GPIO2 (Bus mit 8Encoder 0x41) |
| 7–10 | Gate Out 1–4 | GPIO4–7 |
| 11 / 12 | Gate In 1 / 2 | GPIO15 / GPIO16 |

I²C-Adressen: MCP4728 0x60, ADS1115 0x48. Die Pins kollidieren nicht mit Display (GPIO9–14), LEDs (GPIO38/48) und dem geplanten MIDI-UART (GPIO17/18).

#### Belegung für MES pro (ESP32-P4)

Die Platine funktioniert unverändert auch mit dem Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3. Nur das Kabel und die Pins in der Firmware ändern sich. Die Belegung der 40-poligen Stiftleiste ist anders als beim S3, daher braucht es ein Dupont-Kabel oder ein kleines Adapterplättchen (2×20-Buchse auf 2×6-Stecker).

| J2 | Signal | P4-Stiftleiste |
| --- | --- | --- |
| 1 | 3V3 | Pin 2 |
| 2 / 4 | GND | Pin 5 / Pin 10 |
| 3 | 5V | Pin 1 |
| 5 / 6 | SDA / SCL | Pin 4 (GPIO7) / Pin 6 (GPIO8) |
| 7 / 8 | Gate Out 1 / 2 | Pin 15 (GPIO21) / Pin 17 (GPIO22) |
| 9 / 10 | Gate Out 3 / 4 | Pin 16 (GPIO28) / Pin 20 (GPIO29) |
| 11 / 12 | Gate In 1 / 2 | Pin 22 (GPIO30) / Pin 24 (GPIO31) |

- GPIO34–38 sind Strapping-Pins des P4 (GPIO35 = BOOT-Taste) und bleiben frei, damit Gates den Start nicht stören.
- Frei bleiben GPIO2–5, 32 und 46–52 für die I²S-Leitungen der [Audio-Erweiterung](AUDIO-EXTENSION.de.md) und MIDI über UART. Pin 21/23 (GPIO24/25) und 25/27 sind USB.
- Der I²C-Bus auf GPIO7/8 ist mit Touch-Controller GT911 (0x5D oder 0x14), Codec ES8311 (0x18) und ggf. Kamera (0x36) geteilt; DAC und ADC kollidieren damit nicht. Den Bus per I²C-Scan prüfen: Der ES7210 kann je nach Bestückung auf 0x40–0x43 liegen, also auch auf 0x41 wie der 8Encoder.

### CV-Ausgang unipolar 0–10 V

![CV-Ausgang unipolar](cv-gate/cv-out-unipolar.svg)

`V = V_DAC × (1 + (R12 + RV1) / R11)`, Sollverstärkung 4,883.

### CV-Ausgang bipolar ±5 V

![CV-Ausgang bipolar](cv-gate/cv-out-bipolar.svg)

`V = V_DAC × (2 + R32 / (R31 + RV3)) − 5 V` mit R32 = R34. Code 0 ergibt −5 V, Code 4095 +5 V.

### Gate-Ausgang

![Gate-Ausgang](cv-gate/gate-out.svg)

Nicht invertierend; R51 hält den Ausgang beim Booten auf 0 V.

### CV-Eingang ±10 V

![CV-Eingang](cv-gate/cv-in.svg)

`V_ADC = 1,647 V + 0,1548 × V_in` → ±10 V ergeben 0,10…3,19 V. Eingangswiderstand ≈ 118 kΩ.

### Gate-Eingang

![Gate-Eingang](cv-gate/gate-in.svg)

Logik invertiert: Gate an → GPIO LOW.

## Prototyp auf Lochraster

![Bestückungsvorschlag](cv-gate/perfboard.svg)

- Lochraster 100 × 80 mm. Oben Analogteil, unten Versorgung und Digitalteil, dazwischen Schienen aus Silberdraht.
- Buchsen sitzen in der Frontplatte und gehen mit Litze an die Lötpunkte oben; alle Hülsen an GND.
- 100 nF direkt an die Versorgungspins von U3, U4, U5.
- M1/M2 auf Buchsenleisten. Die Pinfolge der Breakouts unterscheidet sich je nach Hersteller.
- GND aus J1 und J2 nur an einem Punkt zusammenführen.

## Netzliste

| Netz | Verbindungen |
| --- | --- |
| +12V | D1 K, D3 K, C2 +, R1, U3-4, U4-4, U5-8, je 100 nF nach GND (C14, C56, C95) |
| −12V | D2 A, D4 A, C3 −, U3-11, U4-11, U5-4, je 100 nF nach GND (C15, C57, C96) |
| GND | J1-3…8, J2-2/4, U1 −Vin/0V, C1 −, C2 −, C3 +, C4, C5 −, C6, C7, C8, U2 A, R11, R21, RV3/RV4 Ende, R51/61/71/81, R52/62/72/82, R93, R103, D92/D102 A, C91, C101, D111/D121 A, R112, R122, Q1/Q2 E, LED-Kathoden, M1 GND + LDAC, M2 GND + ADDR, alle Buchsen-Hülsen |
| VREF +5V | R1, U2 K, C4, R34, R44, R92, R102 |
| 3V3 | J2-1, M1 VCC, M2 VDD, C5 +, C6, D91 K, D101 K, R113, R123 |
| 5V_USB | J2-3 → JP1-1; JP1-2 → U1 +Vin, C1 + |
| EUR ±12 | J1-9/10 → D1 A; J1-1/2 → D2 K |
| DCDC ±12 | U1 +Vo → C7, D3 A; U1 −Vo → C8, D4 K |
| SDA / SCL | J2-5 / J2-6 → M1, M2 |
| DAC A…D | M1 VA → U3-3, VB → U3-5, VC → U3-10, VD → U3-12 |
| CV1 | U3-2: R11, R12, C11 · U3-1: RV1, C11, R13 · R12–RV1 in Reihe · R13 → Buchse CV1 |
| CV2 | U3-6: R21, R22, C21 · U3-7: RV2, C21, R23 · R23 → CV2 |
| CV3 | U3-9: R31, R32, R34, C31 · U3-8: R32, C31, R33 · R31–RV3–GND · R33 → CV3 |
| CV4 | U3-13: R41, R42, R44, C41 · U3-14: R42, C41, R43 · R41–RV4–GND · R43 → CV4 |
| Gate Out 1 | J2-7 → U4-3, R51 · U4-2: R52, R53 · U4-1: R53, R54, R55 · R54 → GO1 · R55 → D55 A |
| Gate Out 2 | J2-8 → U4-5, R61 · U4-6: R62, R63 · U4-7: R63, R64, R65 · R64 → GO2 |
| Gate Out 3 | J2-9 → U4-10, R71 · U4-9: R72, R73 · U4-8: R73, R74, R75 · R74 → GO3 |
| Gate Out 4 | J2-10 → U4-12, R81 · U4-13: R82, R83 · U4-14: R83, R84, R85 · R84 → GO4 |
| CV In 1 | Buchse → R91 · Knoten R91, R92, R93, U5-3 · U5-2 = U5-1 · U5-1 → R94 → M2 A0, D91 A, D92 K, C91 |
| CV In 2 | Buchse → R101 · Knoten R101, R102, R103, U5-5 · U5-6 = U5-7 · U5-7 → R104 → M2 A1, D101 A, D102 K, C101 |
| Gate In 1 | Buchse → R111 · Basis: R111, R112, D111 K, Q1 B · Q1 C: R113, J2-11 |
| Gate In 2 | Buchse → R121 · Basis: R121, R122, D121 K, Q2 B · Q2 C: R123, J2-12 |

## Teileliste

Vollständig als [bom.csv](cv-gate/bom.csv) (Semikolon-getrennt).

| Anz. | Referenz | Bauteil |
| --- | --- | --- |
| 1 | U1 | DC/DC 5 V → ±12 V, 2 W, Mornsun A0512S-2WR3 |
| 1 | U2 | LM4040AIZ-5.0 |
| 2 | U3, U4 | TL074CN |
| 1 | U5 | TL072CP |
| 1 | M1 | MCP4728-Breakout |
| 1 | M2 | ADS1115-Modul |
| 2 | Q1, Q2 | 2N3904 |
| 4 / 4 / 2 | D1–D4 / D91, D92, D101, D102 / D111, D121 | 1N5817 / BAT85 / 1N4148 |
| 4 | D55–D85 | LED 3 mm (optional) |
| 10 | R51, R61, R71, R81, R91, R101, R111, R112, R121, R122 | 100 kΩ |
| 2 / 2 / 2 | R92, R102 / R12, R22 / R93, R103 | 47 kΩ / 36 kΩ / 30 kΩ |
| 4 | R32, R34, R42, R44 | 20 kΩ, 1 % |
| 4 | R53, R63, R73, R83 | 15 kΩ |
| 8 | R11, R21, R52, R62, R72, R82, R113, R123 | 10 kΩ |
| 2 | R31, R41 | 6,8 kΩ |
| 5 | R1, R55, R65, R75, R85 | 2,2 kΩ |
| 6 | R54, R64, R74, R84, R94, R104 | 1 kΩ |
| 4 | R13, R23, R33, R43 | 470 Ω |
| 2 / 2 | RV1, RV2 / RV3, RV4 | Spindeltrimmer 5 kΩ / 1 kΩ (Bourns 3296W) |
| 2 | C2, C3 | 47 µF / 25 V |
| 4 | C1, C5, C7, C8 | 10 µF / 25 V |
| 1 | C4 | 1 µF |
| 7 | C6, C14, C15, C56, C57, C95, C96 | 100 nF |
| 2 | C91, C101 | 10 nF |
| 4 | C11, C21, C31, C41 | 100 pF C0G |
| 12 | J10–J41 | Thonkiconn PJ398SM |
| 1 / 1 / 1 | J1 / J2 / JP1 | Wannenstecker 2×5 (Eurorack) / Wannenstecker 2×6 / Stiftleiste 1×2 + Jumper |

Für reinen Eurorack-Betrieb entfallen U1, D3, D4, JP1, C1, C7, C8.

## Inbetriebnahme und Kalibrierung

1. Ohne ICs und Breakouts Versorgung anlegen: Schienen ≈ ±11,7 V, VREF 5,00 V, 3V3 an J2-1.
2. ICs und Breakouts einsetzen, I²C-Scan: 0x41, 0x48, 0x60.
3. CV 1/2: Code 2048 → RV1/RV2 auf 5,000 V. Danach Zwei-Punkt-Kalibrierung bei 1 V und 9 V in MES speichern.
4. CV 3/4: Code 4095 → RV3/RV4 auf +5,00 V; Code 0 nachmessen (≈ −5 V), Rest per Software.
5. CV-Eingänge per Schleife: CV OUT 1 → CV IN 1, 0 V und 8 V ausgeben, MES rechnet Steigung und Offset.
6. Gates: High ≈ 8,2 V, Low 0 V, beim Einschalten kein Aufblitzen.

**Hinweise**

- Der TL074 schafft bei ±11,7 V typisch etwa +10,2 V. Clippt der oberste Wert, auf 9,9 V begrenzen oder einen Rail-to-Rail-Typ (z. B. OPA4197 auf SO-14-Adapter) einsetzen.
- Ob der 5V-Pin des DevKitC-1 Spannung führt, hängt von der genutzten USB-Buchse ab: vorher messen.
- Brummen im Eurorack-Betrieb: Masseschleife über J2; Netzteile an dieselbe Leiste oder USB-Isolator.

## Firmware

| Größe | Formel (Nennwerte, im NVS durch Kalibrierwerte ersetzt) |
| --- | --- |
| CV 1/2 | `V = code × 2,048 / 4096 × 4,883` |
| CV 3/4 | `V = code × 2,048 / 4096 × 4,883 − 5` |
| CV In | `V_in = (raw × 4,096 / 32768 − 1,647) / 0,1548` |
| Gate In | `gate = !gpio_get_level(15)` |

- MCP4728: interne Referenz 2,048 V (VREF = 1), Gain ×1, LDAC fest auf GND.
- ADS1115: PGA ±4,096 V, Single-ended A0/A1, 860 SPS → je Kanal ≈ 430 Messungen/s (Modulation, kein Audio).
- GPIO4–7 als Ausgang, nach Reset LOW. GPIO15/16 als Eingang (externer Pull-up R113/R123).
