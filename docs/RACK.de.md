# MES Rack: Konzept für eine steckbare ESP32-Rechenbox

Konzept, Stand 15.12.2026 · [English](RACK.md) · nicht in der Roadmap, nichts davon ist umgesetzt

## Kurzfassung

Eine Box mit steckbaren ESP32-Rechenkarten ist machbar, wenn jede Karte ganze Spuren oder Stimmen rechnet und alle Karten am selben Audiotakt hängen. Der Vorschlag heißt hier **MES Rack**: eine Hauptkarte mit USB, Weboberfläche, Sequencer und Mischpult, dazu bis zu 8 Steckplätze für Rechen- und Erweiterungskarten.

- **Audio:** Die Karten reichen ihr fertiges Audio über einen TDM-Bus in einer Kette weiter, 48 kHz, 8 Kanäle je Kette, Takt von der Hauptkarte. Zusätzliche Latenz etwa 1–5 ms, je nach Zahl der Karten und Puffergröße.
- **Steuerung:** SPI mit eigener Auswahlleitung je Steckplatz. Noten und Regler laufen im Paketformat von MES-Swarm, mit Zeitstempel auf das Sample genau.
- **Firmware:** Jede Rechenkarte läuft mit der normalen MES-Firmware im Modus „Karte“, ohne WLAN, Web und USB. Der Code für Engines, Presets und die Notenverteilung aus MES-Swarm wird weiterverwendet.
- **Kosten:** etwa 10–15 € je S3-Rechenkarte, eine Grundausstattung mit 3 Rechenkarten, Audio und MIDI liegt bei rund 90–130 € ohne Gehäuse.

**Empfehlung:** Erst zwei billigere Schritte gehen. Erstens auch Stimmen auf den zweiten Kern des S3 verteilen; seit 0.22.0 rechnet er bereits die Effekte. Zweitens den MES pro mit dem eingebauten Leistungstest messen. Parallel kann ein Kabeltest mit zwei S3 (Abschnitt „Erster Test“) zeigen, ob Takt, Latenz und Steuerung so funktionieren wie hier geplant. Erst danach lohnt eine eigene Platine.

## Aufteilung der Arbeit

Die Arbeit wird nach Spuren, Stimmen oder ganzen Effekten verteilt, nie innerhalb einer Stimme. Jede Karte rechnet ein abgeschlossenes Stück Audio und liefert es fertig ab. Dann müssen die Karten während eines Samples nichts miteinander abstimmen, und jede weitere Karte bringt fast ihre volle Leistung ein.

| Modus | Was eine Karte rechnet | Beispiel | Eignung |
| --- | --- | --- | --- |
| Spur (multitimbral) | eine ganze Spur mit eigener Engine, eigenem Preset und MIDI-Kanal | Karte 1 Drums, Karte 2 Acid Bass, Karte 3 Pads | sehr gut, einfachster Einstieg |
| Stimmen-Pool | weitere Stimmen desselben Presets | 8 Stimmen auf der Hauptkarte, 8 auf Karte 1 = 16 Stimmen Polyphonie | gut, braucht synchrone Regler auf allen beteiligten Karten |
| Layer und Split | die zweite Klangebene oder eine Tastaturzone | Layer-Engine auf Karte 2 statt auf der Hauptkarte | gut, die Logik gibt es schon in MES und MES-Swarm |
| Effekt-Karte | ein ganzer Effekt für die Summe oder einen Send | Hall in voller Qualität auf einer eigenen Karte | gut, kostet eine zusätzliche Pufferlänge Latenz |
| Innerhalb einer Stimme | Oszillator auf Karte 1, Filter auf Karte 2 | – | ungeeignet: Austausch je Sample, Latenz in jeder Rückkopplung |

Zwei Gründe sprechen gegen das Aufteilen innerhalb einer Stimme. Filter, FM und Rückkopplungen brauchen das Ergebnis des vorigen Samples sofort, und jeder Weg über den Bus kostet mindestens einen Block von 16 Samples (0,33 ms). Außerdem verbraucht der Datenaustausch mehr Rechenzeit, als die zweite Karte einspart.

Der Stimmen-Pool hat eine Feinheit: Ein Preset mit LFO oder Arpeggiator muss auf allen beteiligten Karten gleich laufen. Das geht, weil alle Karten denselben Samplezähler haben (Abschnitt Audio-Bus) und Regleränderungen mit Zeitstempel bekommen.

## Systemaufbau

Das Rack hat drei Arten von Karten auf einer gemeinsamen Backplane: eine Hauptkarte, Rechenkarten in der Audio-Kette und Erweiterungskarten für Anschlüsse.

![Systemaufbau MES Rack](rack/architektur.de.png)

Die Hauptkarte gibt Takt und Befehle an alle Karten, das fertige Audio läuft von Karte zu Karte und zurück zur Hauptkarte. Erweiterungskarten hängen direkt an der Hauptkarte.

- **Hauptkarte:** ein S3 oder P4 mit USB, Weboberfläche, Sequencer und Mischpult. Sie kann selbst eine Spur rechnen. Wie beim Basisboard soll wahlweise S3 oder P4 stecken können.
- **Rechenkarten:** ein S3, später auch P4, ohne Bedienung. Jede rechnet eine oder zwei Spuren, einen Stimmen-Pool oder einen Effekt.
- **Erweiterungskarten:** MIDI-DIN, Audio-Ausgang und -Eingang, Regler, CV/Gate. Die bestehenden Entwürfe aus BASEBOARD, AUDIO-EXTENSION, MIDI und CV-GATE werden zu Karten im selben Steckformat.

## Audio-Bus: TDM-Kette mit gemeinsamem Takt

Die Hauptkarte erzeugt den einzigen Audiotakt, alle anderen Karten laufen als Takt-Empfänger. So laufen alle Karten auf das Sample genau gleich schnell, und es gibt kein Knacken durch Taktdrift.

**Takt und Format**

- Bittakt (BCLK) und Wortakt (WS) kommen von der Hauptkarte, 48 kHz wie heute in MES (`SYNTH_SAMPLE_RATE`).
- TDM mit 8 Kanälen zu je 32 Bit: BCLK = 48 000 × 8 × 32 = 12,288 MHz. Das schaffen S3 und P4 im Slave-Modus und eine Backplane mit kurzen Leitungen.
- 8 Kanäle = 4 Stereo-Stems je Kette. Die Hauptkarte kann eine zweite Kette am zweiten I2S-Controller betreiben, dann sind es 8 Stems.
- Jede Karte zählt die Wortakte mit. Dieser Samplezähler ist auf allen Karten gleich und dient als gemeinsame Uhr für Noten, Regler und Sequencer.

**Warum eine Kette und kein gemeinsamer Draht**

Der I2S-Ausgang des ESP32 treibt die Leitung auch in fremden Zeitschlitzen und lässt sie nicht hochohmig. Mehrere Karten auf einem gemeinsamen Datendraht würden sich also gegenseitig stören. Darum bekommt jede Karte den TDM-Strom von ihrer Vorgängerin (Eingang), schreibt ihre eigenen Kanäle hinein und gibt alles an die nächste weiter (Ausgang). Die letzte Karte liefert an die Hauptkarte zurück. Beides läuft im Vollduplex an einem I2S-Controller.

Ein leerer Steckplatz würde die Kette unterbrechen. Ein kleiner Analogschalter je Steckplatz (z. B. 74LVC1G3157, rund 0,10 €) überbrückt ihn, solange keine Karte steckt. Alternativ gilt die Regel „Steckplätze lückenlos ab 1 belegen“.

**Latenz**

- Jede Karte verzögert den durchgereichten Strom um ihre DMA-Puffer. Bei 2 × 32 Frames sind das etwa 1,3 ms je Karte, bei 2 × 16 Frames etwa 0,7 ms.
- Bei 4 Rechenkarten kommen also etwa 3–5 ms hinzu, mit kleinen Puffern unter 3 ms. Die Hauptkarte kennt die Position jeder Karte und gleicht den Versatz zwischen den Stems mit kurzen Verzögerungen aus. Sonst kämen geschichtete Klänge zweier Karten mit Kammfiltereffekt an.
- Noten bekommen einen Zeitstempel „spiele bei Sample N“ mit etwa 2 ms Vorlauf. Damit ist das Timing ohne Schwankung, auch wenn der Steuerbus gerade beschäftigt ist.

**Ausgang zu Codecs**

Der fertige Mix geht nicht durch die Kette, sondern über den zweiten I2S-Controller der Hauptkarte als normales Stereo-I2S an die Audio-Karte. Beide Controller nutzen dieselbe Taktquelle, also bleibt alles synchron. Ein ADC für Audio-Eingang steckt wie eine Rechenkarte in der Kette und belegt zwei Kanäle.

Wichtig für die Planung: MES hat heute noch keinen I2S-Treiber, Audio läuft nur über USB. Der Treiber ist für das Rack und für die geplante Audio-Erweiterung des MES pro ohnehin nötig.

## Steuerbus und Kartenerkennung

Der Steuerbus ist SPI mit 10–20 MHz, die Hauptkarte ist Master und hat eine eigene Auswahlleitung (CS) je Steckplatz. SPI ist schnell genug, um auch Presets, Wavetables oder Samples in Sekundenbruchteilen zu laden, und der ESP32 hat dafür Hardware mit DMA.

| Bus | Tempo | Vorteil | Nachteil | Einsatz |
| --- | --- | --- | --- | --- |
| SPI, CS je Slot | 10–20 MHz | schnell, DMA, einfach | eine CS-Leitung je Steckplatz | Steuerbus, empfohlen |
| UART | bis ca. 5 Mbit/s | 2 Drähte, vertraut | nur Punkt zu Punkt oder mit Bus-Treibern | erster Kabeltest, Firmware-Update über den ROM-Bootloader |
| CAN (TWAI) | 1 Mbit/s | robust, echter Bus, Fehlerprüfung | langsam für Presets und Wavetables, Transceiver je Karte | nur bei langen Kabeln zwischen Boxen |
| I2C | 0,4–1 MHz | 2 Drähte, schon im Projekt (8Encoder) | langsam, empfindlich bei vielen Teilnehmern | Erweiterungskarten, Kennungs-EEPROM |

**Ablauf auf dem Steuerbus**

- Die Hauptkarte fragt alle 1 ms jede Karte ab, die eine Unterbrechungsleitung (IRQ) zieht oder Daten bekommt. Ein Paket enthält mehrere Ereignisse mit Zeitstempel.
- Inhalt sind die Pakete aus dem MES-Swarm-Protokoll (Note, Regler, Preset, Takt), ergänzt um wenige Rack-Pakete: HELLO, BESCHREIBUNG, ZUWEISUNG, LADEN, STATUS.
- STATUS meldet Auslastung, Aussetzer und Temperatur, damit die Weboberfläche die Last je Karte zeigen kann wie heute im Leistungsprotokoll.

**Erkennung beim Start**

1. Jeder Steckplatz hat eine Erkennungsleitung (PRESENT), die die Karte auf Masse zieht. Die Hauptkarte sieht sofort, welche Plätze belegt sind, und schaltet die Überbrückung im Audio-Bus ab.
2. Drei fest verdrahtete Adress-Pins je Steckplatz sagen der Karte, in welchem Platz sie steckt. Daraus folgen ihre TDM-Kanäle.
3. Die Hauptkarte schickt HELLO, die Karte antwortet mit BESCHREIBUNG: Kartentyp, Chip, Firmware-Version, freier Speicher, Stimmenzahl, verfügbare Engines.
4. Passt die Firmware-Version nicht, spielt die Hauptkarte die eigene Firmware über SPI in die zweite OTA-Partition der Karte und startet sie neu. Notfalls geht das über UART und die Leitungen RESET und BOOT je Steckplatz.
5. Die Hauptkarte teilt Spuren, Stimmen oder Effekte zu und schickt die Presets.

Erweiterungskarten ohne eigenen Prozessor (MIDI, Codec, Regler) tragen ein kleines I2C-EEPROM mit ihrer Kennung (rund 0,20 €). So erkennt die Hauptkarte auch sie automatisch.

## Firmware-Schichten und Bezug zum bestehenden Code

Hauptkarte und Rechenkarten laufen mit derselben MES-Firmware. Ein Schalter beim Start (Steckplatz-Pins oder Einstellung) entscheidet, ob ein Chip Hauptkarte, Rechenkarte oder wie heute ein eigenständiges Gerät ist. So gibt es nur einen Build je Chip, und jede Verbesserung an den Engines kommt automatisch auf allen Karten an.

| Schicht | Hauptkarte | Rechenkarte | Bestehender Code |
| --- | --- | --- | --- |
| Bedienung | Weboberfläche mit neuer Seite „Rack“, Panel, Display | keine | `web_server.c`, `panel_ui.c` |
| Musik | Sequencer, Arpeggiator, MIDI, Verteilung auf Karten | Arpeggiator nur im Stimmen-Pool | `seq.c`, Verteilmodi aus `swarm.c` |
| Rack-Verwaltung (neu) | Erkennung, Zuweisung, Firmware verteilen, Last anzeigen | HELLO beantworten, Status melden | neu: `rack.c` |
| Protokoll | Pakete bauen, Zeitstempel | Pakete auswerten | `swarm_proto.c`, SysEx 0x40 |
| Klang | eigene Spur (optional), Mischpult je Stem, Summeneffekte | Engines, Presets, Effekte der Spur | `synth.c`, `eng_*.c`, `presets.c` |
| Transport (neu) | SPI-Master, I2S-TDM-Master, Ausgang I2S und USB | SPI-Slave, I2S-TDM-Slave | neu: `rack_bus.c`; USB in `usb_audio_midi.c` |

**Verhältnis zu MES-Swarm**

Das Rack ist im Kern „MES-Swarm über Draht mit Rückweg für Audio“. Swarm verteilt heute schon Noten reihum, als Layer oder als Split an Folger und gibt Takt und Position vor. Im Rack ist die Hauptkarte der Leiter und die Karten sind Folger. Zwei Dinge sind neu: Audio kommt zurück zur Hauptkarte, und der gemeinsame Wortakt ersetzt die Takt-PLL von Swarm. Die Spezifikation `swarm-protocol` in doeklong-common bekommt dazu einen Abschnitt für den Transport „Rack“, statt ein zweites Protokoll zu erfinden.

**Was eine Rechenkarte gewinnt**

- Kein WLAN, kein Webserver, kein USB: Beide Kerne und fast der ganze interne RAM stehen für Klang bereit. Heute (seit 0.22.0) laufen die Engines auf Kern 1, Kern 0 rechnet die Effekte und trägt Oberfläche und Netz.
- Mit zwei Render-Tasks (je Kern eine Spur oder die Hälfte der Stimmen) leistet eine Karte grob das Doppelte eines heutigen MES mini. Das ist auch für den MES mini allein interessant.
- Interne Effekte können auf der Karte bleiben (Hall je Spur) oder auf der Hauptkarte als Summeneffekt laufen, je nach Last.

## Stromversorgung, Steckverbinder und Mechanik

Die Backplane verteilt nur 5 V, jede Karte macht ihre 3,3 V selbst. So stört keine Karte die Versorgung der anderen, und die Audio-Karte bekommt einen eigenen, ruhigen Regler.

**Strom**

- Ein S3 mit Last auf beiden Kernen und ohne WLAN braucht grob 100–150 mA bei 3,3 V, also unter 0,5 W. Acht Rechenkarten liegen damit bei etwa 4 W, mit Hauptkarte, Display und Codec bei 6–8 W.
- Versorgung über eine eigene USB-C-Buchse mit Netzteil 5 V / 3 A (15 W). Der USB-Anschluss zum Rechner liefert oft nur 0,5–0,9 A und reicht nur für Hauptkarte und eine Rechenkarte.
- Jede Karte: LDO 3,3 V mit mindestens 500 mA (WLAN-Spitzen beim Start), 22 µF und 100 nF nahe am Stecker. Eine Sicherung (Polyfuse) auf der Backplane schützt bei Kurzschluss.
- Masse als durchgehende Fläche auf der Backplane, Analogmasse der Audio-Karte nur an einem Punkt verbunden.

**Steckverbinder**

Für Prototypen und Kleinserie reicht eine Buchsenleiste 2 × 20, 2,54 mm je Steckplatz (rund 1 €). Sie lässt sich von Hand löten, und ein DevKit passt über eine kleine Adapterplatine. Eine Platinenkante mit Goldkontakten (wie PCIe) wäre eleganter, kostet bei der Fertigung aber deutlich mehr und lohnt erst bei vielen Karten.

| Signale | Pins | Leitung |
| --- | --- | --- |
| 5 V | 4 | alle Steckplätze |
| Masse | 10 | alle, verteilt zwischen den Taktleitungen |
| BCLK, WS, MCLK | 3 | alle (Takt von der Hauptkarte) |
| TDM\_IN, TDM\_OUT | 2 | Kette von Platz zu Platz |
| SPI SCK, MOSI, MISO | 3 | alle |
| CS, IRQ, PRESENT, RESET, BOOT | 5 | je Steckplatz eigene Leitung |
| Adresse 0–2 | 3 | je Steckplatz fest verdrahtet |
| I2C SDA, SCL | 2 | alle (Erweiterungskarten, EEPROM) |
| SYNC | 1 | alle (Start-Impuls, Reserve) |
| MIDI TX, RX | 2 | zur MIDI-Karte |
| Reserve | 5 | – |
| **Summe** | **40** |  |

**Mechanik**

- Backplane im Europaformat 160 × 100 mm mit 8 Steckplätzen im Abstand von 20 mm. Karten 100 × 50 mm, stehend, mit Führungsschienen aus dem 3D-Drucker.
- Das Gehäuse kann das bestehende Pultgehäuse-Konzept erweitern: hinten die Karten, vorne Panel und Display.
- Die Taktleitungen laufen nur über die Backplane, maximal 16 cm. Bei 12,288 MHz braucht jede Taktleitung einen Serienwiderstand von 22–33 Ω an der Quelle, sonst gibt es Reflexionen.

## Kosten je Karte

Eine S3-Rechenkarte kostet etwa 10–15 €, eine Grundausstattung rund 90–130 € ohne Gehäuse. Die Preise sind Richtwerte aus Erfahrung und aus der Einkaufsliste des Projekts (SHOPPING.de.md), nicht tagesaktuell geprüft.

| Karte | Inhalt | Preis ca. |
| --- | --- | --- |
| Backplane, 8 Steckplätze | Platine 160 × 100 mm (5 Stück gefertigt rund 15–25 € mit Versand), 8 Buchsenleisten, 8 Analogschalter, Polyfuse, USB-C-Buchse | 15–25 € |
| Hauptkarte S3 | ESP32-S3-DevKitC-1 N16R8 auf Adapter (3 Stück sind vorhanden) | 10–15 € |
| Hauptkarte P4 | Waveshare ESP32-P4 4,3" über Flachkabel, wie MES pro | Preis des vorhandenen Boards |
| Rechenkarte S3, Prototyp | DevKitC N16R8 auf Adapterplatine | 12–18 € |
| Rechenkarte S3, eigene Platine | Modul ESP32-S3-WROOM-1 N16R8, LDO, Stecker, Platine | 9–12 € |
| Rechenkarte P4 | P4-Modul ohne Display, Preis und Verfügbarkeit noch prüfen | ca. 20–30 € |
| Audio-Karte einfach | PCM5102A (Line-Out) und PCM1808 (Line-In), wie in AUDIO-EXTENSION.de.md | 10–15 € |
| Audio-Karte mehrkanalig | TDM-Codec mit 6 Ein- und 8 Ausgängen (z. B. CS42448), Klinkenbuchsen | 25–40 € |
| MIDI-Karte | Optokoppler 6N138, 2 DIN- oder TRS-Buchsen, EEPROM | 4–8 € |
| Regler-Karte | 8Encoder am I2C oder eigene Potis mit ADC | 5–20 € |
| CV/Gate-Karte | bestehender Entwurf aus CV-GATE.de.md | wie dort |
| Netzteil | USB-C, 5 V / 3 A | ca. 10 € |

**Beispiel:** Backplane, Hauptkarte S3, 3 Rechenkarten (Prototyp), Audio-Karte einfach, MIDI-Karte und Netzteil ergeben etwa 90–130 €. Dazu kommen Gehäuse und Kleinteile, rund 30–80 € für den Druck.

## Vergleich mit dem MES pro und anderen Wegen

Der MES pro und der zweite Kern des S3 bringen schneller mehr Leistung als das Rack, das Rack skaliert dafür ohne Obergrenze. Die Leistungsangaben für den P4 sind Schätzungen aus den Datenblättern (S3: 2 Kerne mit 240 MHz, P4: 2 Kerne mit 400 MHz und schnellerer Gleitkommaeinheit). Gemessen ist noch nichts, der Leistungstest aus 0.20.0 kann das auf dem MES pro klären.

| Weg | Leistung gegenüber MES mini heute | Aufwand | Kosten | Grenze |
| --- | --- | --- | --- | --- |
| S3 mit zweitem Render-Kern | bis knapp 2× | Firmware: Render-Task auf Kern 0, Last aufteilen | 0 € | WLAN und Web teilen sich Kern 0 |
| MES pro (P4) | geschätzt 1,5–2,5×, mit zweitem Kern 3–4× | Port läuft schon, Messung fehlt | vorhandenes Board | ein Chip |
| Zwei S3 per Kabel | etwa 2×, mit zweitem Kern 3–4× | I2S-Treiber, SPI, Rack-Modul in der Firmware | 0 € (DevKits vorhanden) | Test, kein Gerät |
| MES Rack mit S3-Karten | je Karte etwa 2× dazu (beide Kerne frei) | Firmware wie oben plus Backplane, Karten, Gehäuse | 90–130 € Grundausstattung | 8 Steckplätze, 4–8 Stereo-Stems |
| MES Rack mit P4-Hauptkarte | Hauptkarte selbst rechnet mit, 3 I2S-Controller | wie oben, P4-Pins prüfen | dazu P4-Board | wie oben |

**Einordnung**

- Wer einfach mehr Stimmen und volle Effekte will, kommt mit P4 plus zweitem Kern wahrscheinlich ans Ziel, ohne neue Hardware.
- Das Rack lohnt sich, wenn MES zum multitimbralen Gerät mit vielen gleichzeitigen Spuren, Einzelausgängen und steckbaren Anschlüssen werden soll. Diesen Mehrwert liefert ein einzelner Chip nicht.
- Beides schließt sich nicht aus: Ein P4 ist die beste Hauptkarte, weil er 3 I2S-Controller, mehr RAM und das große Display hat.

## Erster Test mit zwei S3 per Kabel

Zwei der drei vorhandenen DevKits reichen, um die drei Kernfragen zu klären: läuft der gemeinsame Takt stabil, wie groß ist die Latenz, und reicht SPI für die Steuerung. Es braucht keine Platine, nur 9 Steckbrücken von höchstens 10 cm Länge.

| Signal | S3 A (Hauptkarte) | S3 B (Rechenkarte) |
| --- | --- | --- |
| BCLK | I2S-Master, Ausgang | I2S-Slave, Eingang |
| WS | Ausgang | Eingang |
| TDM-Daten | Eingang (von B) | Ausgang (zu A) |
| SPI SCK, MOSI, MISO, CS | Master | Slave |
| IRQ | Eingang | Ausgang |
| GND | GND | GND, gemeinsame Masse ist Pflicht |

Die Pins wählt der Test aus den freien Pins des Basisboards (RSV1, RSV2 und die I2S-Pins). Versorgt werden beide Boards über ihr eigenes USB-Kabel, A hängt am Rechner für USB-Audio.

**Ablauf**

1. Firmware-Modus „Rack-Test“ als eigener Build-Schalter, nicht im normalen Release.
2. B rechnet einen Testton mit Zeitmarke im Signal und schickt ihn über TDM. A misst die Laufzeit, zählt Aussetzer und gibt den Ton über USB aus.
3. A schickt Noten mit Zeitstempel per SPI. B spielt die Acid-Engine, A eine eigene Spur. In der DAW wird geprüft, ob beide Spuren auf das Sample genau zusammenpassen.
4. Dauertest über eine Stunde mit voller Last auf B (Orgel Rotary Fast, größter Lastfresser laut Leistungstest).
5. Ergebnis ins Leistungsprotokoll: Laufzeit, Aussetzer, Last auf beiden Karten.

**Erfolgskriterien**

- [ ] 0 Aussetzer in einer Stunde
- [ ] Zusätzliche Latenz unter 3 ms
- [ ] Notenversatz zwischen A und B unter 1 Sample nach Ausgleich
- [ ] SPI-Last auf A unter 5 % bei dichtem Sequencer-Pattern

Aufwand geschätzt: I2S-TDM-Treiber, SPI-Verbindung und ein schlankes Testmodul, ohne Weboberfläche. Der I2S-Teil ist danach für die Audio-Erweiterung des MES pro wiederverwendbar.

## Risiken und offene Fragen

Das größte Risiko ist der Aufwand für Firmware und Platine, nicht die Technik. Die Bausteine (I2S im Slave-Modus, TDM, SPI mit DMA) sind beim ESP32 bekannt und dokumentiert.

| Risiko | Folge | Gegenmaßnahme |
| --- | --- | --- |
| Kette bricht bei einer Karte ab | Stille für alle Karten dahinter | Analogschalter je Steckplatz, Hauptkarte meldet die fehlerhafte Karte |
| Latenz wächst mit jeder Karte | spürbar ab etwa 5 ms beim Live-Spielen | kleine DMA-Puffer, zweite Kette am zweiten I2S-Controller |
| Flash-Schreiben hält den Cache an (bekannt aus 0.21.0) | Aussetzer auf der Karte, Knacken im Mix | Karten schreiben nichts in den Flash, während etwas klingt |
| Firmware-Stände laufen auseinander | Karten verstehen Pakete falsch | Versionsprüfung im HELLO, automatisches Update von der Hauptkarte |
| Störungen auf der Backplane | Knackser, falsche Bits | Serienwiderstände, Masse zwischen den Taktleitungen, kurze Leitungen |
| Mehr Teile, mehr Fehlerquellen | Support und Nachbau schwieriger | eine Firmware für alles, klare Kartenkennung, Prototyp mit DevKits |

**Offene Fragen an Frank**

- Was ist das wichtigere Ziel: mehr Stimmen und Effekte für einen Klang, oder viele Spuren gleichzeitig mit Einzelausgängen?
- Soll die Hauptkarte S3 oder P4 sein, oder beides wählbar wie beim Basisboard?
- Wie viele Steckplätze sind sinnvoll: 4 für eine kompakte Box oder 8?
- Ist ein Kabeltest mit zwei S3 gewünscht, bevor eine Platine entsteht?

**Mögliche nächste Schritte** (nur nach Freigabe, nichts davon steht in der Roadmap)

1. MES pro mit dem Leistungstest messen und Kern 0 des S3 als zweiten Render-Kern prüfen.
2. I2S-Treiber mit TDM bauen. Er wird für die Audio-Erweiterung des MES pro ohnehin gebraucht.
3. Kabeltest mit zwei S3 nach dem Abschnitt oben.
4. Bei Erfolg: Spezifikation „Rack“ in doeklong-common, dann Backplane und Karten zeichnen.
