# Prototyp-Platine MIDI + Audio (Lochraster 4 × 6 cm)

Entwurf · [English](PROTOBOARD.md) · **Deutsch**

Eine kleine Platine für das Pult des MES pro. Sie trägt die MIDI-Schaltung (IN mit Optokoppler, OUT mit Transistor) und verteilt Strom und I²S an die beiden Audiomodule. Vom P4 kommt nur ein Bündel mit 11 Drähten. Schaltung: [MIDI.de.md](MIDI.de.md) und [AUDIO-EXTENSION.de.md](AUDIO-EXTENSION.de.md), Pins: [BASEBOARD.de.md](BASEBOARD.de.md).

**Stand:** Das Layout ist per Skript gegen die Schaltung geprüft (`tools/gen_protoboard.py`), aber noch nicht aufgebaut. Die Firmware unterstützt MIDI über UART und die externen I²S-Module noch nicht; bis dahin lassen sich nur die Spannungen und die Verdrahtung testen.

![Bestückungsseite](protoboard/top.de.svg)

## 1. Platine und Befestigung

- Lochraster 4 × 6 cm mit einzelnen Lötpunkten, 14 × 20 Löcher im Raster 2,54 mm. Die Buchstaben A–T laufen über die lange Seite, die Zahlen 1–14 über die kurze. Quer hinlegen, A links, Reihe 1 zu den Buchsen.
- Die Buchstaben sind auf der Platine aufgedruckt. Weichen die Zahlen bei dir ab, gilt die Zeichnung.
- **Befestigung:** 4 × M2×6 durch die Ecklöcher in die Pfosten (Ø 5 mm, Kernloch 1,6 mm) auf der Ablage der Anschlussplatte. Die Löcher einer baugleich wirkenden Platine haben 2,0 mm Durchmesser und 55,2 × 35,2 mm Mittenabstand; am eigenen Exemplar nachmessen. Klemmt die Schraube, auf 2,2 mm aufbohren.
- Die vier Eckpunkte des Rasters (A1, T1, A14, T14) bleiben frei. Unter der Platine sind 3 mm Platz: Drahtenden kurz abschneiden. Bauteile höchstens 12 mm hoch: Das Display-Board darüber lässt nur etwa 18 mm (vorne) bis 21 mm (hinten) frei, senkrechte Stiftleisten mit Dupont-Buchsen passen deshalb nicht.

## 2. Bestückung

| Teil | Wert | Löcher | Hinweis |
| --- | --- | --- | --- |
| J1 | gewinkelte Stiftleiste (90°) 1×11, Stifte nach außen | C14 – M14 | zum P4 |
| J2 | 4 Drähte, direkt eingelötet | B1 – E1 | MIDI IN |
| J3 | 4 Drähte, direkt eingelötet | I1 – L1 | MIDI OUT |
| J4 | 6 Drähte, direkt eingelötet | N1 – S1 | PCM5102 (AUDIO OUT) |
| J5 | gewinkelte Stiftleiste (90°) 1×7, Stifte nach außen | T5 – T11 | PCM1808 (AUDIO IN) |
| U1 | Optokoppler H11L1 + Fassung DIP-6 | C8 – C10, F8 – F10 | Pin 1 auf C8, Kerbe zur Reihe 1 |
| Q1 | BC547B | M5, M6, M7 | E auf M5, B auf M6, C auf M7; flache Seite zu J5 |
| D1 | 1N4148 | B7 – B10 | Ring auf B7 |
| R1 | 220 Ω | C3 – C7 |  |
| R2 | 1 kΩ | A13 – E13 |  |
| R4 | 33 Ω, ½ W | G4 – L4 | kurzschlussfest |
| R5 | 10 Ω | L3 – P3 |  |
| R6 | 1 kΩ | K6 – K10 |  |
| R7 | 10 kΩ | O6 – O10 |  |
| R8 | 33 Ω | R8 – R12 | MCLK |
| R9 | 33 Ω | O5 – S5 | BCLK |
| R10 | 33 Ω | L8 – L12 | WS |
| C1 | 100 nF | G8 – G10 |  |
| C4 | 100 nF | M10 – M12 |  |
| C2 | Elko 10 µF / 16 V | H6, H7 | Plus auf H6 |
| C3 | Elko 10 µF / 16 V | Q11, P11 | Plus auf Q11 |

Die Widerstände liegen flach, etwa 1 mm über der Platine, damit die Drähte keine fremden Lötpunkte auf der Oberseite berühren. Ein 2N3904 hat die umgekehrte Pinfolge und muss um 180° gedreht werden.

## 3. Verdrahtung auf der Lötseite

![Lötseite](protoboard/solder.de.svg)

**Blanker Draht** (z. B. Silberdraht 0,5 mm), an jedem überquerten Lötpunkt anlöten:

| Netz | Weg |
| --- | --- |
| MIDI IN, getrennt | B7 → C7 → C8<br>C3 → C2 → D2 → D1<br>B10 → B9 → D9 → D3 → E3 → E1 |
| RX | A13 → D13 → D14<br>D13 → D12 → F12 → F10 |
| 3V3 | E13 → E14<br>F8 → G8 → G4<br>G6 → H6 |
| GND | F9 → M9 → M10 → S10 → S9 → T9<br>F14 → F13 → H13 → H7 → I7 → I1<br>G9 → G10<br>H13 → H14<br>I5 → N5 → N1<br>N2 → R2 → R1<br>P10 → P11 |
| MIDI OUT | K1 → K4 → L4<br>L1 → L3<br>K6 → O6<br>M7 → P7 → P3 |
| 5V | M12 → Q12 → Q11 → T11 |
| I²S-Takte | S5 → T5<br>R8 → T8<br>M14 → R14 → R12<br>L8 → Q8 → Q7 → T7<br>K14 → K13 → L13 → L12 |

**Isolierter Draht** (Fädel- oder Kupferlackdraht), Nummern wie im Bild:

| Nr. | Signal | von | nach |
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

Zwischen MIDI IN (violett) und allen anderen Leitungen bleiben zwei Rasterschritte frei. Dort nichts zusätzlich verlegen, sonst ist die galvanische Trennung weg.

## 4. Anschlüsse

Kabel: J1 und J5 werden seitlich mit Dupont-Buchsen gesteckt. Bei J2, J3 und J4 sind die Drähte direkt eingelötet, weil die Buchsenplatinen unmittelbar vor dieser Kante sitzen. An Modulen und Buchsenplatinen von oben anlöten. I²S-Kabel höchstens 15 cm.

### J1 – zum P4 (oder ESP32-S3)

| Loch | Signal | P4-Stiftleiste, Pin | ESP32-S3 |
| --- | --- | --- | --- |
| C14 | MIDI_TX | 32 (GPIO49) | GPIO17 |
| D14 | MIDI_RX | 34 (GPIO50) | GPIO18 |
| E14 | 3,3 V | 2 | 3V3 |
| F14 | GND | 33 | GND |
| G14 | 5 V | 1 | 5V |
| H14 | GND | 40 | GND |
| I14 | I2S_DIN (vom ADC) | 38 (GPIO52) | GPIO39 |
| J14 | I2S_DOUT (zum DAC) | 36 (GPIO51) | GPIO42 |
| K14 | I2S_WS | 39 (GPIO48) | GPIO41 |
| L14 | I2S_BCLK | 37 (GPIO47) | GPIO40 |
| M14 | I2S_MCLK | 35 (GPIO46) | GPIO21 |

### J2 / J3 – DIN-5-Buchsenplatinen

| Pin | J2 MIDI IN | J3 MIDI OUT |
| --- | --- | --- |
| 2 | B1, **nicht anschließen** | I1, GND (Schirm) |
| 3 | C1, frei | J1, frei |
| 4 | D1 | K1 |
| 5 | E1 | L1 |

Die Reihenfolge entspricht den Aufdrucken 2–5 der Buchsenplatine; 1 und S bleiben frei. Vor dem ersten Anschluss durchpiepen: Auf die Buchse gesehen liegen Pin 4 und 5 direkt links und rechts neben dem mittleren Pin 2.

### J4 – PCM5102 (AUDIO OUT)

| Loch | Modul | Signal |
| --- | --- | --- |
| N1 | SCK | GND |
| O1 | BCK | BCLK |
| P1 | DIN | DOUT |
| Q1 | LCK | WS |
| R1 | GND | GND |
| S1 | VIN | 5 V |

### J5 – PCM1808 (AUDIO IN)

| Loch | Modul | Signal |
| --- | --- | --- |
| T5 | BCK | BCLK |
| T6 | OUT | DIN |
| T7 | LRC | WS |
| T8 | SCK | MCLK |
| T9 | GND | GND |
| T10 | 3.3V | 3,3 V |
| T11 | +5V | 5 V, liegt auf der anderen Modulseite |

- Auf dem Produktbild ist der 5-V-Anschluss des Moduls verdeckt. Erst am Aufdruck prüfen, dann T11 anschließen: 5 V am 3,3-V-Pin zerstört den Wandler.
- FMY, MD0 und MD1 am Modul auf GND legen, falls es keine eigenen Pull-downs hat.
- Die Eingangsbuchse (TRRS-Platine) geht **direkt** ans PCM1808, nicht über diese Platine: TIP → LIN, RING1 → RIN, RING2 und SLEEVE → GND. Kurz halten und von MIDI und USB fernhalten.

## 5. Prüfen vor dem Einschalten

1. Ohne U1 und ohne Kabel: kein Durchgang zwischen 3V3 (E14), 5V (G14) und GND (F14). Elkos laden sich beim Messen kurz auf.
2. Kein Durchgang zwischen D1 oder E1 (MIDI IN) und GND.
3. Durchgang von U1-Fassung Pin 6 zu E14, Pin 5 zu F14, Pin 4 zu D14.
4. Nur J1 anschließen und einschalten: 3,3 V zwischen Fassung Pin 6 und 5, 5 V an S1 und T11, 3,3 V an T10.
5. Ausschalten, U1 einsetzen, dann Module und Buchsen einzeln anschließen (die Drähte von J2 bis J4 erst jetzt einlöten). Ohne MIDI-Kabel liegt RX (D14) bei etwa 3,3 V.
