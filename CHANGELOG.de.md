# Änderungsprotokoll – MES Multi-Engine Synth

**Deutsch** · [English](CHANGELOG.md)

Die aktuelle Versionsnummer steht in der Datei `VERSION`. Sie wird in die Firmware übernommen und erscheint in der
Weboberfläche (Kopfzeile und ⚙ Einstellungen), im Startprotokoll über die COM-Buchse und in `firmware/VERSION.txt`.

Schema: **Haupt.Neben.Korrektur**. Neue Funktionen erhöhen die mittlere Zahl, reine Fehlerbehebungen die letzte.
Bis zur fertig aufgebauten und getesteten Hardware (Panel, Gehäuse) bleibt die Hauptnummer 0.

## Unveröffentlicht
- **Prototyp-Platine MIDI + Audio:** Lötplan für eine 4 × 6 cm Lochrasterplatine mit Eckbefestigung, siehe
  [docs/PROTOBOARD.de.md](docs/PROTOBOARD.de.md). Alle Signale kommen über ein
  10-poliges Flachbandkabel vom P4.
- **Basisboard, Flachkabel zum P4:** Die Doku weist jetzt darauf hin, dass Waveshare die beiden Reihen der Stiftleiste
  andersherum zählt; nach Nummern 1:1 verdrahtet wären 5 V und 3,3 V vertauscht gewesen.
- **MIDI-Schaltung korrigiert:** Beim Optokoppler H11L1 waren Pin 4 (Ausgang) und Pin 5 (GND) vertauscht, und Q1 war im
  Streifenraster-Bild spiegelverkehrt gezeichnet. J1 am MIDI-Modul und J_MIDI am Basisboard heißen jetzt TX, 3V3, GND, RX.
- **Anschlussplatte: USB-Buchsen von innen verschraubt:** Die drei USB-C-Einbauverlängerungen (USB, UART, HOST) halten mit
  je 2 × M3 × 8 von innen durch ihre Flansche in Sacklöcher; ein 1,5-mm-Polster hinter der Platte gibt dem Gewinde Platz,
  hinten sind keine Schraubenköpfe mehr zu sehen.
- **Pult Version 7, Variante „C“ (Entwurf, noch nicht drucken):** flacher und leichter, 186 × 132 mm, vorn 26 mm und hinten
  53 mm hoch (bisher 34/57); die acht 8Encoder-Knöpfe sitzen mittig unter dem Display, so können Beschriftungen auf dem
  Bildschirm direkt über jedem Knopf stehen; schwebender Sockel, vorn und seitlich 6 mm zurückgesetzt; klare Kanten; orange
  Seitenwangen (eigene Teile, je 2 × M3); graue Deckplatte mit dunklem Feld um Display und Knöpfe; 0,8-mm-Schattenfuge
  zwischen Deckplatte und Wanne; Vertiefungen für vier selbstklebende Gummifüße. Schnittstelle 2 für das IO-Modul: Platte
  140 mm breit. Anschlussplatte: Ein/Aus-Schalter (Miniatur-Kippschalter in der USB-Versorgung), dritte USB-C-Buchse HOST für
  USB-Geräte wie ein DC-gekoppeltes CV-Interface im Rack, größere, weiß eingelegte Beschriftung.
- **Feste Schnittstelle zwischen Pult und IO-Modul:** `case/io_interface.scad` enthält Fenster, Rahmen, Schraubenlagen und den
  Platz hinter der Platte; die Anschlussplatte kann sich jetzt ändern, ohne dass sich das Gehäuse ändert. Zwei Füße unter der
  Ablage werden von unten durch den Boden verschraubt, so nimmt das Gehäuse den Steckerdruck auf und nicht nur die zwei Laschenschrauben.
- **Pult Version 6 (Entwurf, noch nicht drucken):** Display wird von oben in eine Tasche mit Auflagekante gesetzt (Passungen
  nach einem gut passenden Referenzgehäuse), nach rechts verschoben für die USB-C-Einbauverlängerungen; 8Encoder abgedeckt und
  von hinten verschraubt wie das bestätigte Teststück; Fenster für die Anschlussplatte in der Rückwand; Bodenpfosten für das
  PCM1808-Modul; abgerundete Ecken und Kanten; nirgends Einschmelzmuttern.
- **Anschlussplatte:** MIDI IN/OUT als 5-polige DIN-Buchsen auf Breakout-Platinen, AUDIO IN (TRRS-Breakout) und AUDIO OUT
  (PCM5102-Modul) in Taschen mit verschraubten Stegen, USB und UART übereinander; eine Ablage hinten trägt die MIDI-Lochrasterplatine
  (4 × 6 cm).
- **8Encoder-Teststück:** von hinten verschraubt (zwei Stege, 4 × M3 × 10, keine Einschmelzmuttern), LEDs und Schalter aus der
  Herstellerzeichnung ausgemessen; der Testdruck passt.
- **Anschlussplatte fürs Pult (Entwurf):** `case/connector_plate.scad` – eine eigene Platte für MIDI IN/OUT, AUDIO IN/OUT
  (3,5 mm) und eine USB-C-Einbauverlängerung, die von innen in ein Fenster der Rückwand gesetzt und mit M3 direkt in den Kunststoff
  geschraubt wird; die Buchsen sitzen auf einer Lochrasterplatine auf vier Pfosten dahinter. Maße noch offen, noch keine Druckdateien.
- **Rast-Test fürs Pult:** `case/snap_test.scad` / `case/3mf/MES-snap-test.3mf` – 8Encoder mit vier federnden Haken statt
  Schrauben und eine verdeckte Rastung zwischen Deckplatte und Wanne, zum Ausprobieren, bevor das Pult umgebaut wird.
- **8Encoder-Maße aus der Herstellerzeichnung:** Gerät 8 mm hoch (bisher 13), Achsabstand 13 mm (bisher 14), erste Achse 23,4 mm
  vom Grove-Ende (bisher 18,5). Nummern 1–8 und Haltedome im Pult sowie der Rast-Test (Haken 1,2 mm mit verdecktem Schlitz
  um den Arm, damit sie beim niedrigeren Gerät weich bleiben) angepasst. Ausschnitt mit den runden Ecken des Geräts (R 4),
  Testteile mit runden Ecken.
- **Rast-Test, zweite Fassung:** Der Streifen deckt den 8Encoder jetzt ab (sichtbar nur Knöpfe, LEDs und Feinschalter, Nummern 1–8
  eingraviert), und zwei Riegel zwischen federnden Pfosten halten das Gerät von unten statt Haken an seiner runden Kante.
  Platte 4 mm (die erhöhte Oberseite des Geräts ist 2 mm hoch), die Testteile für die Rastung Deckplatte–Wanne entfallen.
- **8Encoder-Teststück verschraubt statt eingerastet:** Die Riegel hielten nicht. Jetzt zwei Stege quer über die Rückseite, mit
  M3 × 10 direkt in den Kunststoff geschraubt (Kernloch 2,6 mm), und zwei Zapfen in den Löchern des Geräts. LED-Löcher (3,4 mm vom
  Rand) und Schalterfenster (5 mm vom Ende, oben aufgeweitet) an die maßstäblich aus der Herstellerzeichnung gemessene Lage verschoben.
- **Pult für den MES pro mit dem 8Encoder:** `case/mes_console.scad`, 170 × 132 mm, 10° Neigung (34/54 mm hoch). Display oben links
  mit dem Glas bündig in der Deckplatte (das Board hängt an zwei Stegen, die an seine Gewindebolzen geschraubt werden), 8Encoder darunter,
  beide USB-C-Buchsen über kurze Tunnel in der linken Wand erreichbar (Display 10 mm von der Wand abgerückt), MIDI und Audio ein/aus (3,5 mm) in der Rückwand, wahlweise RJ45-Öffnung für ein Eurorack-CV/Gate-
  Modul. Die Deckplatte wird von unten durch die Wanne verschraubt, oben keine Schrauben. STLs `case/stl/MES-console-*.stl`, 3MF `case/3mf/MES-console-tray.3mf` und `MES-console-panel-3colour.3mf`.
- **Flaches Minimalgehäuse für den MES pro:** `case/mes_pro.scad` für das Waveshare-Board ESP32-P4 4,3", außen
  121,2 × 73,6 × 15,3 mm: eine steife Schale mit 3-mm-Wänden, das Glas bündig im Rand, das Board von hinten an seine eigenen
  Gewindebolzen geschraubt (M2,5). Öffnungen für USB-C, TF-Karte, 40-polige Stiftleiste, Mikrofone und Lüftung,
  RESET/BOOT/POWER über drei kleine Drucktasten, Beschriftung USB, UART, SD, RST, BOOT, PWR als Vertiefung in den Seitenwänden. STLs
  `case/stl/MES-pro-all-*.stl`, fertige 3MF `case/3mf/MES-pro-3colour.3mf`. Maße am Board gemessen (Glas bis
  Board-Rückseite 7,1 mm, Bolzen 3,8 mm).
- **Mini-Gehäuse als fertige 3MF fürs AMS:** Das Mini-Gehäuse passt jetzt für ESP32-S3-Boards mit 28 × 63,3 mm (Stiftleisten 25,4 mm
  auseinander), außen 33,5 × 69,4 × 19 mm. `case/3mf/MES-mini-3colour.3mf` enthält Unterteil, Deckel und die
  Einlagen als ein Objekt, die Filamente sind schon zugeordnet (1 = schwarz, 2 = weiß, 3 = orange, alle PETG). Die Datei ist ein komplettes
  Projekt für den P1S; ohne Filamentliste legte Bambu Studio sonst alle Teile auf Filament 1.
  Der Deckel rastet jetzt ein (dünne federnde Zunge mit 1 mm hoher Rastnase, die in eine Kerbe der Stirnwand fällt;
  Schräge beim Zuschieben, steile Kante gegen Herausziehen; zum Öffnen die Griffkante anheben)
  und wird mit der Oberseite nach unten gedruckt. Erzeugt von `tools/gen_3mf.py`; der Workflow „Case STL“ baut die Datei nach jeder Änderung an den `.scad`-Dateien neu.
- **Display um 180° drehen (MES pro und MES mini):** Neue Einstellung „Display um 180° drehen“ in der Weboberfläche
  unter „Arpeggiator & Spielhilfen“, gespeichert im Gerät. Beim MES pro dreht sie Bild und Touch-Leiste mit (z. B. damit
  die USB-Kabel oben herauskommen); die Drehung kostet keine zusätzliche Rechenzeit. Beim MES mini wirkt sie zusätzlich
  zur menuconfig-Einstellung „Anzeige um 180° drehen“.
- **Englische und deutsche Texte angeglichen:** Die englischen Dokumente entsprechen jetzt inhaltlich den deutschen
  (Änderungsprotokoll 0.10.0–0.12.0, README, INSTALL, FEATURES, BASEBOARD, MIDI, Einkaufsliste); die deutsche README
  nennt jetzt auch `POST /api/ota`. Versionsangaben in README, FEATURES und ROADMAP auf 0.26.0 gebracht.
- **Weboberfläche:** Drei Texte, die in der englischen Oberfläche deutsch blieben, sind übersetzt (Prüfsummenfeld,
  „Regler 1–3“ bei nicht belegten Modular-Reglern, „Beim Laden auch den passenden Sound laden“).

## 0.26.0 – 15.12.2026
- **MES-Swarm und Schwarm-Musik auf dem MES pro (ESP32-P4):** Das WLAN des P4 läuft über den ESP32-C6 mit esp_hosted, das kein ESP-NOW durchreicht. Der Verbund läuft deshalb zusätzlich über **UDP im gemeinsamen WLAN** (Port 47460): HELLO, BYE und PANIC als Rundsendung, alles andere direkt an jedes Gerät (Router halten Rundsendungen bis zum nächsten Beacon zurück, direkte Pakete nicht).
  - Der MES mini sendet über ESP-NOW und UDP, wenn er ein Netz hat; doppelte Pakete fallen heraus. So spielen MES mini und MES pro im selben Schwarm.
  - Der MES pro muss im selben Netz sein wie die anderen: alle Geräte am selben Router oder der MES pro im Access Point eines MES mini (`MES-XXXX`).
  - Die Einstellungen zeigen, über welchen Weg jedes Gerät zu hören ist (ESP-NOW, WLAN oder beides).
- **Schwarm-Musik klingt musikalischer** (nach dem ersten Test mit dem Berlin Arp, auf den in falscher Tonart und viel zu dicht geantwortet wurde):
  - **Tonart automatisch:** Der Leiter erkennt die Tonart aus den gespielten Noten aller Geräte (Dur oder Moll, Krumhansl-Profile, alle 2 s neu geschätzt; ein Wechsel muss zweimal hintereinander gewinnen) und sendet sie an die Folger. Standardmäßig an; ausgeschaltet gilt die eingestellte Tonart.
  - **Antworten auf:** alle Noten, nur Noten auf den Zählzeiten (Standard) oder nur Noten am Taktanfang.
  - **Höchstens Antworten pro Takt:** 1–8 oder unbegrenzt (Standard 4).
  - Antwortketten sind standardmäßig aus (nur auf gespielte Noten antworten).
- **Weboberfläche:** Nach einem Presetwechsel in eine andere Bank lädt die Oberfläche ihren Status neu, mit Wiederholung; vorher konnten die Spalten Engine und Preset im Leistungsprotokoll nach einem fehlgeschlagenen Nachladen auf der alten Engine stehen bleiben.
- **Protokoll:** Entwurf 0.4 (Transport über UDP, Tonart automatisch), siehe `docs/specs/swarm-protocol.de.md`.

## 0.25.0 – 15.12.2026
- **Neue Demo-Songs:** Drei der vier Demo-Songs durch progressivere Stücke ersetzt: „Night Circuit“ (Berliner Schule, 120 BPM: ineinandergreifende Sequenzerlinien auf Poly VA, die parallel transponiert werden, Flächen der String Machine, ein Solo auf dem Mono 3-OSC mit Glide, lange Filterfahrten), „Mandala“ (Progressive Goa, 138 BPM: rollender Offbeat-Bass, phrygische Sechzehntellinien, Breakdown mit Flächen und Thema) und „Basalt Echo“ (Electro-Dub, 116 BPM: gebrochener Electro-Beat mit tiefer, lang ausklingender Bassdrum, Offbeat-Akkordstabs mit Dub-Echo und Echo-Würfen, Zwischenteil mit FM-Piano). „Glass Garden“ (Ambient) bleibt.
- **Weniger Hall:** Alle Demo-Songs nutzen deutlich weniger Hall (höchstens 14 % statt bis zu 45 %); den Raum gibt jetzt vor allem das Delay.

## 0.24.0 – 15.12.2026
- **Weniger Rechenzeit, gleicher Klang** (Ansatz aus der Analyse eines fremden Makro-Oszillator-Ports, kein Code übernommen):
  - **Unhörbares wird nicht gerechnet:** Oszillatoren mit Mischer-Anteil 0 in Mono 3-OSC (62 von 128 Werksklängen) und Poly VA, das ungenutzte Wellenpaar in Macro Osc (VA, Wavefolder, Akkord) bei Morph 0 oder 100 % und der Chorus bei Anteil 0 (nur der Eingang wird mitgeschrieben, damit beim Aufdrehen gleich die letzten Töne anliegen).
  - **Teure Steuergrößen nur bei Änderung:** Tonhöhe, Filterkoeffizienten (exp2f, tanf, expf) und die Obertöne von Macro Osc „Additiv“ (8 powf + 8 expf je Stimme) werden je Stimme gemerkt und nur neu gerechnet, wenn sich ihr Eingang ändert. Poly VA, Poly DCO, Wavetable, Acid Bass, Mono 3-OSC und Macro Osc. Über alle Werksklänge etwa 20 % weniger Aufrufe der Mathe-Bibliothek (Macro Osc 30 → 19, Poly VA 18,6 → 12,9 je 16 Samples).
  - **LFO-Modulation in Mono 3-OSC blockweise:** Mit Osc 3 in „Lo“ als reinem LFO (ohne Rauschanteil) werden Tonhöhen- und Filtermodulation einmal je 16 Samples gerechnet und dazwischen interpoliert statt exp2f/expf je Sample. Mit Rauschen oder Osc 3 im Audiobereich bleibt alles je Sample.
  - **Mehr Engines im IRAM:** Macro Osc läuft jetzt auf beiden Geräten aus dem internen RAM (etwa 5 KB). Auf dem MES pro (ESP32-P4) folgen standardmäßig alle übrigen Engines: Acid Bass, Drums, String Machine, Wavetable, Saiten & Mallets und Chiptune (etwa 11 KB) sowie Modular und Ambient (etwa 14 KB). Kein Kaltstart aus dem Flash nach einem Engine-Wechsel, keine Cache-Fehlgriffe durch WLAN. Auf dem MES mini (ESP32-S3) bleiben sie im Flash: Messungen zeigten dort kaum Gewinn für 19 KB weniger freies RAM. menuconfig: `SYNTH_DSP_IRAM_MORE`, `SYNTH_DSP_IRAM_LARGE`.
  - PC-Vergleich aller 1792 Werksklänge: 1584 bitgleich, 205 weichen um höchstens 1 LSB ab (Rundung), die 3 Klänge mit LFO in Mono 3-OSC um höchstens 0,06 dB im Pegel.
- **Roadmap:** neue Punkte Voice Character, MIDI und Audio über WLAN, weitere Macro-Osc-Modelle.

## 0.23.0 – 15.12.2026
- **Demo-Songs:** ⚙ Einstellungen → neuer Reiter „Demo“ mit vier Stücken in verschiedenen Genres, die der Synth live mit seinen eigenen Engines spielt (je etwa 2–3 Minuten): „Neon Drive“ (Synthwave, Poly DCO + Drums), „Acid Rain“ (Acid House, Acid Bass + String Machine + Drums), „Pixel Quest“ (Chiptune mit Tonartwechsel, Chiptune + Drums) und „Glass Garden“ (Ambient, Saiten & Mallets + String Machine). Jeder Song nutzt den Split aus Sound A und Sound B, wechselt zwischen den Abschnitten die Klänge und fährt Regler wie Cutoff und Resonanz (in der Oberfläche sichtbar). Danach sind voriger Klang, Spielhilfen und Sound B wieder da; der Sequencer hält für das Demo an. Effekte und volle Stimmenzahl sind während des Demos eingeschaltet.
- **Ausgabe herunterladen:** Mit „Ausgabe aufnehmen“ schickt der Synth, was er spielt, über WLAN in den Browser-Tab; am Ende gibt es eine WAV-Datei (48 kHz, 16 Bit, Stereo, verlustfrei) und eine komprimierte Datei (Opus/WebM, in Safari AAC/M4A) zum Herunterladen. Wahlweise „Im Browser mithören“ (auch ohne USB-Audio-Verbindung) und „Sparsam übertragen“ (IMA-ADPCM, ein Viertel der WLAN-Daten) bei schwachem WLAN. Braucht PSRAM.
- Die Web-Vorschau ohne Gerät spielt die Demo-Songs ebenfalls (echter Code als WebAssembly), samt Download.
- PC-Test `test/demo_test.c`: spielt alle Songs wie im Gerät und prüft Länge, Noten, Pegel, gültigen Ausgang und dass der vorige Klang wiederkommt.
- Dieses Release enthält auch Version 0.22.0 (Effekte auf dem zweiten Kern), die nicht einzeln veröffentlicht wurde. Der trockene Audioblock belegt im Gerät nur noch 48 Frames (4 KB weniger interner RAM).

## 0.22.0 – 15.12.2026
- **Beide Prozessorkerne:** Die Klangerzeugung läuft jetzt auf zwei Kernen. Kern 1 rechnet Ereignisse, Sequencer und Engines, Kern 0 gleichzeitig Chorus, Delay, Hall und Ausgang des vorigen Blocks. Das entlastet den Audio-Kern um die Effekte (beim Hall bisher rund 13 % auf dem S3). Der Ausgang kommt dafür 1 ms später; der Klang ist sonst bitgleich.
- **Lastanzeige je Kern:** Die Kopfzeile zeigt „CPU 45 % | 20 %“ (Audio-Kern | Effekt-Kern), der Tooltip die Aufteilung. Das Leistungsprotokoll hat die neue Spalte „Effekt-Kern %“; Chorus, Delay und Hall beziehen sich jetzt auf den Effekt-Kern, „Spitze“ ist der längste Block auf einem der beiden Kerne.

## 0.21.0 – 14.12.2026
- **Interne Effekte abschaltbar:** Effekte-Reiter → „Interne Effekte“: Chorus, Delay und Hall werden gar nicht mehr gerechnet, unabhängig vom Preset, etwa für externe Effektgeräte. Die Einstellung gilt für das Gerät und bleibt gespeichert. Beim Wiedereinschalten starten die Effekte mit leeren Puffern.
- **Hall „Sparsam“:** Effekte-Reiter → „Interne Effekte“ → Hall-Qualität. Der Hall rechnet dann mit halber Abtastrate (gleiche Hallzeiten, etwas weniger Höhen im Nachhall) und braucht rund 40 % weniger Rechenzeit. Gilt für das Gerät und bleibt gespeichert; Standard bleibt „Voll“.
- **Stimmenzahl wählbar mit Qualitätsstufe:** Spielhilfen → „Stimmen“: Alle, 4, 2 oder 1. Das Limit gilt für alle mehrstimmigen Engines. Bei 1 oder 2 Stimmen rechnen Poly VA und FM 4-OP mit doppelter Abtastrate und Halbband-Filter (im Test 7 dB bzw. 11–13 dB weniger Aliasing bei hohen Tönen), Poly DCO nutzt dann das voll nichtlineare, doppelt abgetastete Kaskadenfilter der Mono-Engines. Standard bleibt „Alle“; damit klingen alle Werksklänge unverändert.
- **Engine-Wechsel lädt ein Preset:** Wer die Engine wechselt (Weboberfläche, Panel, MIDI-CC 3), bekommt das zuletzt gewählte Preset dieser Engine, beim ersten Mal Platz 001. Bisher war danach kein Preset ausgewählt. Die Auswahl je Engine bleibt gespeichert.
- **Einstellungen mit Reitern:** Der ⚙-Dialog ist breiter und in Reiter geteilt (Allgemein, MES-Swarm, Schwarm-Musik, Leistung, Update, Bedienung). Man muss nicht mehr scrollen; der zuletzt gewählte Reiter bleibt im Browser gemerkt. Die Anzeigen „Swarm“ und „● Protokoll“ öffnen direkt den passenden Reiter.
- **Weniger Knackser und Lastspitzen** (Auswertung des ersten automatischen Leistungstests):
  - **Modular:** Jeder Anschlag löschte 64 KB Kammfilter-Puffer im PSRAM, ein Engine-Wechsel sogar 384 KB. Das kostete mehrere Millisekunden und drückte die Reserve auf 1,4 ms. Die Puffer gelten jetzt bis zum ersten Schreiben als still, der Klang ist bitgleich.
  - **Saiten & Mallets beim Anschlag:** Jede gezupfte Saite löschte 8 KB im PSRAM; ein 6-Ton-Akkord erzeugte so eine Spitze von 228 %. Das Löschen entfällt, der Klang ist bitgleich.
  - **Ambient und Saiten & Mallets:** Beim Engine-Wechsel wird der Shimmer- bzw. Saitenpuffer nicht mehr gelöscht (64 KB bzw. 48 KB), ebenfalls bitgleich.
  - **Engine-Wechsel:** Die alte Engine wird über 10 ms ausgeblendet, statt mitten im Ton abzubrechen.
  - **Aussetzerzählung:** Der Puffer wird nach jedem gerechneten Block geprüft, nicht nur beim Wecken. So zählen auch Aussetzer während eines langen Blocks.
- **Orgel schneller:** Die Teiltöne entstehen per Rekursion aus einem rotierenden Grundton statt aus neun Tabellenzugriffen je Stimme und Sample. Der Klang weicht im Spektrum höchstens um 0,01 dB ab. Die Orgel-Schleife liegt jetzt ebenfalls im IRAM.

## 0.20.0 – 14.12.2026
- **Automatischer Leistungstest:** ⚙ Einstellungen → Leistungsprotokoll → „Leistungstest starten“. Der Test spielt in etwa 7 Minuten selbst 30 s Leerlauf, je Engine zwei Klänge (den ersten der Bank und den rechenintensivsten Werksklang, bei Mono 3-OSC drei) mit einem gehaltenen 6-Ton-Akkord und 30 s Sequencer, zeichnet dabei das Leistungsprotokoll auf und lädt am Ende die CSV-Datei herunter. Danach ist wieder das vorherige Preset geladen. Abbrechen ist jederzeit möglich. USB-Audio sollte am Rechner offen sein, damit auch die Reserve gemessen wird.

## 0.19.0 – 14.12.2026
- **Schwarm-Musik (ESP32-S3):** MES-Geräte antworten einander. Jedes Gerät im Verbund meldet die Noten, die es spielt (Sequencer, Arpeggiator, Klaviatur, MIDI); Geräte mit eingeschalteter Antwort spielen darauf eine eigene Stimme. Einstellungen unter ⚙ → MES-Swarm → Schwarm-Musik:
  - **Charakter:** Echo (gleicher Ton, später), Harmonie (Terz, Quinte, Sexte oder Oktave darüber), Gegenstimme (Gegenbewegung nach unten auf dem „und“) oder Rhythmus (kurzes Motiv aus Grundton und Quinte).
  - **Wahrscheinlichkeit** (Pausen), **Verzögerung** in Sechzehnteln (1–16), **Oktavlage** (−2 bis +2 Oktaven), **Antwortketten** (Antworten auf Antworten, bis zur dritten Generation; jede Generation leiser, damit Ketten ausklingen).
  - **Tonart und Skala** (Dur, Moll, Dorisch, Pentatonik, chromatisch) gibt der Leiter vor; Antworten bleiben immer in der Skala.
  - Läuft der Schwarm-Takt, fallen Antworten auf das Sechzehntelraster des Leiters.
- **Protokoll:** Entwurf 0.3 mit den neuen Paketen PLAYED (`22`) und KEY (`23`), siehe `docs/specs/swarm-protocol.de.md`.
- **PC-Test:** Antwortlogik (Skala, Tonumfang, Kettenende, Wahrscheinlichkeit) in `test/swarm_test.c`.

## 0.18.0 – 14.12.2026
- **Weniger Grundlast (Leistung Stufe 0 und 1):** Klang hörbar unverändert; am PC verglichen über alle 1792 Werksklänge (Pegel höchstens 0,03 dB, Klangspektrum höchstens 0,2 dB Abweichung).
  - **Effekte schlafen, solange nichts klingt:** Chorus, Delay und Hall setzen aus, sobald Eingang und Ausklang unter -120 dB liegen, und starten mit dem nächsten Ton sofort wieder. Das Delay rechnet bei Anteil 0 nicht mehr, sondern schreibt nur den Eingang mit, damit es beim Aufdrehen gleich die letzten Töne wiederholt.
  - **Hall blockweise:** Jeder Kamm- und Allpassfilter rechnet 16 Samples am Stück, statt für jedes Sample alle 24 Filter neu zu laden (gleiches Ergebnis).
  - **Sättigung ohne Division:** `softclip()` (Ausgang und alle Filter) kommt aus einer Tabelle; eine Gleitkomma-Division ist auf dem ESP32-S3 ein Unterprogrammaufruf. Abweichung unter 0,00001.
  - **Rechen-Flags für den Klangcode:** Divisionen durch Konstanten werden zu Multiplikationen (`-freciprocal-math`, `-fno-math-errno` u. a.); die PC-Tests laufen mit denselben Flags.
  - **Zeitkritischer Code im internen RAM:** Render-Schleife mit Effekten sowie Poly VA, Mono 3-OSC, Poly DCO und FM 4-OP liegen im IRAM statt im Flash. Den Befehls-Cache teilen sich beide Kerne; WLAN und Webserver verdrängen den Klangcode so nicht mehr.
- **Genauere Lastanzeige:** gemessen mit dem CPU-Taktzähler statt mit dem Systemtimer (der kostete selbst Zeit), aufgeteilt in Engine, Chorus, Delay, Hall und Rest: im Tooltip der Kopfzeile, als eigene Spalten im Leistungsprotokoll und im Startprotokoll. Die Spalte „davon Effekte+Rest %“ ist damit aufgeteilt.
- Audio-Task mit 6 KB Stack (vorher 4 KB), weil die Effekte jetzt Blockpuffer auf dem Stack haben.
- **Internes RAM:** Das IRAM für den Klangcode kostet etwa 16 KB internes RAM. Zum Ausgleich legt der MES mini die Puffer von WLAN und Netzwerk-Stack bevorzugt ins PSRAM (`CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP`). Das IRAM lässt sich mit `SYNTH_DSP_IRAM` im menuconfig abschalten.

## 0.17.0 – 14.12.2026
- **WLAN-Namen je Gerät eindeutig:** Der Access Point bei der Erstinbetriebnahme heißt jetzt „MES-XXXX“ statt „MES-Synth“, mit den letzten 4 Hex-Stellen der MAC-Adresse (z. B. „MES-129C“, dieselbe Kennung wie im Swarm-Namen „mes-129c“). So lassen sich mehrere Geräte gleichzeitig in Betrieb nehmen. Passwort unverändert `synth1234`.
- **Eigene mDNS-Adresse je Gerät:** Jedes Gerät meldet sich als `http://mes-xxxx.local` (z. B. `http://mes-129c.local`) und unter diesem Namen auch beim Router (DHCP). Bisher hießen alle Geräte `mes.local`, bei mehreren Geräten im Netz hat der mDNS-Dienst dann eines in `mes-2.local` o. Ä. umbenannt. `http://mes.local` bleibt als Kurzname erhalten, ist aber nur mit einem Gerät im Netz eindeutig. Der Einstellungsdialog (⚙) zeigt beide Adressen.
- **menuconfig:** Neue Schalter „Gerätekennung an den Access-Point-Namen hängen“ und „Zusätzlich unter http://<hostname>.local antworten“ (beide an). Standard-Name des Access Points jetzt `MES`.

## 0.16.0 – 14.12.2026
- **Weboberfläche:** Die Effekte (Drive & Chorus, Delay, Hall) und Master (Velocity, Pitchbend-Bereich, Lautstärke) haben einen eigenen Reiter „Effekte“ neben Synth, Arpeggiator & Spielhilfen und Sequencer, wie diese auch als eigenes Fenster (↗). Die Synth-Seite zeigt nur noch das Bedienfeld der Engine. Direktaufruf: `http://mes.local/#fx`.

## 0.15.2 – 14.12.2026
- **Weboberfläche:** Der Einstellungen-Dialog (⚙) hat jetzt unten einen Schließen-Knopf wie die anderen Fenster.

## 0.15.1 – 14.12.2026
- **Weboberfläche:** Engine- und Preset-Listen blieben mit 0.15.0 leer. Ursache war sehr wahrscheinlich zu wenig zusammenhängender interner Speicher für die Statusantwort (`/api/state`, 32 KB), seit MES-Swarm Empfangspuffer und Task dazukamen. Große Antwortpuffer des Webservers und der Empfangspuffer von MES-Swarm liegen jetzt im PSRAM; die Oberfläche fragt den Status bei einem Fehler bis zu dreimal nach.

## 0.15.0 – 14.12.2026
- **MES-Swarm (ESP32-S3):** mehrere MES-Geräte im Verbund über ESP-NOW, ohne Router. Einstellungen unter ⚙ → MES-Swarm: Rolle (Automatisch, Leiter, Folger), Gruppe 1–16, Priorität. Protokoll: `docs/specs/swarm-protocol.de.md`.
  - **Gemeinsamer Takt:** Der Leiter gibt Tempo, Start/Stopp und Position des Sequencers vor (auch wenn er selbst der MIDI-Clock der DAW folgt). Folger gleichen ihre Uhr wie bei NTP ab und ziehen ihren Sequencer nach; steigt ein Gerät in einen laufenden Schwarm ein, setzt es beim richtigen Schritt ein. Fällt der Leiter aus, laufen die Folger mit dem letzten Tempo weiter.
  - **Noten verteilen:** Live-Noten (USB-MIDI, Klaviatur der Weboberfläche) gehen beim Leiter reihum an das Gerät mit den wenigsten klingenden Noten, als Layer an alle oder als Split nach Tonlage.
  - **Fernsteuerung:** Auf Wunsch sendet der Leiter Preset, Pattern und alle Reglerstände an die Folger (nur bei gleicher Firmware-Haupt- und Nebenversion).
  - Kopfzeile zeigt Rolle und Anzahl der Geräte; Liste aller Geräte mit Firmware, Rolle, Engine und freien Stimmen.
- **Sequencer:** zählt seine Position in Ticks (24 pro Viertel) und kann auf einen Tick springen; Grundlage für MES-Swarm, das bisherige Verhalten bleibt gleich (Sequencer-Demo bitgenau unverändert).
- **PC-Test** `test/swarm_test.c`: Pakete, Zeitabgleich, Leiterwahl, Notenverteilung und Taktfolge mit dem echten Sequencer (Abweichung höchstens 1 ms bei 1,7 ms Fehler im Zeitabgleich).
- MES pro (ESP32-P4): MES-Swarm ist dort noch aus, bis ESP-NOW über den ESP32-C6 geprüft ist.

## 0.14.1 – 09.12.2026
- **Weboberfläche:** das Logo in der Kopfzeile hat jetzt einen schwarzen Hintergrund (weiße Balken, unterster Balken orange), im hellen wie im dunklen Modus; ein Klick darauf öffnet die Webseite https://www.doeklong.de/ in einem neuen Fenster.

## 0.14.0 – 09.12.2026
- **Neues Label DoeKlong:** das Logo (abgerundetes Quadrat mit vier gestaffelten Balken, der unterste orange, dazu die Wortmarke) ersetzt FUlabs überall. Quelle: `case/doeklong_logo.scad`; SVG-Dateien `docs/doeklong-logo.svg` (heller Grund) und `docs/doeklong-logo-dark.svg` (dunkler Grund), erzeugt mit `tools/gen_logo.py`.
- **Startbild auf dem Gerätedisplay:** Logo, „DoeKlong“, „MES · Multi-Engine Synth“ und die Firmware-Version für 1,5 s nach dem Einschalten.
- **Weboberfläche:** Logo neben „MES“ in der Kopfzeile und als Symbol im Browser-Tab.
- **Mini-Gehäuse dreifarbig:** Gehäuse schwarz, Schrift und Logo-Quadrat weiß, unterster Balken orange als 0,6 mm tiefe Einlagen im Deckel; je Farbe eine STL (`MES-mini-all-black/-white/-orange.stl`, Einzelteile `MES-mini-base.stl`, `MES-mini-lid-black/-white/-orange.stl`) für Drucker mit mehreren Filamenten. `MES-mini-lid.stl` und `MES-mini-all.stl` entfallen.
- **Großes Gehäuse:** DoeKlong-Logo als Gravur auf der Deckplatte; STL-Dateien neu gerendert.

## 0.13.0 – 07.12.2026
- **Gerätedisplay besser lesbar:** schwarzer Grund mit weißer, fetter Schrift, kräftigere Wertebalken; beim Drehen erscheint eine Großansicht mit dem Wert in 44-px-Schrift, dickem Balken und allen 8 Reglern als Säulen (2,5 s). Meldungen in großer Schrift. Neue Einstellung „Display-Farben umkehren“ in der Weboberfläche (Arpeggiator & Spielhilfen), falls ein Modul dunkle Schrift auf hellem Grund zeigt.
- **Mini-Gehäuse** nur für den DevKitC (31 × 69 × 19 mm, Schiebedeckel); FUlabs-Logo als Gravur auf beiden Gehäusen.
- **3D-Druck-Gehäuse:** parametrisches flaches Gehäuse 156 × 94 × 36 mm (`case/mes_case.scad`, wahlweise geneigt) mit fertigen STL-Dateien in
  `case/stl/` (Unterteil, Deckplatte, Halteleisten, alle Teile auf einer Platte; Display, 8Encoder und USB seitlich links); die STL-Dateien rendert GitHub automatisch.

## 0.12.0 – 04.12.2026
- **Neue Engine 14: Modular.** Ein kleines Modularsystem mit 8 Modulplätzen. Jeder Platz hat einen Modultyp, zwei
  Eingänge und drei Regler.
  - Modultypen: VCO (Sinus/Dreieck/Säge/Rechteck, überblendbar, FM), Rauschen, Tief-, Hoch- und Bandpass, VCA, ADSR,
    LFO (6 Formen), Mixer, Sample & Hold, Slew, Quantizer (8 Tonleitern), Wavefolder, Comb/Karplus-Strong, Ringmod,
    Clock-Teiler, Abschwächer.
  - Eingänge kommen von jedem Modul (auch von späteren, Rückkopplung ist möglich) oder von Note, Gate, Velocity,
    Modwheel, einem Zufallswert je Anschlag und einem Sechzehntel-Takt im Tempo von Sequencer bzw. MIDI-Clock.
  - Patches sind normale Presets: Speichern, Exportieren, Teilen, MIDI-Learn, Arpeggiator und Layer/Split
    funktionieren.
  - Die Stimmenzahl passt sich der Patch-Größe an (bis 6 Stimmen), damit große Patches das Gerät nicht überlasten.
- **Rack-Ansicht in der Weboberfläche:**
  - Modulkarten mit Typ- und Eingangswahl, Kabel zwischen den Buchsen.
  - Regler mit passenden Namen und Einheiten je Modultyp.
  - Anzeige der Last je Modul und der Stimmen für den Patch.
- **128 Werks-Patches** (16 von Hand, z. B. West Coast Fold, Karplus Pluck, Random Melody, Clock Arp, Ring Bell,
  dazu 112 erzeugte) und **128 passende Patterns**.
- Der Zufallsklang (🎲) behält bei der Modular-Engine die Verkabelung und ändert nur die Regler.
- **Aufbau der Weboberfläche:**
  - Die Engine wird in der Kopfzeile aus einer Liste gewählt (nicht mehr auf jeder Engine-Seite).
  - Synth, Arpeggiator & Spielhilfen und Sequencer sind eigene Ansichten mit Reitern.
  - ↗ öffnet die aktuelle Ansicht in einem eigenen Fenster (z. B. den Sequencer auf einem zweiten Bildschirm); alle
    Fenster bleiben synchron.
  - Die Tastatur bleibt in jeder Ansicht sichtbar.
- Bedienpanel: drei Seiten für die Modular-Regler.
- PC-Test `test/mod_test.c` prüft jeden Modultyp mit jeder Art von Eingang.

## 0.11.0 – 04.12.2026
**Musikalisch**
- **Sequencer mit 32 Schritten:** Länge 1–32. Das Raster zeigt Schritt 1–16 oder 17–32 und folgt dem Lauf.
- **Velocity, Wahrscheinlichkeit und Ratchets je Schritt:** drei neue Zeilen unter Accent/Tie.
  - Klicken schaltet weiter, das Mausrad stellt fein ein, ein Doppelklick setzt zurück.
  - Ratchets wiederholen den Schritt 2–4-mal.
  - Mit der Wahrscheinlichkeit spielt ein Schritt nur manchmal.
- **Pattern-Ketten:** „Danach“ wählt das nächste Pattern, „ד die Zahl der Durchläufe. Der Wechsel kommt genau am
  Ende des Durchlaufs. Mit „am Ende wechseln“ wird auch ein von Hand gewähltes Pattern vorgemerkt, während der
  Sequencer läuft.
- **Arpeggiator für alle Engines:**
  - Modi: Auf, Ab, Auf/Ab, Zufall, gespielte Reihenfolge, Akkord.
  - Raten 1/4 bis 1/32 mit Triolen, 1–4 Oktaven, Gate und Latch.
  - Folgt dem Sequencer-Tempo bzw. der MIDI-Clock und arpeggiert auch Akkorde aus dem Sequencer.
- **Layer und Split:** Ein zweiter Klang (beliebiges Preset einer anderen Engine) liegt darüber oder links vom
  Splitpunkt. Er hat eigene Oktave und eigenen Pegel und braucht etwa doppelt so viel Rechenzeit.
- **MIDI-Learn:** einschalten, Regler anklicken, am Controller einen Regler bewegen. Die Zuordnungen werden
  gespeichert und in der Karte „Spielhilfen“ aufgelistet; dort lassen sie sich löschen.
- **Noten als MIDI an den Rechner:** Noten von Sequencer und Arpeggiator gehen auf Wunsch per USB-MIDI an die DAW.
- Werks-Drum-Patterns: Hi-Hat-Dynamik, Ghost-Notes und Ratchets (Trap-Hats, Fills); einige Patterns sind
  32 Schritte lang und variieren im zweiten Takt.

**Bedienkomfort**
- **Preset-Browser** (☰): alle 1664 Presets mit Suche, Kategorien (Bass, Lead, Pad, Keys, Pluck, Glocken, Streicher
  & Bläser, Orgel, Akkorde, Drums, FX, Ambient …) und Favoriten (★, im Browser gespeichert).
- **Zufallsklang (🎲) und Variation (≈)** für die aktive Engine; Effekte und Master bleiben.
- Die deutschen Werksklang-Namen sind jetzt englisch (z. B. „Kirchenglocke“ → „Church Bell“, „Orgel“ → „Organ“).

**Absicherung beim Update über WLAN**
- **SHA-256-Prüfsumme:** GitHub veröffentlicht `SHA256SUMS.txt` (auch in `VERSION.txt`). Die Weboberfläche prüft
  Downloads damit, zeigt die Prüfsumme einer gewählten Datei an und vergleicht sie auf Wunsch mit einer eingefügten.
  Der Synth rechnet beim Empfang selbst SHA-256 und aktiviert die Firmware nur, wenn sie stimmt.
- Angenommen wird nur MES-Firmware für den ESP32-S3 mit eingebauter Prüfsumme; bei älteren Versionen kommt eine
  Warnung.
- Vor dem Update wird automatisch eine Komplettsicherung heruntergeladen (abschaltbar).
- **Probelauf mit automatischer Rückkehr:** Neue Firmware läuft zuerst auf Probe und wird nach 20 s stabilem Betrieb
  bestätigt; stürzt sie ab oder hängt, kehrt der Synth von selbst zur vorherigen zurück. Aktiv, nachdem 0.11 einmal
  per Kabel geflasht wurde (der Bootloader wird per WLAN nicht ersetzt).
- Das Update über WLAN ist auf der Hardware bestätigt.

## 0.10.2 – 04.12.2026
- Die Kurzanleitungen heißen jetzt `INSTALL.de.md` (Deutsch) und `INSTALL.md` (Englisch).
- **Firmware-Download auf GitHub unter Releases:** jeder Build legt ein Release `vX.Y.Z` mit
  `esp32-usb-synth-komplett.bin` (Kabel) und `esp32_usb_synth.bin` (Update über WLAN) und den Änderungen der Version an.

## 0.10.1 – 04.12.2026
- **Englisch ist jetzt die Standardsprache** der Weboberfläche; Deutsch lässt sich unter ⚙ Einstellungen →
  Language / Sprache wählen (die Wahl merkt sich der Browser).
- Die Dokumente sind jetzt standardmäßig englisch (`README.md`, `FEATURES.md`, `ROADMAP.md`, `CHANGELOG.md`,
  `QUICKSTART.md`, heute `INSTALL.md`); die deutschen Fassungen heißen `*.de.md`.
- `firmware/VERSION.txt` ist englisch.

## 0.10.0 – 04.12.2026
- **Patterns je Engine:** Jede Engine hat eine eigene Bank mit **128 Patterns** (1664 insgesamt), alle mit Werks-Patterns
  belegt, die zum Klang passen: Basslinien, Arpeggios, Akkorde, Flächen, Melodien, Ostinati, Drum-Grooves (Techno, House,
  Electro, Breakbeat, Hip-Hop, Trap, Disco, Garage, Dub, Minimal, Rock, Funk, Latin, Half-Time, Shuffle, Ambient),
  Orgel-Comping, Drones und generative Flächen, dazu experimentelle Patterns. Jedes bringt einen passenden Werksklang
  derselben Engine mit. Erzeugt von `tools/gen_patterns.py`; der PC-Test spielt alle 1664 Patterns und prüft auf hängende Töne.
- Die Pattern-Auswahl in Weboberfläche und Panel zeigt die Bank der aktiven Engine; Speichern legt in dieser Bank ab.
  Neuer Speicherbereich für Patterns: die bis zu 64 Patterns aus 0.9.0 und älter sind nicht mehr sichtbar.
  Die Komplettsicherung enthält nur noch selbst gespeicherte Patterns; ältere Sicherungen landen in der Bank von Poly VA.
- **Firmware-Update über WLAN (OTA):** unter ⚙ Einstellungen → Firmware-Update. „Nach Update suchen“ fragt bei GitHub
  nach der neuesten Version und spielt sie auf Wunsch direkt ein; alternativ eine Datei wählen (App- oder komplette
  Datei). Zwei App-Bereiche à 3 MB: Geht etwas schief, startet die bisherige Firmware. Presets, Patterns und WLAN
  bleiben erhalten. **Einmalig** muss diese Version per Kabel geflasht werden (neue Partitionstabelle).
- **Englische Oberfläche:** Sprachwahl unter ⚙ (voreingestellt nach Browsersprache); übersetzt werden alle Texte,
  Reglernamen, Schalter und Meldungen. Englische Dokumente: `README.md`, `FEATURES.md`, `ROADMAP.md`,
  `CHANGELOG.md`, `QUICKSTART.md` (heute `INSTALL.md`; Englisch ist seit 0.10.1 die Hauptsprache, die deutschen Fassungen heißen `*.de.md`).
- **Hörprobe** `docs/MES-demo-sounds.mp3` neu: je Engine vier Werks-Patterns mit ihrem Sound.
- Der Build legt zusätzlich `esp32_usb_synth.bin` (für das Update über WLAN) im Branch `firmware` ab.

## 0.9.0 – 03.12.2026
- **Neue Engine „Ambient“ (Nr. 13):** Drone-Flächen aus bis zu 6 verstimmten Oszillatoren je Ton (Klangfarbe stufenlos von
  Sinus bis Rauschband, Schichtung in Oktaven, Quinten oder Akkorden), langsame Zufallsbewegung von Tonhöhe, Teiltönen und
  Filter, Rauschtextur mit Knistern, Kammfilter, Shimmer, Attack/Release bis 30 s und Hold. **Generativ:** Solange eine
  Taste gehalten wird (oder Hold an ist), spielt die Engine selbst glockenartige Noten einer wählbaren Tonleiter rund um den
  gehaltenen Ton (Selten/Mittel/Dicht, Umfang, Ausklang, Helligkeit). Eigenes Bedienfeld, Panel-Seiten, MIDI-CCs.
- **Alle 128 Plätze je Engine mit Werksklängen belegt** (1664 insgesamt): Plätze 17–128 erzeugt `tools/gen_presets.py`
  aus Klangkategorien je Engine (Bass, Lead, Pad, Keys, Pluck, Brass, Effekte …), dazu je Engine ein Block
  **experimenteller Klänge** („Exp …“). Alle Klänge sind am PC geprüft (keine Übersteuerung, keine hängenden Töne) und in
  der Lautheit angeglichen.
- **Fehler behoben – Geräusche/Knackser:** Delay (alle Engines), Ensemble der String Machine, Rotor der Orgel und
  Saiten-Engine konnten durch einen Rundungsfehler einen Wert außerhalb ihres Puffers lesen. Das konnte zu Knacksen,
  Rauschen oder sich aufschaukelnden Tönen führen. Gefunden mit einer Speicherprüfung (AddressSanitizer), die jetzt über
  alle Klänge läuft; der PC-Test erkennt zusätzlich ungültige Werte im Ausgang.
- **Firmware-Version direkt in der Kopfzeile** der Weboberfläche (neben „MES“).
- MIDI Bank Select (CC 0) und Engine-Wahl (CC 3) jetzt 0–12.

## 0.8.1 – 03.12.2026
- **Auswertung des ersten Leistungsprotokolls:** Alle Engines laufen ohne Aussetzer; typische Last 30–55 %,
  Spitzen bis etwa 80 % bei den Poly-DCO-Flächen. Einzig Macro Osc kam kurz auf 96 % Last mit nur 0,2 ms Reserve.
- **Macro Osc, Modell Additiv:** Obertöne per Rekursion statt acht Tabellenzugriffen je Stimme und Sample (deutlich
  weniger Rechenzeit, gleicher Klang).
- **Aussetzer-Zähler korrigiert:** Beim Start eines Audio-Streams (z. B. wenn Windows oder die DAW den Eingang öffnet)
  ist der Puffer kurz leer; das zählte bisher fälschlich als Aussetzer und drückte die Reserve auf 0 ms.
- **Lastanzeige und Protokoll aufgeteilt:** zusätzlich „davon Engine %“ und „davon Effekte+Rest %“ (im Tooltip der
  Kopfzeile und als Spalten im Protokoll). Damit ist erkennbar, ob eine Engine oder die Effekte die Last erzeugen.
- **Protokoll zeichnet Reglerbewegungen auf** (z. B. „Regler Modell = Additiv“), damit Lastspitzen ohne gespeichertes
  Preset einem Klang zugeordnet werden können.

## 0.8.0 – 03.12.2026
- **Versionierung:** Versionsnummer in der Datei `VERSION`, sichtbar in der Weboberfläche (⚙ und Tooltip auf „MES“),
  in `/api/state` und im Startprotokoll. Dazu dieses Änderungsprotokoll, `FEATURES.de.md` und `ROADMAP.de.md`.
- **Leistungsprotokoll (optional):** Unter ⚙ Einstellungen → „Leistungsprotokoll“ zeichnet die Weboberfläche jede
  Sekunde CPU-Last, Spitze, Puffer-Reserve, Aussetzer, Stimmen, freien Speicher, Engine, Preset und Sequencer-Zustand
  auf, dazu Ereignisse wie Engine- und Preset-Wechsel. „Herunterladen (CSV)“ speichert die Datei
  `mes-protokoll-JJJJMMTT-HHMM.csv` (öffnet sich auch in Excel). Während der Aufzeichnung zeigt die Kopfzeile
  „● Protokoll“. Die Einstellung bleibt im Browser gespeichert.
- Das Gerät meldet jetzt zusätzlich freien internen Speicher (aktuell und Minimum) und die Laufzeit.

## 0.7.3 – 03.12.2026
- **Lastanzeige verständlicher:** „CPU x % · Reserve y ms“. Gelb ab 85 % Last oder unter 4 ms Reserve, rot erst bei
  100 % Last, unter 2 ms Reserve oder echten Aussetzern. Die Blockspitze steht im Tooltip (vorher wurde die Anzeige
  schon bei einzelnen langen Blöcken rot, obwohl nichts zu hören war).

## 0.7.2 – 03.12.2026
- **Kein Knacken mehr über USB:** Audio-Puffer von 8 auf 16 ms vergrößert (ca. 8 ms Vorrat, ca. 4 ms mehr Latenz),
  USB-Task mit höchster Priorität, Flash im QIO-Modus mit 80 MHz, Befehls-Cache 32 KB.
- **Neue Lastanzeige** in der Kopfzeile (CPU, Spitze, Aussetzer); Startprotokoll alle 2 s mit denselben Werten.

## 0.7.1 – 03.12.2026
- `LOSLEGEN.md` (heute `INSTALL.de.md`): Kurzanleitung für das ESP32-S3 DevKitC-1 N16R8 (Flashen, erster Start, WLAN, MIDI, Fehlersuche).
- Der Build legt die fertige Firmware zusätzlich im Branch `firmware` ab.

## 0.7.0 – 02.12.2026
- **Name „MES“ (Multi-Engine Synth):** USB-Gerät „MES“, WLAN „MES-Synth“, Adresse http://mes.local.
- **12 Engines:** zusätzlich Wavetable, Macro Osc, Saiten & Mallets, Orgel und Chiptune.
- **Preset-Bänke:** 12 Bänke × 128 Plätze, 16 Werksklänge je Engine (192 insgesamt), Pegel aller Werksklänge angeglichen.
- **Bänke-Dialog:** Bank als Datei exportieren/importieren, alles sichern/wiederherstellen.
- **MIDI:** Bank Select (CC 0) plus Program Change.
- NVS-Partition auf 1 MB vergrößert (beim ersten Flashen dieser Version gehen vorher gespeicherte Presets verloren).
- README: Gehäuse und Montage (Teko 363.8, Ausschnitte, Montage, Verkabelung).

## 0.6.0 – 01.12.2026
- Drei weitere Engines: FM 4-OP, Drums, String Machine.

## 0.5.0 – 01.12.2026
- Umschaltbare Engines: Poly VA, Mono 3-OSC, Acid Bass, Poly DCO, jede mit eigenem Web-Panel.

## 0.4.0 – 01.12.2026
- Bedienpanel: M5Stack 8Encoder (I2C) und 1,3"-Display ST7789 (SPI), automatisch erkannt.
- Gehäusekonzept als Tabelle (`docs/gehaeuse-konzept.xlsx`).

## 0.3.0 – 01.12.2026
- Effekte: Drive, Chorus (I / II / I+II), Hall (das Delay kam später dazu).

## 0.2.0 – 01.12.2026
- Step-Sequencer mit Beispiel-Patterns und MIDI-Clock-Sync, Werksklänge, 64 Preset- und 64 Pattern-Plätze.

## 0.1.0 – 01.12.2026
- Erste Version: Poly-VA-Synth auf dem ESP32-S3 mit USB-Audio (UAC2), USB-MIDI und Weboberfläche über WLAN.
- Build in der Cloud (GitHub Actions), Flashen im Browser ohne Installation.
