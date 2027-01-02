# Roadmap – MES Multi-Engine Synth

**Deutsch** · [English](ROADMAP.md)

Stand: 30.12.2026 · aktuelle Version: 0.26.0

Geplante Funktionen, gruppiert nach Nutzen. Die Reihenfolge innerhalb der Prioritäten ist ein Vorschlag.
Erledigte Punkte werden abgehakt und mit der Version vermerkt, in der sie umgesetzt wurden.
Punkte in Priorität 2 und 3 sind Vorschläge.

## Priorität 1 – als Nächstes

- [ ] **Leistung auf der Hardware auswerten und optimieren**
  Mit dem Leistungsprotokoll (0.8.0) alle Engines und Werksklänge auf dem Board messen. Engines, die dauerhaft über
  85 % Last liegen oder die Reserve unter 4 ms drücken, gezielt sparsamer machen (Stimmenzahl, Filter, Hall).
  Erledigt: Knacken über USB behoben (0.7.2), Lastanzeige (0.7.2/0.7.3), Leistungsprotokoll (0.8.0), erstes Protokoll
  ausgewertet, Macro Osc „Additiv“ optimiert, Aufteilung Engine/Effekte (0.8.1), Grundlast gesenkt und Last nach Chorus, Delay
  und Hall aufgeteilt (0.18.0, Stufe 0 und 1), automatischer Leistungstest (0.20.0), Lastspitzen bei Modular/Engine-Wechsel
  beseitigt, Orgel schneller, Effekte abschaltbar, Hall „Sparsam“, Stimmenlimit mit Qualitätsstufe (0.21.0), Effekte auf dem zweiten Kern
  (0.22.0), Spartricks (0.24.0, Ansatz aus der Analyse eines fremden Ports, kein Code übernommen): Unhörbares wird nicht
  gerechnet (stumme Oszillatoren, Chorus mit Anteil 0), teure Steuergrößen nur bei Änderung, LFO-Modulation in Mono 3-OSC
  blockweise, Macro Osc im IRAM, auf dem P4 auch alle übrigen Engines (Kaltstart nach Engine-Wechsel entfällt; auf S3 und
  P4 gemessen: auf dem S3 brachte das zusätzliche IRAM kaum Gewinn). Als Nächstes: ggf. Stimmen einer Engine auf beide Kerne verteilen, dann
  Stufe 2 (schnelle exp2-Näherung für alle Engines, Poly DCO, Mono 3-OSC und FM).
- [ ] **Bedienpanel in Betrieb nehmen**
  8Encoder und Display anschließen und testen; offene Punkte: Schritte pro Rastung, Display-Drehung/Invertierung.
- [ ] **Gehäuse aufbauen** (Teko 363.8)
  Ausschnitte, Montage und Verkabelung nach README; danach Version 1.0.
- [x] **Demo-Songs** (0.23.0) – vier Songs in verschiedenen Genres, live vom Synth gespielt (⚙ Einstellungen → Demo), Ausgabe als WAV oder komprimiert herunterladbar.

## Neue Plattform – ESP32-P4 mit 4,3"-Touchdisplay (geplant)

- [ ] **Port auf das Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3** – der ESP32-S3 wird weiter unterstützt (eine Codebasis,
  zwei Firmware-Dateien).
  - Warum: zwei RISC-V-Kerne mit 400 MHz statt 240 MHz (Reserve für schwere Engines und die Modular-Engine),
    4,3"-IPS-Touchdisplay mit 480 × 800, 32 MB PSRAM, 32 MB Flash, USB 2.0 High-Speed, Audio-Codec (ES8311) und
    Mikrofone auf der Platine.
  - Geprüft: Eine der beiden USB-C-Buchsen hängt am USB-OTG-2.0-High-Speed-Anschluss des ESP32-P4, die andere ist
    USB-auf-UART zum Flashen. Der Device-Modus (USB-Audio/MIDI zum Rechner) muss noch auf dem Board bestätigt werden.
  - WLAN läuft über den Koprozessor ESP32-C6 (SDIO) – Weboberfläche und Update per WLAN müssen angepasst werden.
  - Neue Oberfläche am Gerät für den Touchscreen im Querformat: Engine-Bedienfeld, Modul-Rack mit Kabeln,
    Sequencer-Raster, Preset-Browser, Spielhilfen. Der 8Encoder lässt sich weiter über I²C anschließen
    (40-polige Stiftleiste, GPIO 7/8) für echte Drehregler.
  - Audio: Das Board hat nur einen Lautsprecheranschluss, keine Kopfhörer- oder Line-Buchse. Ein analoger Ausgang bleibt
    daher eine Erweiterung (DAC/Codec-Board); USB-Audio bleibt der Hauptausgang.
- [ ] **Hardware-Erweiterungen für die P4-Version neu bewerten**: separates SPI-Display und Codec-Board werden
  voraussichtlich nicht mehr gebraucht; MIDI, CV/Gate und Audio-Eingang kommen an freie Pins der 40-poligen Stiftleiste.

## Priorität 2 – nächstes großes Vorhaben

- [ ] **Modular-Engine – nächste Schritte**
  Abgeschottetes „Formel“-Modul für eigene DSP-Ausdrücke, weitere Modultypen (Delay, Hüllkurvenfolger, Sequencer-Modul), Kabel direkt im Rack ziehen.
- [ ] **Voice Character (analoge Streuung je Stimme)**
  Jede Stimme bekommt einen festen eigenen Versatz für Tonhöhe, Cutoff, Resonanz, Hüllkurve und Pegel, dazu eine
  langsame Drift. Ein globaler Regler „Charakter“ bestimmt die Stärke, ein Zufallsknopf würfelt neue Versätze.
  Akkorde und Flächen klingen breiter und weniger steril. Kostet kaum Rechenzeit, weil die Abweichungen nur beim
  Notenanschlag oder im langsamen Steuertakt berechnet werden, nicht pro Sample. Im Preset speicherbar, 0 % schaltet
  es ganz ab. Am meisten bringt es bei Poly VA, Poly DCO, String Machine und Wavetable. Spätere Idee: „Voice Aging“
  und feste Stimm-Persönlichkeiten.
- [ ] **Macro Osc – weitere Modelle**
  Neue Modelle wie Wave Terrain, Phase Distortion, Sprache, Partikel und Grain Cloud. Grundlage ist nur der
  Original-Quelltext des Makro-Oszillators unter MIT-Lizenz (kein Code aus GPL-Ports, sonst müsste die ganze Firmware
  unter GPL stehen). Braucht etwa 380 KB Flash für Wavetables; auf dem MES mini für diese Modelle eher 2–4 Stimmen.
  Ein größeres Vorhaben.
- [ ] **Audio-Eingang**
  1. USB-Audio-Eingang (der Synth meldet sich zusätzlich als Lautsprecher): DAW-Spuren durch die Effekte des Synths
     und eine Quelle „Audio In“ in der Modular-Engine, dazu ein Hüllkurvenfolger-Modul. Braucht eine Nachregelung
     der Taktraten zwischen Rechner und Synth.
  2. Analoger Ein- und Ausgang mit einem Codec-Board (WM8960 oder ES8388) statt getrennter DAC- und ADC-Module.
  3. Später: Vocoder (8–12 Bänder) und Sampler (Aufnahmen im PSRAM als Oszillator oder Granular-Quelle).
     Teil des Samplers: ein USB-Laufwerk-Modus, am Gerät oder in der Weboberfläche einschaltbar, in dem sich der MES
     am Rechner als Laufwerk meldet, um Samples (optional auch Patches und Firmware) draufzukopieren. Beginn auf dem
     MES pro mit dem microSD-Steckplatz (die Karte lässt sich notfalls direkt in den Rechner stecken); beim MES mini
     wären nur rund 9 MB Flash frei (geschätzt). Ein eigener Modus, weil Schreiben den Ton kurz aussetzen lassen kann
     und Rechner und MES nicht gleichzeitig schreiben dürfen; Audio und MIDI bleiben im Normalbetrieb unverändert.
     Braucht eine geänderte Speicheraufteilung, also einmal per Kabel flashen. Firmware-Update und Bank-Export/-Import
     gehen schon heute über WLAN.
- [ ] **MIDI-In/Out über UART1** (GPIO 17/18, 31 250 Baud), als 5-polige DIN-Buchse oder 3,5-mm-Klinke TRS Typ A –
  gleiche Schaltung, nur andere Buchse. Eingehende Noten wie USB-MIDI; ausgehend Sequencer- und Arp-Noten; optional
  Software-Thru. Hardware-Entwurf (Schaltplan, Streifenraster, Teileliste): [docs/MIDI.de.md](docs/MIDI.de.md).
- [ ] **CV/Gate (optional, für analoge Geräte und Eurorack)**
  - Einfache erste Stufe: Clock/Gate ein und aus (GPIO über Transistor bzw. Spannungsteiler), damit der Sequencer
    externen Geräten folgen oder sie antreiben kann.
  - Vollausbau als Zusatzplatine (Entwurf: [docs/CV-GATE.de.md](docs/CV-GATE.de.md)): 4 × CV-Ausgang mit MCP4728 und
    TL074 (CV 1/2 0–10 V für Tonhöhe 1 V/Oktave, CV 3/4 ±5 V), 4 × Gate-Ausgang (GPIO4–7), 2 × CV-Eingang ±10 V mit
    ADS1115, 2 × Gate-Eingang (GPIO15/16); Versorgung über USB mit DC/DC-Wandler oder Eurorack ±12 V; Aufbau auf
    Lochraster, einmaliger Abgleich mit Spindeltrimmern.
  - Firmware: CV/Gate als Quellen und Ziele in der Modular-Engine, Sequencer und Arpeggiator auf den CV/Gate-Ausgängen,
    externer Takt für den Sequencer.
  - 3,5-mm-Mono-Klinken (Eurorack-Standard), deutlich beschriftet, damit sie nicht mit TRS-MIDI-Buchsen verwechselt
    werden.
- [ ] **Hardware-Ausgänge (optional)**
  I2S-DAC (z. B. PCM5102A) für Line-/Kopfhörer-Ausgang zusätzlich zu USB, MIDI-DIN In/Out über UART,
  Bluetooth-LE-MIDI.

- [ ] **MES-Swarm: mehrere MES-Geräte im Verbund**
  Gemeinsamer Takt per ESP-NOW (ohne Router), ein Leiter verteilt Noten reihum, als Layer oder Split auf die anderen
  Geräte und steuert Presets, Parameter und Patterns fern. Kein Audio über Funk.
  Protokoll: [docs/specs/swarm-protocol.de.md](docs/specs/swarm-protocol.de.md).
  Erledigt: Umsetzung für den ESP32-S3 mit Einstellungen in der Weboberfläche (0.15.0); MES pro über UDP im
  gemeinsamen WLAN, weil esp_hosted kein ESP-NOW durchreicht (0.26.0).
  Als Nächstes: Taktabweichung mit zwei Geräten messen (Aufnahme beider USB-Ausgänge), auch MES mini mit MES pro,
  Status auf den Displays, Split-Bereiche einstellbar.
- [ ] **Schwarm-Musik: Geräte antworten einander** (Idee aus dem Brainstorming)
  Mehrere MES-Geräte finden sich per Funk ohne Router. Jedes spielt eine eigene Stimme, hört die Noten der anderen
  und antwortet mit Intervallen und Rhythmen, sodass ein generatives Zusammenspiel entsteht.
  Baut auf MES-Swarm auf (Funk, gemeinsamer Takt, Gruppen sind vorhanden). Neu wären:
  - ein Pakettyp, mit dem jedes Gerät seine gespielten Noten meldet (nicht nur der Leiter);
  - gemeinsame Tonart und Skala, vorgegeben vom Leiter;
  - je Gerät eine Antwort-Logik: Intervall zur gehörten Note (Terz, Quinte, Oktave … innerhalb der Skala),
    Verzögerung in Schritten (Echo, Kanon, Gegenrhythmus), Antwortwahrscheinlichkeit, Dichte und Pausen, damit der
    Schwarm nicht ins Dauerfeuer gerät;
  - Bedienung in der Weboberfläche (Charakter je Gerät, z. B. „Echo“, „Harmonie“, „Gegenstimme“) und ein Startimpuls
    vom Leiter oder von einer gespielten Note.
  Erledigt: Antwortlogik mit Echo, Harmonie, Gegenstimme und Rhythmus, Wahrscheinlichkeit, Verzögerung, Oktavlage,
  Antwortketten bis zur dritten Generation, gemeinsame Tonart vom Leiter, Einstellungen in der Weboberfläche (0.19.0,
  ESP32-S3; ESP32-P4 ab 0.26.0).
  Als Nächstes: Startimpuls vom Leiter (generativer Keim ohne gespielte Note), Dichtegrenze je Takt, eigene Engine
  oder eigenes Preset für Antworten, Test mit drei Geräten.
- [ ] **MIDI über WLAN (Netzwerk-MIDI, RTP-MIDI)**
  Der MES meldet sich als Netzwerk-MIDI-Gerät: Noten, CC, Takt und SysEx über WLAN statt oder zusätzlich zum
  USB-Kabel. Bei manchen Betriebssystemen eingebaut, bei anderen mit einem kostenlosen RTP-MIDI-Treiber; Erkennung per
  mDNS. Die Datenmenge ist winzig, die Latenz meist wenige Millisekunden. Passt zu MES-Swarm (Geräte im selben Netz,
  auch mit Router oder beim MES pro, falls ESP-NOW dort nicht verfügbar ist). Optional, in der Weboberfläche abschaltbar.
- [ ] **Audio über WLAN (experimentell, abschaltbar, zum Testen)**
  Den Ausgang des Synths per WLAN zum Rechner übertragen, als Zusatz zu USB-Audio, kein Ersatz. Wegen der
  Schwankungen im WLAN sind 20–50 ms Puffer nötig – zu träge zum Live-Spielen, aber brauchbar zum Mithören oder
  Aufnehmen. Der Funk kostet Rechenzeit, die auf dem MES mini schon knapp ist (Gefahr erneuter Aussetzer); Fokus
  daher eher der MES pro. Erster Schritt: Latenz, Aussetzer und CPU-Last auf beiden Boards testen, dann entscheiden,
  ob es bleibt.
- [ ] **MES als Controller für VCV Rack**
  Stufe 1: Controller-Modus, 8 Encoder senden MIDI-CC 16–31 auf Kanal 16 (Zuordnung in VCV mit MIDI-Map).
  Stufe 2: Modul „MES Bridge“ im DoeKlong-VCV-Plugin mit SysEx-Rückmeldung fürs Display.
  Stufe 3: Pegel/Scope aus VCV auf dem Display. Protokoll: [docs/specs/sysex-protocol.de.md](docs/specs/sysex-protocol.de.md).
- [ ] **Engine-Pakete (`.mesx`) und gemeinsame DSP-Bibliothek**
  Engines als Daten (Graph aus Bausteinen), austauschbar zwischen MES-ESP32 und VCV; DSP-Bausteine aus dem Repo
  `doeklong-common` als Submodul. Spezifikation: [docs/specs/engine-package.de.md](docs/specs/engine-package.de.md).
- [ ] **Audio-Erweiterung MES pro**
  Line-Out (PCM5102A) und Line-In (PCM1808) am P4: [docs/AUDIO-EXTENSION.de.md](docs/AUDIO-EXTENSION.de.md).
- [ ] **MES Rack: Box mit steckbaren ESP32-Rechenkarten** (geringe Priorität, Konzept: [docs/RACK.de.md](docs/RACK.de.md))
  Hauptkarte mit USB, Weboberfläche, Sequencer und Mischpult, dazu Steckplätze für Rechenkarten (je Karte ganze Spuren,
  Stimmen oder ein Effekt, nie innerhalb einer Stimme) und Erweiterungskarten (MIDI, Audio, Regler, CV/Gate).
  Audio als I2S-TDM-Kette mit gemeinsamem Takt, Steuerung per SPI mit den Paketen von MES-Swarm. Vorgehen in Stufen,
  jede erst nach Freigabe:
  1. Stimmen zusätzlich auf Kern 0 des S3 verteilen und den MES pro mit dem Leistungstest messen.
  2. I2S-Treiber mit TDM (wird auch für die Audio-Erweiterung des MES pro gebraucht).
  3. Kabeltest mit zwei S3: Takt, Latenz unter 3 ms, 0 Aussetzer in einer Stunde, Notenversatz unter 1 Sample.
  4. Bei Erfolg: Spezifikation „Rack“ in doeklong-common, dann Backplane und Karten zeichnen.

## Hardware-Erweiterungen – Entwürfe

| Dokument | Inhalt |
|---|---|
| [docs/BASEBOARD.de.md](docs/BASEBOARD.de.md) | Prototyp-Basisboard für ESP32-S3 und ESP32-P4, an das alle Zusatzplatinen passen |
| [docs/MIDI.de.md](docs/MIDI.de.md) | MIDI In/Out als DIN oder TRS (3,3 V) |
| [docs/CV-GATE.de.md](docs/CV-GATE.de.md) | CV/Gate-Modul: 4 CV out, 4 Gate out, 2 CV in, 2 Gate in |
| [docs/AUDIO-EXTENSION.de.md](docs/AUDIO-EXTENSION.de.md) | Line-Out und Line-In für MES pro (ESP32-P4) |
| [docs/RACK.de.md](docs/RACK.de.md) | Konzept: Box mit steckbaren ESP32-Rechenkarten (geringe Priorität) |
| [docs/ESP32-P4.de.md](docs/ESP32-P4.de.md) | MES auf dem Waveshare ESP32-P4 4,3"-Touchboard (Flashen, Testen) |
| [docs/SHOPPING.de.md](docs/SHOPPING.de.md) | Einkaufsliste |

## Erledigt

- [x] Modular-Engine: 8 Modulplätze, 17 Modultypen, Rack-Ansicht mit Kabeln, mitwachsende Stimmenzahl, 128 Werks-Patches und Patterns (0.12.0)

- [x] Sequencer mit 32 Schritten, Velocity/Wahrscheinlichkeit/Ratchets je Schritt und Pattern-Ketten; Arpeggiator für alle Engines; Layer/Split; MIDI-Learn; Noten als MIDI an die DAW; Preset-Browser, Zufall/Variation; englische Werksklang-Namen; SHA-256-Prüfung, Probelauf und Rückkehr beim Update über WLAN (0.11.0)

- [x] Firmware-Update über WLAN mit Updateprüfung, Pattern-Bänke je Engine (128 Werks-Patterns), englische Oberfläche und Dokumente (0.10.0)

- [x] Werksklänge auf allen 128 Plätzen je Engine, experimentelle Klänge, Ambient-&-Drone-Engine mit generativem Teil, Versionsanzeige in der Kopfzeile (0.9.0)

- [x] FM-Engine (0.6.0), Glide/Slide für Acid-Lines (0.5.0), Arpeggio (Chiptune, 0.7.0)
- [x] 12 Engines, Preset-Bänke, Bank-Export/-Import, Komplettsicherung, Bank Select (0.7.0)
- [x] Kurzanleitung (heute `INSTALL.de.md`), Firmware im Branch `firmware` (0.7.1)
- [x] Versionierung, Änderungsprotokoll, Funktionsliste, Roadmap (0.8.0)
