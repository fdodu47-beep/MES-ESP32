# Prototyp-Platine MIDI + Audio (Lochraster 4 × 6 cm)

Entwurf · [English](PROTOBOARD.md) · **Deutsch**

Eine kleine Platine für das Pult des MES pro. Sie trägt die MIDI-Schaltung (IN mit Optokoppler, OUT mit Transistor) und verteilt Strom und I²S an die beiden Audiomodule. Ein 10-poliges Flachbandkabel bringt alle Signale vom P4, drei einzelne Drähte bringen 5 V, 3,3 V und Masse. Schaltung: [MIDI.de.md](MIDI.de.md) und [AUDIO-EXTENSION.de.md](AUDIO-EXTENSION.de.md), Pins: [BASEBOARD.de.md](BASEBOARD.de.md).

**Stand:** Das Layout ist per Skript gegen die Schaltung geprüft (`tools/gen_protoboard.py`), aber noch nicht aufgebaut. Die Firmware unterstützt MIDI über UART und die externen I²S-Module noch nicht; bis dahin lassen sich nur die Spannungen und die Verdrahtung testen.

![Bestückungsseite](protoboard/top.de.svg)

## 1. Platine und Befestigung

- Lochraster 4 × 6 cm mit einzelnen Lötpunkten, 14 × 20 Löcher im Raster 2,54 mm. Die Buchstaben A–T laufen über die lange Seite, die Zahlen 1–14 über die kurze. Quer hinlegen, A links, Reihe 1 zu den Buchsen.
- Die Buchstaben sind auf der Platine aufgedruckt. Weichen die Zahlen bei dir ab, gilt die Zeichnung.
- **Befestigung:** 4 × M2×6 durch die Ecklöcher in die Pfosten (Ø 5 mm, Kernloch 1,6 mm) auf der Ablage der Anschlussplatte. Die Löcher einer baugleich wirkenden Platine haben 2,0 mm Durchmesser und 55,2 × 35,2 mm Mittenabstand; am eigenen Exemplar nachmessen. Klemmt die Schraube, auf 2,2 mm aufbohren.
- Die vier Eckpunkte des Rasters (A1, T1, A14, T14) bleiben frei. Unter der Platine sind 3 mm Platz: Drahtenden kurz abschneiden. Bauteile höchstens 12 mm hoch. Im Pult liegt das Display-Board etwa 17 mm (Reihe 14) bis 25 mm (Reihe 1) darüber, unter dem Display-Steg (Spalten G–L) sind nur etwa 9 bis 17 mm frei. Senkrechte Stecker passen dort nicht, deshalb sind J1 und J5 gewinkelt.

## 2. Bestückung

| Teil | Wert | Löcher | Hinweis |
| --- | --- | --- | --- |
| J1 | Wannenstecker 2×5, gewinkelt (IDC, 2,54 mm) | S7 – S11, T7 – T11 | Flachband vom P4; Öffnung nach rechts, Kerbe oben, Pin 1 auf S7 |
| J2 | 4 Drähte, direkt eingelötet | B1 – E1 | MIDI IN |
| J3 | 4 Drähte, direkt eingelötet | I1 – L1 | MIDI OUT |
| J4 | 6 Drähte, direkt eingelötet | N1 – S1 | PCM5102 (AUDIO OUT) |
| J5 | gewinkelte Stiftleiste (90°) 1×7, Stifte nach außen | J14 – P14 | PCM1808 (AUDIO IN) |
| J6 | 3 Drähte, direkt eingelötet | H14, I14, L13 | 3,3 V, 5 V und GND vom P4 |
| U1 | Optokoppler H11L1 + Fassung DIP-6 | D7 – D9, G7 – G9 | Pin 1 auf D7, Kerbe zur Reihe 1 |
| Q1 | BC547B | L6, L7, L8 | C auf L6, B auf L7, E auf L8; flache Seite zu U1 |
| D1 | 1N4148 | C4 – C7 | Ring auf C7 |
| R1 | 220 Ω | D2 – D6 |  |
| R2 | 1 kΩ | H9 – H13 |  |
| R4 | 33 Ω, ½ W | J2 – J7 | kurzschlussfest |
| R5 | 10 Ω | M1 – M5 |  |
| R6 | 1 kΩ | N7 – R7 |  |
| R7 | 10 kΩ | N2 – N6 |  |
| R8 | 33 Ω | M13 – Q13 | MCLK |
| R9 | 33 Ω | O2 – O6 | BCLK |
| R10 | 33 Ω | N12 – R12 | WS |
| C1 | 100 nF | H6 – H8 |  |
| C4 | 100 nF | I11 – I13 |  |
| C2 | Elko 10 µF / 16 V | H3, H4 | Plus auf H4 |
| C3 | Elko 10 µF / 16 V | R3, S3 | Plus auf S3 |

Die Widerstände liegen flach, etwa 1 mm über der Platine, damit die Drähte keine fremden Lötpunkte auf der Oberseite berühren. Ein 2N3904 hat die umgekehrte Pinfolge und muss um 180° gedreht werden.

## 3. Verdrahtung auf der Lötseite

![Lötseite](protoboard/solder.de.svg)

**Blanker Draht** (z. B. Silberdraht 0,5 mm), an jedem überquerten Lötpunkt anlöten:

| Netz | Weg |
| --- | --- |
| MIDI IN, getrennt | D1 → D2<br>D6 → D7 → C7<br>E1 → E3 → C3 → C4 → B4 → B8 → D8 |
| RX | G9 → H9 |
| 3V3 | K14 → K13 → J13 → J12 → F12 → F7 → H7 → H4<br>H7 → J7<br>H12 → H14 |
| GND | R1 → R3 → K3 → K8 → L8 → L11 → S11<br>I1 → H1 → H3 → K3<br>N1 → N3<br>G8 → I8 → K8<br>I8 → I11<br>L11 → L14 |
| MIDI OUT | K1 → K2 → J2<br>L1 → M1<br>M5 → M6 → L6<br>L7 → N7 → N6<br>R7 → S7 |
| 5V | S1 → S3<br>I13 → I14 → J14 |
| I²S-Takte | M13 → M14<br>O1 → O2<br>N12 → N14<br>R12 → T12 → T11 |

**Isolierter Draht** (Fädel- oder Kupferlackdraht), Nummern wie im Bild:

| Nr. | Signal | von | nach |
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

Zwischen MIDI IN (violett) und allen anderen Leitungen bleiben zwei Rasterschritte frei. Dort nichts zusätzlich verlegen, sonst ist die galvanische Trennung weg.

## 4. Anschlüsse

Kabel: J5 wird seitlich mit Dupont-Buchsen gesteckt. Bei J2, J3, J4 und J6 sind die Drähte direkt eingelötet. An Modulen und Buchsenplatinen von oben anlöten. I²S-Kabel und Flachband höchstens 15 cm.

### J1 – Flachbandkabel zum P4

- **Kabel:** 10-poliges Flachband, Raster 1,27 mm, an beiden Enden eine Pfostenbuchse 2×5 (IDC, 2,54 mm), 10 bis 15 cm. Fertig konfektioniert als „IDC-Kabel 10-polig“ erhältlich.
- **Am P4:** Das Board hat eine Buchsenleiste. Eine Stiftleiste 2×5 mit den kurzen Stiften in die letzten fünf Reihen stecken, und zwar an dem Ende, an dem **48 und GND** aufgedruckt ist. Das andere Ende dieser fünf Reihen ist **32 und 49**. Auf die langen Stifte kommt die Kabelbuchse.
- **Richtung:** Die rote Ader (Ader 1) gehört zur Reihe **32 / 49**, nicht zum Ende 48 / GND. An dieser Platine sorgt die Kerbe im Wannenstecker dafür.
- **Ader-Nummer ist nicht gleich P4-Pinnummer:** Waveshare zählt die beiden Reihen andersherum als ein Flachbandstecker, jedes Paar ist also vertauscht. Die Tabelle berücksichtigt das schon.

| Ader | Loch | Signal | Aufdruck am P4 | P4-Pin |
| --- | --- | --- | --- | --- |
| 1 | S7 | MIDI_TX | 49 | 32 |
| 2 | T7 | frei | 32 | 31 |
| 3 | S8 | MIDI_RX | 50 | 34 |
| 4 | T8 | GND | GND | 33 |
| 5 | S9 | I2S_DOUT (zum DAC) | 51 | 36 |
| 6 | T9 | I2S_MCLK | 46 | 35 |
| 7 | S10 | I2S_DIN (vom ADC) | 52 | 38 |
| 8 | T10 | I2S_BCLK | 47 | 37 |
| 9 | S11 | GND | GND | 40 |
| 10 | T11 | I2S_WS | 48 | 39 |

An diesen fünf Reihen liegt keine Versorgungsspannung. **Nie am anderen Ende der Leiste einstecken:** Dort sind 5V und 3V3, das zerstört die Platine oder das P4. Kabel nur bei ausgeschaltetem Gerät stecken und vor dem Einschalten prüfen (Abschnitt 5).

Mit einem ESP32-S3 statt P4: TX GPIO17, RX GPIO18, DOUT GPIO42, MCLK GPIO21, DIN GPIO39, BCLK GPIO40, WS GPIO41, mit Einzeldrähten.

### J6 – Strom vom P4

| Loch | Signal | Aufdruck am P4 | P4-Pin |
| --- | --- | --- | --- |
| H14 | 3,3 V | 3V3 (letzte Reihe, innen) | 2 |
| I14 | 5 V | 5V (letzte Reihe, am Platinenrand) | 1 |
| L13 | GND | GND (dritte Reihe, am Platinenrand) | 5 |

Die drei Buchsen liegen am anderen Ende der Leiste, 5V und 3V3 direkt nebeneinander. Verschiedene Farben nehmen (Rot für 5 V, Orange für 3,3 V, Schwarz für GND) und messen, bevor die Module angeschlossen sind: Vertauscht zerstören sie die Module. Den GND-Draht nicht weglassen, auch wenn das Flachband ebenfalls Masse führt.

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
| J14 | +5V | 5 V, liegt auf der anderen Modulseite |
| K14 | 3.3V | 3,3 V |
| L14 | GND | GND |
| M14 | SCK | MCLK |
| N14 | LRC | WS |
| O14 | OUT | DIN |
| P14 | BCK | BCLK |

- Auf dem Produktbild ist der 5-V-Anschluss des Moduls verdeckt. Erst am Aufdruck prüfen, dann J14 anschließen: 5 V am 3,3-V-Pin zerstört den Wandler.
- FMY, MD0 und MD1 am Modul auf GND legen, falls es keine eigenen Pull-downs hat.
- Die Eingangsbuchse (TRRS-Platine) geht **direkt** ans PCM1808, nicht über diese Platine: TIP → LIN, RING1 → RIN, RING2 und SLEEVE → GND. Kurz halten und von MIDI und USB fernhalten.

## 5. Prüfen vor dem Einschalten

1. Ohne U1 und ohne Kabel: kein Durchgang zwischen 3V3 (H14), 5V (I14) und GND (L14). Elkos laden sich beim Messen kurz auf.
2. Kein Durchgang zwischen D1 oder E1 (MIDI IN) und GND.
3. Durchgang von U1-Fassung Pin 6 zu H14, Pin 5 zu L14, Pin 4 zu S8.
4. Flachband bei ausgeschaltetem P4 stecken, J6 am P4 noch offen lassen: Durchgang von L14 zum Metallgehäuse einer USB-Buchse am P4 und von S7 zum Aufdruck 49, kein Durchgang von L14 zu 5V oder 3V3.
5. Nur J1 und J6 anschließen und einschalten: 3,3 V zwischen Fassung Pin 6 und 5, 5 V an S1 und J14, 3,3 V an K14.
6. Ausschalten, U1 einsetzen, dann Module und Buchsen einzeln anschließen (die Drähte von J2 bis J4 erst jetzt einlöten). Ohne MIDI-Kabel liegt RX (S8) bei etwa 3,3 V.
