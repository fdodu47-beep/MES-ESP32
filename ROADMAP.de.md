# Roadmap – MES Multi-Engine Synth

**Deutsch** · [English](ROADMAP.md)

Stand: 04.12.2026 · aktuelle Version: 0.12.0

Geplante Funktionen, gruppiert nach Nutzen. Die Reihenfolge innerhalb der Prioritäten ist ein Vorschlag.
Erledigte Punkte werden abgehakt und mit der Version vermerkt, in der sie umgesetzt wurden.
Punkte in Priorität 2 und 3 sind Vorschläge.

## Priorität 1 – als Nächstes

- [ ] **Leistung auf der Hardware auswerten und optimieren**
  Mit dem Leistungsprotokoll (0.8.0) alle Engines und Werksklänge auf dem Board messen. Engines, die dauerhaft über
  85 % Last liegen oder die Reserve unter 4 ms drücken, gezielt sparsamer machen (Stimmenzahl, Filter, Hall).
  Erledigt: Knacken über USB behoben (0.7.2), Lastanzeige (0.7.2/0.7.3), Leistungsprotokoll (0.8.0), erstes Protokoll
  ausgewertet, Macro Osc „Additiv“ optimiert, Aufteilung Engine/Effekte (0.8.1). Als Nächstes: Grundlast ohne Stimmen
  (rund 27 %) senken, dann Poly DCO, Mono 3-OSC und FM.
- [ ] **Bedienpanel in Betrieb nehmen**
  8Encoder und Display anschließen und testen; offene Punkte: Schritte pro Rastung, Display-Drehung/Invertierung.
- [ ] **Gehäuse aufbauen** (Teko 363.8)
  Ausschnitte, Montage und Verkabelung nach README; danach Version 1.0.

## Priorität 2 – nächstes großes Vorhaben

- [ ] **Modular-Engine – nächste Schritte**
  Abgeschottetes „Formel“-Modul für eigene DSP-Ausdrücke, weitere Modultypen (Delay, Hüllkurvenfolger, Sequencer-Modul), Kabel direkt im Rack ziehen.
- [ ] **Audio-Eingang**
  1. USB-Audio-Eingang (der Synth meldet sich zusätzlich als Lautsprecher): DAW-Spuren durch die Effekte des Synths
     und eine Quelle „Audio In“ in der Modular-Engine, dazu ein Hüllkurvenfolger-Modul. Braucht eine Nachregelung
     der Taktraten zwischen Rechner und Synth.
  2. Analoger Ein- und Ausgang mit einem Codec-Board (WM8960 oder ES8388) statt getrennter DAC- und ADC-Module.
  3. Später: Vocoder (8–12 Bänder) und Sampler (Aufnahmen im PSRAM als Oszillator oder Granular-Quelle).
- [ ] **MIDI-In/Out über UART1** (GPIO 17/18, 31 250 Baud), als 5-polige DIN-Buchse oder 3,5-mm-Klinke TRS Typ A –
  gleiche Schaltung, nur andere Buchse. Eingehende Noten wie USB-MIDI; ausgehend Sequencer- und Arp-Noten; optional
  Software-Thru.
- [ ] **CV/Gate (optional, für analoge Geräte und Eurorack)**
  - Einfache erste Stufe: Clock/Gate ein und aus (GPIO über Transistor bzw. Spannungsteiler), damit der Sequencer
    externen Geräten folgen oder sie antreiben kann.
  - Vollausbau: 2 × CV-Ausgang (Tonhöhe 1 V/Oktave, Modulation) mit DAC MCP4728 und Operationsverstärker, ±12 V über
    einen kleinen DC/DC-Wandler, einmaliger Abgleich; 2 × CV-Eingang mit ADC ADS1115 und Schutzschaltung (±10 V auf
    0–3,3 V).
  - Firmware: CV/Gate als Quellen und Ziele in der Modular-Engine, Sequencer und Arpeggiator auf den CV/Gate-Ausgängen,
    externer Takt für den Sequencer.
  - 3,5-mm-Mono-Klinken (Eurorack-Standard), deutlich beschriftet, damit sie nicht mit TRS-MIDI-Buchsen verwechselt
    werden.
- [ ] **Hardware-Ausgänge (optional)**
  I2S-DAC (z. B. PCM5102A) für Line-/Kopfhörer-Ausgang zusätzlich zu USB, MIDI-DIN In/Out über UART,
  Bluetooth-LE-MIDI.

## Erledigt

- [x] Modular-Engine: 8 Modulplätze, 17 Modultypen, Rack-Ansicht mit Kabeln, mitwachsende Stimmenzahl, 128 Werks-Patches und Patterns (0.12.0)

- [x] Sequencer mit 32 Schritten, Velocity/Wahrscheinlichkeit/Ratchets je Schritt und Pattern-Ketten; Arpeggiator für alle Engines; Layer/Split; MIDI-Learn; Noten als MIDI an die DAW; Preset-Browser, Zufall/Variation; englische Werksklang-Namen; SHA-256-Prüfung, Probelauf und Rückkehr beim Update über WLAN (0.11.0)

- [x] Firmware-Update über WLAN mit Updateprüfung, Pattern-Bänke je Engine (128 Werks-Patterns), englische Oberfläche und Dokumente (0.10.0)

- [x] Werksklänge auf allen 128 Plätzen je Engine, experimentelle Klänge, Ambient-&-Drone-Engine mit generativem Teil, Versionsanzeige in der Kopfzeile (0.9.0)

- [x] FM-Engine (0.6.0), Glide/Slide für Acid-Lines (0.5.0), Arpeggio (Chiptune, 0.7.0)
- [x] 12 Engines, Preset-Bänke, Bank-Export/-Import, Komplettsicherung, Bank Select (0.7.0)
- [x] Kurzanleitung (heute `INSTALL.de.md`), Firmware im Branch `firmware` (0.7.1)
- [x] Versionierung, Änderungsprotokoll, Funktionsliste, Roadmap (0.8.0)
