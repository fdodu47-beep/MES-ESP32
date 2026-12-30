# Funktionen – MES Multi-Engine Synth

**Deutsch** · [English](FEATURES.md)

Stand: 15.12.2026 · Version 0.26.0

Synthesizer auf dem ESP32-S3 mit vierzehn umschaltbaren Klangerzeugungen, USB-Audio, USB-MIDI und Weboberfläche über WLAN.
Was sich wann geändert hat, steht im `CHANGELOG.de.md`; was noch geplant ist, in der `ROADMAP.de.md`. Technische Details
zu jeder Engine stehen im `README.de.md`.

## Klangerzeugung

| Funktion | Kurzbeschreibung |
|---|---|
| **14 Engines** | Poly VA, Mono 3-OSC, Acid Bass, Poly DCO, FM 4-OP, Drums, String Machine, Wavetable, Macro Osc, Saiten & Mallets, Orgel, Chiptune, Ambient, Modular. Umschalten in der Weboberfläche, am Panel, per MIDI-CC 3 oder über ein Preset. |
| **Effekte** | Drive, Chorus (I / II / I+II), Stereo-Ping-Pong-Delay bis 0,75 s, Hall (Freeverb-Prinzip); gelten für alle Engines. Chorus, Delay und Hall lassen sich global ausschalten (für externe Effektgeräte); der Hall hat zusätzlich eine sparsame Stufe mit halber Rechenzeit. Die Effekte laufen auf dem zweiten Prozessorkern. |
| **Ambient & Drone** | Sich selbst bewegende Klangflächen (Drift, Filterbewegung, Textur, Kammfilter, Shimmer, Hold) und ein generativer Teil, der rund um den gehaltenen Ton eigene Noten einer Tonleiter spielt. |
| **Spielhilfen** | Velocity-Empfindlichkeit, Pitchbend-Bereich, Modwheel, Sustain-Pedal, Glide/Slide in den Mono-Engines, Arpeggio in Chiptune. Stimmenzahl wählbar (Alle/4/2/1); bei 1–2 Stimmen höhere Klangqualität in Poly VA, FM und Poly DCO. |
| **Modular-Engine** | 8 Modulplätze mit 17 Modultypen (VCO, Rauschen, Filter, VCA, ADSR, LFO, Mixer, S&H, Slew, Quantizer, Wavefolder, Comb/Karplus, Ringmod, Clock-Teiler, Abschwächer), in einer Rack-Ansicht mit Kabeln verbunden; die Stimmenzahl passt sich der Patch-Größe an; Patches sind Presets. |
| **Arpeggiator** | Für alle Engines: Auf, Ab, Auf/Ab, Zufall, gespielte Reihenfolge, Akkord; 1/4–1/32 mit Triolen, 1–4 Oktaven, Gate, Latch; folgt Sequencer-Tempo bzw. MIDI-Clock. |
| **Layer & Split** | Zweiter Klang aus einem beliebigen Preset einer anderen Engine, übereinander oder unterhalb eines Splitpunkts, mit eigener Oktave und eigenem Pegel. |

## Presets und Patterns

| Funktion | Kurzbeschreibung |
|---|---|
| **Preset-Bänke** | Je Engine eine Bank mit 128 Plätzen (1792 insgesamt), alle mit Werksklängen belegt, darunter je Engine experimentelle Klänge („Exp …“); lautheitsausgeglichen; englische Namen. |
| **Preset-Browser** | Alle Presets mit Suche, Kategorien und Favoriten; Zufallsklang und Variation für die aktive Engine. |
| **Bänke-Dialog** | Bank als Datei exportieren und importieren, Komplettsicherung aller Bänke und Patterns, Wiederherstellen. |
| **Step-Sequencer** | Bis 32 Schritte, Akkorde, Accent, Tie/Slide, Velocity, Wahrscheinlichkeit und Ratchets je Schritt, Swing, Gate, Länge, Drum-Ansicht, Pattern-Ketten mit Wiederholungen, Patternwechsel am Ende des Durchlaufs, folgt der MIDI-Clock der DAW. |
| **Pattern-Bänke** | Je Engine 128 eigene Patterns (1792 insgesamt), alle mit Werks-Patterns belegt, die zur Engine passen, jeweils mit passendem Werksklang; eigene Patterns überschreiben den Platz. |

## Anschlüsse und Bedienung

| Funktion | Kurzbeschreibung |
|---|---|
| **USB-Audio** | Soundkarte nach UAC2 (48 kHz, 16 Bit, Stereo), erscheint als Aufnahmequelle „MES“; ohne Treiber unter Windows, macOS und Linux. |
| **USB-MIDI** | Noten, Velocity, Pitchbend, Modwheel, Sustain, CCs für alle Regler, MIDI-Learn, Bank Select (CC 0) + Program Change, MIDI-Clock/Start/Stop; Noten von Sequencer und Arpeggiator auf Wunsch an den Rechner. |
| **Weboberfläche** | Über WLAN (eigener Access Point „MES-XXXX“ oder Heimnetz, http://mes-xxxx.local bzw. http://mes.local; XXXX = Gerätekennung aus der MAC-Adresse): eigenes Bedienfeld je Engine, Engine- und Presetwahl in der Kopfzeile, eigene Ansichten für Synth, Effekte, Arpeggiator & Spielhilfen und Sequencer (jede auch in einem eigenen Fenster), Presets, Sequencer, Klaviatur auch per Computertastatur. Englisch (Standard) oder Deutsch (⚙ → Language / Sprache). |
| **Firmware-Update über WLAN** | Updateprüfung bei GitHub und Einspielen direkt aus der Weboberfläche oder aus einer Datei; zwei App-Bereiche, bei Fehlern läuft die bisherige Firmware weiter; SHA-256-Prüfung, nur MES-Firmware für den jeweiligen Chip (ESP32-S3 bzw. ESP32-P4), automatische Sicherung vorab, Probelauf mit automatischer Rückkehr; Presets, Patterns und WLAN bleiben. |
| **Bedienpanel (optional)** | M5Stack 8Encoder und 1,3"-Display ST7789, werden beim Start automatisch erkannt. Kontrastreiche Anzeige mit Großansicht des gedrehten Reglers; Farben in der Weboberfläche umkehrbar, Anzeige um 180° drehbar. Startbild mit DoeKlong-Logo und Firmware-Version. |
| **MES-Swarm** | Mehrere MES-Geräte per Funk (ESP-NOW ohne Router oder UDP im gemeinsamen WLAN) im gemeinsamen Takt: Leiter gibt Tempo, Start/Stopp und Position vor, verteilt Live-Noten (reihum, Layer, Split) und steuert auf Wunsch Preset, Pattern und Regler der Folger. MES mini (ESP-NOW und UDP) und MES pro (UDP, ab 0.26.0). |
| **Schwarm-Musik** | Geräte im Verbund antworten mit eigener Stimme auf die Noten der anderen: Echo, Harmonie, Gegenstimme oder Rhythmus, mit Wahrscheinlichkeit, Verzögerung, Oktavlage und Antwortketten, in gemeinsamer Tonart vom Leiter und im Raster des Schwarm-Takts. |
| **Demo-Songs** | ⚙ Einstellungen → Demo: vier Stücke (Berliner Schule, Progressive Goa, Electro-Dub, Ambient, je etwa 2½–3 Minuten), die der Synth live mit seinen eigenen Engines spielt, mit Split, Klangwechseln und Reglerfahrten. Die Ausgabe lässt sich über WLAN aufnehmen und als WAV oder komprimiert (Opus/AAC) herunterladen; wahlweise im Browser mithören. |
| **Vorschau ohne Gerät** | `docs/webinterface-vorschau.html` spielt die echte Klangerzeugung im Browser (WebAssembly). |

## Diagnose

| Funktion | Kurzbeschreibung |
|---|---|
| **Lastanzeige** | Kopfzeile: CPU-Last, Puffer-Reserve, Aussetzer; Tooltip mit Anteil Engine, Chorus, Delay, Hall und Rest sowie längstem Block. |
| **Leistungsprotokoll** | Optional unter ⚙ Einstellungen: jede Sekunde ein Eintrag mit Last (aufgeteilt in Engine, Chorus, Delay, Hall und Rest), Reserve, Stimmen, Speicher, Engine, Preset und Sequencer, plus Ereignisse wie Preset-Wechsel und Reglerbewegungen; Download als CSV. Ein automatischer Leistungstest (ca. 7 Minuten) spielt Leerlauf, zwei Klänge je Engine und den Sequencer selbst durch und lädt das Protokoll herunter. |
| **Startprotokoll** | Über die COM-Buchse (115200 Baud): Version, Status, Last und Aussetzer alle 2 s. |
| **Versionsanzeige** | Firmware-Version direkt in der Kopfzeile neben „MES“, Build-Zeit im Tooltip und unter ⚙ Einstellungen. |

## Bau und Installation

| Funktion | Kurzbeschreibung |
|---|---|
| **Build in der Cloud** | GitHub Actions baut Firmware, PC-Tests und Web-Vorschau; die fertige Firmware liegt im Branch `firmware`. |
| **Flashen im Browser** | Eine Datei an Adresse 0x0, ohne Installation (Chrome/Edge); Anleitung in `INSTALL.de.md`; Download unter Releases. Danach Updates über WLAN. |
| **Hörprobe** | `docs/MES-demo-sounds.mp3`: je Engine vier Werks-Patterns mit ihrem Sound. |
| **Gehäuse** | Konzept für Teko 363.8 mit Ausschnitten, Montage und Verkabelung im README und in `docs/gehaeuse-konzept.xlsx`; 3D-Druck-Gehäuse mit STL-Dateien in `case/stl/` (parametrisch, `case/mes_case.scad`); Mini-Gehäuse nur für den DevKitC (`case/mes_mini.scad`) flaches Minimalgehäuse für den MES pro (`case/mes_pro.scad`) und Pult für den MES pro mit 8Encoder, MIDI- und Audiobuchsen (`case/mes_console.scad`), alle auch als 3MF mit schon zugeordneten Filamenten (`case/3mf/`); DoeKlong-Logo als Gravur. |
