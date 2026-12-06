# MES – Einkaufsliste

[English](SHOPPING.md) | **Deutsch**

Stand: 5. Dezember 2026. Preise inkl. MwSt., ohne Versand. Preise und Verfügbarkeit ändern sich laufend; die Links
sind Beispiele, gleiche Teile gibt es oft auch bei anderen Händlern. „ca.“ = Richtwert ohne geprüftes Angebot.

## 1. Synth (Pflicht)

| Teil | Wofür | Bezugsquelle | Preis |
|---|---|---|---|
| ESP32-S3-DevKitC-1 N16R8 | Herz des Synths | bereits vorhanden (diymore, 3 Stück) | – |
| USB-C-Datenkabel | Audio und MIDI zum Rechner | bereits vorhanden | – |

## 2. Bedienpanel (von der Firmware unterstützt)

| Teil | Wofür | Bezugsquelle | Preis |
|---|---|---|---|
| M5Stack 8Encoder Unit (U153) | 8 Drehgeber mit Druckfunktion, RGB-LEDs, Kippschalter (I²C an GPIO 1/2) | [Berrybase](https://www.berrybase.de/en/m5stack-8-encoder-unit-stm32f030) | 18,70 € |
| Waveshare 1,54" LCD (18079), ST7789, 240×240, SPI | Display (GPIO 9–14), mit 8-poligem Kabel | [welectron](https://welectron.com/Waveshare-18079-154inch-LCD-Module) | 9,90 € |
| M5Stack Grove2Dupont (A096), 5 + 5 Kabel | 8Encoder an die Stiftleisten des Boards | [openelab](https://openelab.io/de/products/m5stack-grove2dupont) | 5,45 € |
| **Summe** | | | **ca. 34 €** |

Das Waveshare-Display misst 50 × 35 mm, die Bildfläche 27,72 × 27,72 mm – wichtig für das Gehäuse.

## 3. Taster (optional, Firmware-Unterstützung folgt)

| Teil | Wofür | Bezugsquelle | Preis |
|---|---|---|---|
| Frontplatten-Taster Ø 12 mm, tastend, mit Mutter (z. B. APEM 1212A2) | Start/Stop, Seite ±, Preset ± (5 Stück) | [RS Components](https://de.rs-online.com/web/p/drucktaster-schalter/2675090) | 7,53 € je Stück |
| Alternative: einfache 12×12-mm-Kurzhubtaster mit Kappen | günstige Variante auf Lochraster | Berrybase, Reichelt | ca. 0,20–0,50 € je Stück |

## 4. Gehäuse und Aufbau

| Teil | Wofür | Bezugsquelle | Preis |
|---|---|---|---|
| Lochrasterplatine ca. 100 × 70 mm | Träger für das Board und die Kabelverteilung | Berrybase, Reichelt | ca. 2–4 € |
| Buchsenleisten 2,54 mm (2 × 22-polig oder Meterware) | Board steckbar machen | Berrybase, Reichelt | ca. 2 € |
| Gewindeeinsätze M3 (100 Stück) | Schraubgewinde im 3D-Druck | [RS Components (RS PRO)](https://de.rs-online.com/web/p/gewindeeinsatze/2065491) | 9,38 € |
| Schraubensortiment M2/M2,5/M3 mit Abstandsbolzen | Display, Lochraster, Deckel | Baumarkt, Amazon | ca. 10–15 € |
| Gummifüße selbstklebend | rutschfest | Baumarkt, Amazon | ca. 3–5 € |

Wer nicht selbst druckt: Gehäuse über [Craftcloud](https://craftcloud3d.com/de/p/3d-printing-services) drucken
lassen, ca. 30–80 € (FDM), siehe Abschnitt 6.

## 5. 3D-Drucker und Zubehör (optional)

| Teil | Wofür | Bezugsquelle | Preis |
|---|---|---|---|
| Bambu Lab A1 (256 × 256 × 256 mm) | Gehäuse selbst drucken | [Preisvergleich billiger.de](https://www.billiger.de/baseproducts/116934-bambu-lab-a1) | ab 265,00 € |
| … oder Bambu Lab A1 Combo (mit AMS lite, 4 Farben) | mehrfarbige Beschriftung | [Preisvergleich billiger.de](https://www.billiger.de/baseproducts/116934-bambu-lab-a1) | ab 369,00 € |
| **gewählt:** Bambu Lab P1S Combo (geschlossen, mit AMS, 4 Farben) | ASA/ABS für hitzefeste Gehäuse, schneller | [Preisvergleich heise](https://preisvergleich.heise.de/bambu-lab-p1s-combo-a3013788.html) | ca. 470–530 € |
| … oder Bambu Lab P2S Combo (Nachfolger des P1S, mit AMS 2 Pro) | wie P1S, neuere Technik | [Preisvergleich billiger.de](https://www.billiger.de/baseproducts/116935-bambu-lab-p2s) | ab 699,00 € |
| Bambu PETG HF, 1 kg | Gehäusematerial | [Bambu Lab EU-Store](https://eu.store.bambulab.com/de/products/petg-hf) | 22,99 € (ab 4 Rollen 16,99–19,99 €) |
| zweite Rolle in Kontrastfarbe (z. B. weiß) | Beschriftung per Farbwechsel | wie oben | 22,99 € |
| Digitaler Messschieber 0–150 mm (z. B. KS Tools 300.0532) | Module ausmessen | [Preisvergleich check24](https://preisvergleich.check24.de/ul/messschieber/FA5Q11W18WA17-ks-tools-3000532-digital-messschieber-0-150-mm.html) | ca. 21–25 € |
| Isopropanol 99 % | Druckplatte entfetten | Drogerie, Apotheke | ca. 5–10 € |
| Seitenschneider, Entgrater | Nacharbeit | Baumarkt | ca. 10 € |
| Lötkolben (falls nicht vorhanden) | Gewindeeinsätze einschmelzen, Kabel | Baumarkt, Reichelt | ca. 20–40 € |

Hinweis: Der A1 ist ein offener Drucker – ideal für PLA und PETG. Im Black-Friday-Sale bis 1.12.2026 kostete er
239 €; solche Aktionen kommen bei Bambu Lab regelmäßig.

P1S/P2S lohnen sich, wenn das Gehäuse aus ASA sein soll (hitze- und UV-fest, z. B. für Bühne oder Auto) – dafür
braucht es einen geschlossenen Drucker. Bei PLA und PETG ist die Druckqualität praktisch gleich wie beim A1.

## 6. Druck als Dienstleistung (statt eigenem Drucker)

| Anbieter | Besonderheit | Link |
|---|---|---|
| Craftcloud | Preisvergleich über viele Druckdienste, Sitz in Deutschland | [craftcloud3d.com](https://craftcloud3d.com/de/p/3d-printing-services) |
| JLC3DP | meist am günstigsten, Versand aus China | [jlc3dp.com](https://jlc3dp.com/de) |
| Hubs (Protolabs) | schnell, 2 Tage in Deutschland | [hubs.com](https://www.hubs.com/de/3d-druck/deutschland/) |

Richtwert für das Pultgehäuse: FDM ca. 30–80 €, MJF (Nylon, sehr saubere Oberfläche) ca. 80–200 €.

## 7. Neue Plattform (geplant)

| Teil | Wofür | Bezugsquelle | Preis |
|---|---|---|---|
| Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 (Standardversion, ohne Kamera) | schnellere CPU, 4,3"-Touchdisplay 480 × 800, Audio-Codec, WLAN über ESP32-C6 | [Waveshare](https://www.waveshare.com/esp32-p4-wifi6-touch-lcd-4.3.htm?sku=33874) | 33,99 $ (zzgl. Versand/Zoll) |
| Stiftleiste 2 × 20, 2,54 mm (Stecker) | Zugang zur 40-poligen Stiftleiste (8Encoder, MIDI usw.) | Berrybase, Reichelt | ca. 1 € |

Mit diesem Board entfallen voraussichtlich das 1,54"-Display aus Abschnitt 2 und das Codec-Board aus Abschnitt 8.
Der 8Encoder bleibt sinnvoll (I²C an GPIO 7/8). Vor dem Kauf: bestätigen lassen bzw. prüfen, dass der USB-C-Anschluss
„USB OTG“ im Device-Modus läuft (USB-Audio zum Rechner).

## 8. Erweiterungen (später)

| Teil | Wofür | Bezugsquelle | Preis |
|---|---|---|---|
| PCM5102A-I2S-DAC-Modul mit 3,5-mm-Buchse | analoger Line-/Kopfhörerausgang (GPIO 4/5/6) | z. B. eBay | ca. 5–10 € |
| **MIDI, Variante A: DIN (klassisch)** | | | |
| 2 × DIN-Einbaubuchse 5-polig (180°) | MIDI-In und MIDI-Out an der Rückwand | Reichelt, Berrybase | ca. 1–2 € je Stück |
| **MIDI, Variante B: 3,5-mm-Klinke (TRS Typ A)** | | | |
| 2 × Klinkenbuchse 3,5 mm stereo, Einbau mit Mutter | MIDI-In und MIDI-Out, platzsparend | Reichelt, Berrybase | ca. 0,50–1 € je Stück |
| 2 × Adapterkabel TRS Typ A auf DIN (auf „Typ A“ achten) | Anschluss klassischer DIN-Geräte | Musikhandel, Amazon | ca. 5–10 € je Stück |
| **MIDI, für beide Varianten** | | | |
| Widerstände 10 Ω und 33 Ω | MIDI-Out (UART1-TX, GPIO 17) | Reichelt, Berrybase | ca. 0,20 € |
| Optokoppler H11L1 oder PC900V (3,3-V-tauglich), 220 Ω, Diode 1N4148, Pull-up 1–4,7 kΩ | MIDI-In (UART1-RX, GPIO 18) | Reichelt, Berrybase | ca. 2–3 € |
| Codec-Board WM8960 oder ES8388 (statt PCM5102A) | analoger Ein- **und** Ausgang mit Kopfhörerverstärker (geplant) | z. B. eBay, AliExpress | ca. 6–10 € |
| Waveshare ESP32-P4-WIFI6-DEV-KIT | leistungsstärkere Plattform | [Waveshare](https://www.waveshare.com/esp32-p4-wifi6-dev-kit.htm?sku=32054) | 18,99 $ (zzgl. Versand/Zoll) |

## Übersicht

| Paket | ca. Kosten |
|---|---|
| Bedienpanel (Abschnitt 2) | 34 € |
| Taster, einfache Variante | 3 € |
| Gehäusekleinteile (Abschnitt 4) | 25–30 € |
| Gehäuse drucken lassen | 30–80 € |
| … oder eigener Drucker A1 + 2 Rollen PETG + Zubehör | ca. 350–400 € |
| … oder eigener Drucker P1S Combo + 2 Rollen ASA + Zubehör | ca. 600–650 € |
| Erweiterungen DAC + MIDI | ca. 10–15 € |
