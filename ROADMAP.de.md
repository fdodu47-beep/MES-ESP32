# Roadmap – MES Multi-Engine Synth

**Deutsch** · [English](ROADMAP.md)

Stand: 04.12.2026 · aktuelle Version: 0.10.2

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

## Priorität 2 – Bedienung im Alltag

- [ ] **MIDI-Learn**
  Regler in der Oberfläche anklicken und einen Hardware-Regler bewegen, um ihn zuzuordnen.
- [ ] **Layer und Split**
  Zwei Engines gleichzeitig, übereinander oder auf Tastaturzonen verteilt (nur soweit die Rechenleistung reicht).

## Priorität 3 – Sequencer

- [ ] **Sequencer-Noten auch als MIDI an die DAW senden**
- [ ] **32 Schritte und Pattern-Ketten**

## Erledigt

- [x] Firmware-Update über WLAN mit Updateprüfung, Pattern-Bänke je Engine (128 Werks-Patterns), englische Oberfläche und Dokumente (0.10.0)

- [x] Werksklänge auf allen 128 Plätzen je Engine, experimentelle Klänge, Ambient-&-Drone-Engine mit generativem Teil, Versionsanzeige in der Kopfzeile (0.9.0)

- [x] FM-Engine (0.6.0), Glide/Slide für Acid-Lines (0.5.0), Arpeggio (Chiptune, 0.7.0)
- [x] 12 Engines, Preset-Bänke, Bank-Export/-Import, Komplettsicherung, Bank Select (0.7.0)
- [x] Kurzanleitung (heute `INSTALL.de.md`), Firmware im Branch `firmware` (0.7.1)
- [x] Versionierung, Änderungsprotokoll, Funktionsliste, Roadmap (0.8.0)
