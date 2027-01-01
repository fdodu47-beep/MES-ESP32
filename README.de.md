# MES – Multi-Engine Synth (ESP32-S3)

<img src="docs/doeklong-logo.svg" alt="DoeKlong" width="220">

**Deutsch** · [English](README.md)

Version **0.26.0** (siehe `VERSION`) · Funktionen: `FEATURES.de.md` · Änderungen: `CHANGELOG.de.md` · Pläne: `ROADMAP.de.md` · Installation: `INSTALL.de.md` · Einkaufsliste: `docs/SHOPPING.de.md` · Firmware-Download: [Releases](https://github.com/fdodu47-beep/MES-ESP32/releases/latest) · Hörprobe: `docs/MES-demo-sounds.mp3` (je Engine 4 Werks-Patterns mit ihrem Sound, erzeugt mit `test/demo_sounds.c`) · Demo-Songs: ⚙ Einstellungen → Demo (siehe [Demo-Songs](#demo-songs))

**MES** ist ein Synthesizer mit **vierzehn umschaltbaren Klangerzeugungen** für den **ESP32-S3**:

- **Engines:** Poly VA, Mono 3-OSC (im Stil der klassischen Mono-Synths der 70er), Acid Bass (im Stil der Bass-Maschinen der 80er, mit Accent und Slide), Poly DCO (im Stil der Poly-Synths der frühen 80er), FM 4-OP, Drums (synthetisches Drumkit), String Machine, Wavetable, Macro Osc (8 Klangmodelle), Saiten & Mallets (Physical Modeling), Orgel (Zugriegel + Rotor), Chiptune, Ambient (Drone-Flächen mit generativen Noten).
- **Presets:** je Engine eine Bank mit **128 Plätzen**, alle 128 mit Werksklängen belegt (insgesamt 1792, je Engine auch experimentelle Klänge „Exp …“), lautheitsausgeglichen. Bänke als Datei exportieren/importieren, Komplettsicherung aller Bänke und Patterns, MIDI Bank Select. Die Engine gehört zum Preset und wechselt beim Laden mit.

- **Audio über USB:** Der Synth meldet sich als USB-Soundkarte (UAC2, 48 kHz, 16 Bit, Stereo) an und erscheint in der DAW als Aufnahmequelle „MES“.
- **MIDI über USB:** treiberloses USB-MIDI-Gerät (Noten, Velocity, Pitchbend, Modwheel, Sustain, CCs, Bank Select, Program Change).
- **Step-Sequencer im Gerät:** bis 32 Schritte, Akkorde, Accent und Tie (bei Mono-Engines = Slide), Velocity, Wahrscheinlichkeit und Ratchets je Schritt, Pattern-Ketten, Swing, synchron zur DAW per MIDI-Clock. **Je Engine 128 eigene Patterns**, alle mit Werks-Patterns belegt, die zum Klang der Engine passen (Basslinien, Arpeggios, Akkorde, Flächen, Melodien, Drum-Grooves, Drones …). Drum-Ansicht mit Instrumentnamen.
- **Modular-Engine:** bis zu 8 Module in der Weboberfläche mit Kabeln verbinden; Patches sind normale Presets (speichern, exportieren, teilen), 128 Werks-Patches.
- **Spielhilfen:** Arpeggiator für alle Engines, Layer/Split mit zweiter Engine, MIDI-Learn, Noten von Sequencer/Arpeggiator als MIDI an die DAW, Preset-Browser mit Kategorien und Favoriten, Zufallsklang und Variation.
- **Weboberfläche über WLAN:** pro Engine ein eigenes Bedienfeld, Preset- und Pattern-Bänke, Sequencer-Raster, Klaviatur, WLAN-Einstellungen, Lastanzeige und Leistungsprotokoll, **Englisch (Standard) oder Deutsch** (⚙ → Language / Sprache). Eine **Vorschau ohne Gerät** mit dem echten Klang gibt es als HTML-Datei (siehe unten).
- **Firmware-Update über WLAN:** neue Firmware direkt in der Weboberfläche einspielen, mit Updateprüfung bei GitHub. Presets, Patterns und WLAN bleiben erhalten.
- Kein Treiber nötig unter Windows 10/11, macOS und Linux.

Zielhardware: **ESP32-S3-DevKitC-1-N16R8** (Original von Espressif, z. B. bei Reichelt). Andere S3-Boards mit PSRAM gehen auch, siehe „Andere Boards“.

> **Status:** Die Firmware baut fehlerfrei in der Cloud (GitHub Actions, ESP-IDF 5.4, TinyUSB 0.21), die Klangerzeugung ist am PC getestet (`test/`). Auf dem ESP32-S3 DevKitC-1 N16R8 laufen USB-Audio, USB-MIDI und die Weboberfläche; Bedienpanel und Gehäuse sind noch nicht getestet.

---

## Klangerzeugung

Die Engine wählst du in der Weboberfläche, am Panel (Seite 5, Regler 7), per MIDI-CC 3 oder einfach über ein Preset. Effekte, Drive und Master gelten für alle Engines.

| Engine | Aufbau |
|---|---|
| **Poly VA** | 8 Stimmen, 2 Oszillatoren (Saw/Square mit PWM/Tri/Sine, PolyBLEP) + Rauschen, resonantes State-Variable-Filter (LP/BP/HP), 2× ADSR, LFO auf Tonhöhe und Cutoff |
| **Mono 3-OSC** | monophon (letzte Note hat Vorrang, Single Trigger), 3 Oszillatoren in Fußlagen 32'–2' mit je 6 Wellenformen, Osc 3 auch als LFO („Lo“), Mixer mit Rauschen (Drive = Übersteuerung des Mixers), nichtlineares 24-dB-Kaskadenfilter (2-fach überabgetastet, Emphasis bis zur Selbstoszillation), Filter- und Lautstärke-Kontur (ADS + Decay-Schalter), Keyboard Control 0/⅓/⅔/1, Glide (aus/immer/legato), Modulation aus Osc 3 und Rauschen auf Oszillatoren und/oder Filter, Modwheel = Mod-Anteil, leichter Oszillator-Drift |
| **Acid Bass** | monophon, Saw oder Square, resonantes Filter mit 3-Pol-Abgriff und Hochpass in der Rückkopplung, Env Mod, Decay, Accent (Velocity ≥ 110: lauter, kurzes Decay, Filter-„Wah“, das sich bei Accent-Folgen aufschaukelt), Slide (Legato-Noten gleiten, im Sequencer per Tie), Drive wirkt hier nach dem Filter |
| **FM 4-OP** | 8 Stimmen, 4 Operatoren mit Ratio + Fein, Pegel, Wellenform (Sine/Half/Abs/Quarter) und eigener ADSR, 8 Algorithmen (Grafik in der Oberfläche), Feedback auf Operator 4, Velocity → Modulatoren (Helligkeit), LFO auf Tonhöhe und Lautstärke |
| **Drums** | synthetisches Kit: Bassdrum (Tune, Decay, Punch, Klick), Snare (zwei Töne + Rauschen, Snappy), Clap, drei Toms, Hi-Hat zu/offen (offene wird abgewürgt), Becken (sechs unharmonische Rechtecke wie bei den Analog-Vorbildern), Rimshot, Cowbell. Noten wie General MIDI: 36 Bassdrum, 37 Rimshot, 38 Snare, 39 Clap, 41/45/48 Toms, 42 Hi-Hat zu, 46 offen, 49 Becken, 56 Cowbell |
| **String Machine** | 16 Stimmen, Register 16'/8'/4' (Strings = Sägezahn, Brass = Rechteck), gemeinsames Klangfilter, AR-Hüllkurve, Vibrato, Ensemble mit drei um 120° versetzten Verzögerungen, 4-stufiger Phaser mit Rückkopplung |
| **Wavetable** | 8 Stimmen, 4 Tabellen (Analog, Formant, Glas, Digital) mit je 16 Wellen, beim Start additiv erzeugt und bandbegrenzt, Position per Mod-Hüllkurve und LFO, Unisono-Verstimmung, Sub-Sinus, resonanter Tiefpass |
| **Macro Osc** | 6 Stimmen, 8 Klangmodelle (VA, Wavefolder, FM 2-OP, Formant/Vokale, Additiv, Akkord, Schwarm, Rauschfilter) mit Harmonics/Timbre/Morph, Lowpass-Gate (perkussiv oder gehalten), Hüllkurve und LFO auf Timbre/Morph. Angelehnt an moderne Makro-Oszillator-Module, eigener Code |
| **Saiten & Mallets** | 8 Stimmen, Physical Modeling: Saite (Karplus-Strong mit Anzupfpunkt und Steifigkeit), Marimba, Vibraphon, Glocke, Röhre (Modal-Synthese mit 6 Resonatoren), Härte, Position, Dämpfung, Tremolo |
| **Orgel** | 12 Stimmen, 9 Zugriegel (16' bis 1', je 0–8), Percussion 2nd/3rd (Single Trigger), Tastenklick, Drive als Übersteuerung, Rotor-Effekt mit Horn und Bass-Rotor (langsam/schnell mit Hochlaufzeit, Modwheel schaltet um) |
| **Chiptune** | 4 Stimmen, Puls (PWM), 4-Bit-Dreieck, Säge, Rauschen (LFSR), Puls+Dreieck, ADSR, Multimode-Filter, Arpeggio (auf, auf+ab), verzögertes Vibrato, Bitcrusher, Samplerate-Teiler |
| **Ambient** | 4 Drone-Stimmen mit je bis zu 6 verstimmten Oszillatoren (Sinus → Dreieck → Säge → Rauschband stufenlos), Schichtung (Oktave, Quinte, Dur, Moll, Sus), langsame Zufallsbewegung von Tonhöhe, Teiltönen und Filter, Rauschtextur mit Knistern, Kammfilter auf den tiefsten Ton, Shimmer (Oktave höher rückgekoppelt), Attack/Release bis 30 s, Hold. **Generativ:** solange eine Taste gehalten wird (oder Hold an ist), spielt die Engine selbst Noten einer Tonleiter (Dur, Moll, Pentatonik, Dorisch, Lydisch, Ganzton, Quinten) rund um den gehaltenen Ton |
| **Modular** | Bis 6 Stimmen (weniger bei großen Patches). 8 Modulplätze mit je Modultyp, zwei Eingängen und drei Reglern. Typen: VCO (Sinus/Dreieck/Säge/Rechteck, überblendbar, FM), Rauschen, Tief-/Hoch-/Bandpass, VCA, ADSR, LFO (6 Formen), Mixer, Sample & Hold, Slew, Quantizer (8 Tonleitern), Wavefolder, Comb/Karplus-Strong, Ringmod, Clock-Teiler, Abschwächer. Eingänge: jedes Modul, Note, Gate, Velocity, Modwheel, Zufall je Anschlag, Sechzehntel-Takt. Patches sind Presets. |
| **Poly DCO** | 6 Stimmen, Sägezahn + Puls + Sub-Oszillator gleichzeitig, PWM aus LFO/Hüllkurve/manuell, Rauschen, Hochpass in 4 Stufen, 24-dB-Filter mit Hüllkurve (normal/invers), LFO und Keytracking, eine ADSR für Filter und VCA (VCA wahlweise Gate), Dreieck-LFO mit Einschwing-Verzögerung |

| Baustein | Details |
|---|---|
| Effekte | Kette: Chorus → Delay → Hall. Chorus im Stil der Poly-Synths der frühen 80er (Modi I, II, I+II, mono → stereo), Stereo-Ping-Pong-Delay (bis 0,75 s), Hall nach Freeverb-Prinzip (Raumgröße, Dämpfung, Anteil; braucht PSRAM) |
| Presets | **Je Engine eine Bank mit 128 Plätzen** (14 × 128 = 1792) im Flash, alle Plätze mit Werksklängen: 1–16 von Hand abgestimmt, 17–128 erzeugt `tools/gen_presets.py` aus Klangkategorien je Engine (dazu jeweils ein Block experimenteller Klänge „Exp …“). Gespeichert wird immer in die Bank der aktuellen Engine. Die Werksklänge sind lautheitsausgeglichen (`tools/normalize_presets.py`). |

Die Engine-Namen sind bewusst neutral gehalten; die Vorbilder sind eingetragene Marken ihrer Hersteller.

## Sequencer

| Eigenschaft | Details |
|---|---|
| Raster | bis 32 Schritte (zwei Seiten à 16) × 25 Töne (2 Oktaven ab frei wählbarem Grundton), mehrere Töne pro Schritt = Akkorde |
| Pro Schritt | Accent (Velocity 127 statt 92), Tie (gleicher Ton hält in den nächsten Schritt; ein anderer Ton wird angeschlagen, bevor der alte endet, Mono-Engines gleiten dann hinüber = Slide), Velocity (1–127), Wahrscheinlichkeit (%), Ratchet (2–4 Wiederholungen im Schritt) |
| Pattern | Tempo 40–240 BPM, Swing 0–50 %, Gate (Tonlänge), Länge 1–32 Schritte; Kette: nächstes Pattern und Zahl der Durchläufe; Patternwechsel am Ende des Durchlaufs |
| Speicher | **Je Engine eine Bank mit 128 Patterns** (14 × 128 = 1792). Die Pattern-Auswahl zeigt immer die Bank der aktiven Engine. Alle Plätze haben Werks-Patterns: zuerst die handgeschriebenen Beispiele unten, dann erzeugt von `tools/gen_patterns.py` passend zur Engine (z. B. Acid: Acid-Linien; Drums: Grooves von Techno bis Latin; Orgel: Comping; Ambient: Drones und generative Flächen; dazu je Engine einige experimentelle „Exp …“). Jedes Pattern bringt einen passenden Werksklang derselben Engine mit, der beim Laden auf Wunsch („mit Sound“) mitgeladen wird. Eigene Patterns überschreiben den Werks-Platz. |
| Sync | Folgt automatisch der MIDI-Clock der DAW (24 ppqn); MIDI Start/Stop/Continue steuern den Sequencer. Ohne Clock läuft er mit eigenem Tempo. |

Handgeschriebene Beispiel-Patterns (jeweils die ersten Plätze ihrer Engine-Bank):

| Pattern | Tempo | Sound |
|---|---|---|
| Acid Line | 126 | Acid Classic (Acid Bass) |
| Berlin Arp | 118 | Pluck |
| Techno Bass | 130 | Sub Bass |
| House Stabs | 124 | Chord Stab |
| Ambient Pad | 80 | Warm Pad |
| Trance Gate | 138 | Trance Saw |
| Synthpop Bass | 112 | Saw Bass |
| Melodie | 100 | Square Lead |
| Acid Slide | 132 | Squelch (Acid Bass) |
| Mono Lead | 110 | Classic Lead (Mono 3-OSC) |
| Funk Mono | 104 | Funk Bass (Mono 3-OSC) |
| DCO Stabs | 120 | Poly Brass (Poly DCO) |
| Techno 909 | 130 | Kit 909 (Drums) |
| Electro 808 | 112 | Kit 808 (Drums) |
| House Groove | 124 | Kit 909 (Drums) |
| FM Keys | 96 | E-Piano (FM 4-OP) |
| String Pad | 84 | Ensemble Strings (String Machine) |

Bedienung: Im Raster klicken oder ziehen setzt bzw. löscht Töne. Leertaste startet/stoppt. Für den Gleichlauf mit der DAW dort MIDI-Clock an „MES“ senden, dann startet der Sequencer mit der DAW im gleichen Tempo.

## Hardware

- ESP32-S3-DevKitC-1-N16R8 (zwei USB-C-Buchsen)
- USB-C-**Datenkabel**
- Sonst nichts: Die Status-LED (RGB) und die BOOT-Taste sitzen schon auf dem Board.

Die zwei Buchsen haben verschiedene Aufgaben:

| Buchse | Beschriftung | Aufgabe |
|---|---|---|
| UART | „UART“ / „COM“ | Flashen und Log-Ausgabe |
| USB | „USB“ | Audio + MIDI zum Rechner (nach dem Flashen) |

### Hardware-Erweiterungen (Entwürfe)

| Dokument | Inhalt |
|---|---|
| [docs/BASEBOARD.de.md](docs/BASEBOARD.de.md) | Prototyp-Basisboard für ESP32-S3 und ESP32-P4, an das alle Zusatzplatinen passen |
| [docs/MIDI.de.md](docs/MIDI.de.md) | MIDI In/Out als DIN oder TRS (3,3 V) |
| [docs/PROTOBOARD.de.md](docs/PROTOBOARD.de.md) | Lötplan 4 × 6 cm Lochraster: MIDI In/Out und Audio-Verteilung fürs Pult |
| [docs/CV-GATE.de.md](docs/CV-GATE.de.md) | CV/Gate-Modul: 4 CV out, 4 Gate out, 2 CV in, 2 Gate in |
| [docs/AUDIO-EXTENSION.de.md](docs/AUDIO-EXTENSION.de.md) | Line-Out und Line-In für MES pro (ESP32-P4) |
| [docs/RACK.de.md](docs/RACK.de.md) | Konzept: Box mit steckbaren ESP32-Rechenkarten (noch nicht geplant) |
| [docs/ESP32-P4.de.md](docs/ESP32-P4.de.md) | MES auf dem Waveshare ESP32-P4 4,3"-Touchboard (Flashen, Testen) |
| [docs/SHOPPING.de.md](docs/SHOPPING.de.md) | Einkaufsliste |

## Bedienpanel: 8 Drehregler + Display (optional)

Ohne Panel läuft alles wie gehabt über Web und MIDI. Angeschlossen wird:

| Teil | Anschluss am DevKitC |
|---|---|
| **M5Stack Unit 8Encoder** (I²C, Grove-Kabel) | Rot → **5V**, Schwarz → **GND**, Gelb (SDA) → **GPIO1**, Weiß (SCL) → **GPIO2** |
| **ST7789-Display** (z. B. Waveshare 1,3" 240×240) | VCC → **3V3**, GND → **GND**, DIN → **GPIO11**, CLK → **GPIO12**, CS → **GPIO10**, DC → **GPIO9**, RST → **GPIO14**, BL → **GPIO13** |

Die Firmware erkennt beim Start, was angeschlossen ist. Pins, Displaygröße (240×240 oder 240×320), Drehrichtung und Empfindlichkeit lassen sich in `menuconfig` unter „MES Multi-Engine Synth → Bedienpanel“ ändern.

**Bedienung**

| Aktion | Wirkung |
|---|---|
| Regler 1–8 drehen | Parameter der aktuellen Seite ändern (schnell drehen = größere Schritte) |
| Regler 1–5 drücken | Seite wählen. Seiten 1–3 gehören zur aktiven Engine (z. B. Poly VA: Oszillatoren, Filter, Amp & LFO; Mono 3-OSC: Oszillatoren, Mixer & Mod, Filter & Env), 4 Effekte, 5 Preset & Sequencer (mit Engine-Wahl auf Regler 7) |
| Regler 6 / 7 drücken | Preset zurück / vor |
| Regler 8 drücken | Sequencer Start/Stop |
| Kippschalter | Feineinstellung (10× feinere Schritte, Anzeige „FEIN“) |

Beim Drehen zeigt das Display 2,5 Sekunden lang eine Großansicht: Bezeichnung, Wert in großer Schrift, dicker Balken und darunter alle 8 Regler als Säulen. Zeigt das Display dunkle Schrift auf hellem Grund, in der Weboberfläche unter „Arpeggiator & Spielhilfen“ „Display-Farben umkehren“ anhaken. Steht das Bild auf dem Kopf, dort „Display um 180° drehen“ anhaken.

Auf Seite 5 wählen Regler 1/2 Preset und Pattern aus der Bank der aktiven Engine (wird nach kurzer Pause geladen), 3–5 Tempo, Swing, Gate. Die LEDs leuchten in der Farbe der Seite, der gedrehte Regler heller, beim laufenden Sequencer wandert ein Lichtpunkt mit. Alle Änderungen erscheinen sofort auch in der Weboberfläche.

**Falls etwas nicht passt:** Regler reagieren doppelt so schnell → „Zählschritte pro Rastung“ auf 2 stellen. Falsche Drehrichtung → „Drehrichtung umkehren“. Farben falsch → „Farben invertieren“ umschalten. Bild steht auf dem Kopf → „Anzeige um 180° drehen“.

## Presets, Bänke und Sicherung

- **Bänke:** Jede Engine hat ihre eigene Bank mit 128 Plätzen. Die Preset-Auswahl oben in der Weboberfläche zeigt immer die Bank der aktiven Engine; am Gerät blättert Regler 1 auf Seite 5 durch dieselbe Bank, die BOOT-Taste springt zum nächsten belegten Platz.
- **Speichern:** „Speichern“ legt den aktuellen Klang in der Bank seiner Engine ab. Ein Werksklang, den du überschreibst, kommt nach „Löschen“ des Platzes wieder zum Vorschein.
- **Bänke (Knopf „Bänke“):** Bank auswählen und als `.json`-Datei **exportieren** oder eine Bankdatei **importieren**. Die Werte stehen in der Datei mit Parameternamen, dadurch bleiben Bänke auch nach Firmware-Updates lesbar. Plätze mit gleicher Nummer werden beim Import überschrieben.
- **Komplettsicherung:** lädt alle 13 Preset-Bänke und alle selbst gespeicherten Patterns in eine Datei (`MES-Sicherung-<Datum>.json`); „Sicherung wiederherstellen“ spielt sie zurück. Empfohlen vor jedem Flashen per Kabel (das löscht den Speicher). Sicherungen bis 0.9.0 (64 Pattern-Plätze) landen beim Wiederherstellen in der Pattern-Bank von Poly VA.
- **Pattern-Bänke:** wie die Presets je Engine 128 Plätze; „Speichern“ im Sequencer legt das Pattern in der Bank der aktiven Engine ab.
- **Speicherplatz:** 1 MB Flash (NVS) für Presets, Patterns und WLAN-Daten.

## Gehäuse und Montage

Ein **Pultgehäuse** mit schräger Front ist für Synth, 8Encoder und Display ideal: Display und Regler sind im Sitzen gut zu sehen und zu bedienen. Eine Übersicht mit allen Maßen und Kosten steht auch in `docs/gehaeuse-konzept.xlsx`.

### Passende Fertiggehäuse (Teko, Serie PULT‑36 / PULT)

| Modell | Außenmaß (B × T × H hinten/vorn) | Eignung | Preis ca. |
|---|---|---|---|
| **Teko 363.8** | 216 × 130 × 77/46 mm, Frontplatte 1 mm Aluminium | **Empfehlung:** viel Platz für 8Encoder, Display und DevKitC, Reserve für spätere Taster oder Buchsen | 12–19 € |
| Teko 104.9 (Serie PULT) | 215 × 130 × 77/40 mm, schwarz | gleiche Größe, schwarz: passt optisch gut zu einem Synth | ca. 14 € |
| Teko 362.8 | 161 × 97 × 61/39 mm | kompakt, aber knapp: der 8Encoder (128 mm) füllt fast die ganze Breite | 7–8 € |

Bezugsquellen: Reichelt (Teko 362/363, am günstigsten, wenn du dort ohnehin bestellst), Conrad/Völkner, Bürklin (auch das schwarze 104.9), TME, SOS electronic.

Alternative: ein **3D-gedrucktes Pultgehäuse** von ca. 180 × 95 mm, vorne 32 mm und hinten 58 mm hoch, 12° Neigung. Drucken kannst du es selbst, über einen Makerspace oder einen Druckservice (JLC3DP, Craftcloud; ca. 10–25 €). Am edelsten wirkt eine Frontplatte als schwarze Leiterplatte mit weißem Aufdruck (z. B. JLCPCB).

### 3D-Druck-Gehäuse (STL)

Fertige Druckdateien liegen in `case/stl/`, das parametrische Modell in `case/mes_case.scad` (OpenSCAD). Ändert man
die Maße in der `.scad`-Datei, rendert GitHub die STL-Dateien automatisch neu (Workflow „Case STL“, ohne Firmware-Build), und
`tools/gen_3mf.py` baut daraus die mehrfarbige 3MF-Datei (Drucker-, Prozess- und Filamentwerte in `tools/bambu_p1s_petg.json`, erzeugt von `tools/gen_bambu_profile.py` aus den Systemprofilen).

| Datei | Teil | Druck |
|---|---|---|
| `MES-case-tray.stl` | Unterteil 156 × 94 mm, flach, Höhe mit Deckplatte 36 mm | aufrecht, ohne Stützen |
| `MES-case-panel.stl` | Deckplatte mit Display-Fenster und 8Encoder-Ausschnitt | mit der Sichtseite nach unten, ohne Stützen |
| `MES-case-holders.stl` | Halteleisten: 2 × 8Encoder, 1 × Display | flach |
| `MES-mini-all-black.stl` + `-white.stl` + `-orange.stl` (oder `MES-mini-base.stl` + `MES-mini-lid-black/-white/-orange.stl`) | **Mini-Gehäuse** 33,5 × 69,4 × 19 mm für ein ESP32-S3-Board mit 28 × 63,3 mm (ohne Display und Regler), Schiebedeckel ohne Schrauben, der einrastet (dünne federnde Zunge mit Rastnase und Griffkante); **dreifarbig:** Gehäuse schwarz, Schrift und Logo-Quadrat weiß, unterster Balken orange (0,6 mm tiefe Einlagen im Deckel) | Unterteil aufrecht, Deckel mit der Oberseite nach unten (schon so platziert), so werden die Einlagen sauber und die Rastnase braucht keine Stützen. Die drei Dateien eines Satzes **zusammen** laden, „als ein Objekt mit mehreren Teilen laden“ mit Ja beantworten und jedem Teil sein Filament zuweisen (AMS) |
| **`case/3mf/MES-mini-3colour.3mf`** | **Mini-Gehäuse, fertig fürs AMS:** komplettes Projekt für den P1S (Düse 0,4 mm, 0,20 mm Standard) mit denselben drei Teilen als ein Objekt und drei schon zugeordneten PETG-Filamenten (1 = schwarz, 2 = weiß, 3 = orange) | in Bambu Studio als Projekt öffnen, in der Objektliste prüfen, dass die Teile Filament 1, 2 und 3 haben, beim Senden die Filamente den AMS-Fächern zuordnen |
| `MES-pro-all-black.stl` + `-white.stl` + `-orange.stl` | **Pro-Gehäuse (flach, minimal)** 121,2 × 73,6 × 15,3 mm für das Waveshare-Board ESP32-P4 4,3": **eine steife Schale** mit 3-mm-Wänden und geschlossener Rückseite, das Glas liegt bündig im Rand (der Rand steht 0,3 mm vor). Das Board kommt von vorn hinein und wird mit 4 × M2,5 × 8 Senkkopf von hinten an die Gewindebolzen des Boards geschraubt. Öffnungen für beide USB-C-Buchsen, die TF-Karte, die 40-polige Stiftleiste (Flachkabel), die Mikrofone und Lüftungsschlitze; RESET, BOOT und POWER über drei kleine Drucktasten (eigene Teile, werden mit der Schale gedruckt). Beschriftung USB, UART, SD, RST, BOOT, PWR als Vertiefung in den Seitenwänden neben den Öffnungen; Logo und „MES pro“ weiß und orange auf der Rückseite | Rückseite aufs Druckbett (schon so platziert); keine Stützen nötig |
| **`case/3mf/MES-pro-3colour.3mf`** | **Pro-Gehäuse, fertig fürs AMS:** wie die Mini-3MF ein komplettes P1S-Projekt mit drei zugeordneten PETG-Filamenten | wie bei der Mini-3MF |
| `MES-console-tray.stl` + `MES-console-panel-black.stl` + `-white.stl` + `-orange.stl` (oder `case/3mf/MES-console-tray.3mf` + **`MES-console-panel-3colour.3mf`**) | **Pro-Pult, Version 7 – Entwurf, noch nicht drucken** (`case/mes_console.scad`; die Druckdateien enthalten noch Version 5): 186 × 132 mm, vorn 26 mm und hinten 53 mm hoch, für das Board ESP32-P4 4,3" **und den 8Encoder**. Variante „C“: schwebender Sockel, klare Kanten, orange Seitenwangen, graue Deckplatte mit dunklem Feld um Display und Knöpfe, Schattenfuge zwischen Deckplatte und Wanne, Vertiefungen für vier Gummifüße; die acht Knöpfe sitzen mittig unter dem Display. Das Display wird von oben eingesetzt: Das Glas liegt in einer Tasche auf einer Auflagekante, bündig mit der Deckplatte, und zwei Stege ziehen das Board von hinten herunter (Passungen nach einem gut passenden Referenzgehäuse). Display nach rechts verschoben, damit die beiden USB-C-Einbauverlängerungen (USB, UART) links neben dem Board Platz haben; Logo und Name im Streifen daneben. Die Deckplatte deckt den 8Encoder ab (Löcher für Knöpfe, LEDs und Schalter, Nummern 1–8 vertieft) und hält ihn mit zwei verschraubten Stegen wie das bestätigte Teststück. Rückwand: Fenster für die Anschlussplatte (`case/connector_plate.scad`, 140 mm breit: MIDI IN/OUT als 5-polige DIN-Buchsen, AUDIO IN/OUT, USB, UART, dritte USB-C-Buchse HOST für USB-Geräte wie ein DC-gekoppeltes CV-Interface, Ein/Aus-Schalter, weiß eingelegte Beschriftung, Ablage für die MIDI-Lochrasterplatine; die Platte hält mit zwei Laschenschrauben im Rahmen und zwei Schrauben von unten in ihre Ablage). Alles, was das Gehäuse vom IO-Modul wissen muss, steht fest in `case/io_interface.scad` (Fenster, Rahmen, Schraubenlagen, Platz hinter der Platte). So lässt sich das IO-Modul allein ändern und neu drucken, Wanne und Deckplatte bleiben, wie sie sind. Boden: vier Pfosten für das PCM1808-Modul. Abgerundete Kanten; alle Schrauben schneiden ihr Gewinde selbst (keine Einschmelzmuttern) | Wanne aufrecht auf dem Boden; Deckplatte mit der Oberseite nach unten (vier Farben) zusammen mit den Haltestegen; Seitenwangen mit der Außenseite nach unten |
| `MES-snap-test.stl` (oder `case/3mf/MES-snap-test.3mf`) | **Rast-Test** fürs Pult (`case/snap_test.scad`): ein Streifen Deckplatte, der den 8Encoder abdeckt, mit Löchern nur für die acht Knöpfe, die neun LEDs und den Feinschalter und mit eingravierten Nummern 1–8; zwei Zapfen greifen in die Löcher des Geräts am Grove-Ende, zwei Stege quer über die Rückseite werden mit 4 × M3 × 10 in Pfosten geschraubt, die Schrauben schneiden ihr Gewinde selbst (keine Einschmelzmuttern). Zum Einsetzen die Knöpfe abziehen und danach wieder aufstecken | alle Teile schon platziert; keine Stützen |
| `MES-case-all.stl` | alle Teile zusammen, fertig angeordnet (156 × 252 mm) | eine Druckplatte (A1/P1S/P2S), PETG/PLA |

Material PETG oder PLA (ASA mit geschlossenem Drucker), 0,2 mm Schicht, 3–4 Wandlinien, 15–20 % Füllung. Die
Gravur „MES“ und DoeKlong-Logo (0,6 mm tief) liegt auf der Druckbettseite; mit Farbwechsel nach 0,6 mm oder
nachträglich mit Farbe ausgelegt wird sie kontrastreich.

**Kleinteile:** 14 Gewindeeinsätze M3 (8 im Unterteil, 6 in der Deckplatte), 4 × M3 × 8 Senkkopf (Deckplatte),
4 × M3 × 6 (Lochraster), 6 × M3 × 8 (Halteleisten), etwas Moosgummi 1–2 mm, 4 Gummifüße.

**Aufbau:**
- **8Encoder** von unten in den Ausschnitt schieben (Führungsrippen an den Enden), Oberseite bündig. Die zwei
  Halteleisten quer darunter auf die vier Zapfen schrauben, dazwischen 1–2 mm Moosgummi (die Zapfen sind für eine
  22,7 mm hohe Einheit ausgelegt).
- **Display:** Das Modul liegt in einer Schiene und lässt sich längs verschieben, bis das Bild genau im Fenster sitzt.
  Dann die Halteleiste mit Moosgummi darüber schrauben.
- **Lochraster 76 × 28 mm** (aus einer 100 × 70-Platte) mit Buchsenleisten für den DevKitC: vier 3,2-mm-Löcher
  passend zu den Zapfen bohren (69 × 21 mm Abstand). Der DevKitC liegt quer, die USB-Buchsen zeigen zur Öffnung
  in der linken Seitenwand. Erst die Platte anschrauben, dann den DevKitC aufstecken.
- **Deckplatte** mit vier Senkkopfschrauben auf die Eckpfeiler schrauben.

Gravur: das DoeKlong-Logo (`case/doeklong_logo.scad`; dieselbe Form wie `docs/doeklong-logo.svg`, das `tools/gen_logo.py` daraus erzeugt) und „MES“. Beim Mini-Gehäuse sind Logo und „MES“ farbige Einlagen oben im Deckel (siehe Tabelle oben). Beim Mini-Gehäuse steht der DevKitC auf seinen Stiftleisten in zwei geschlitzten Schienen; der Deckel wird von der Antennenseite eingeschoben und rastet ein; zum Öffnen die kleine Griffkante am Deckelende mit dem Fingernagel anheben und den Deckel herausschieben. RESET und BOOT erreicht man mit einer Büroklammer durch die USB-Öffnung.

**Pro-Gehäuse (`case/mes_pro.scad`):** Zuerst die drei Tasten von innen in ihre Löcher in der oberen Wand stecken (der breite Fuß bleibt innen; sie sitzen stramm, ein Streifen Klebeband außen hält sie, während das Board hineinkommt). Dann das Board mit dem Glas nach oben in die Schale legen, die USB-C-Buchsen zur Seite mit den zwei Öffnungen, und von hinten mit vier M2,5 × 8-Senkkopfschrauben an seine Gewindebolzen schrauben; vier Abstandsstücke an der Rückwand (1,7 mm) geben den Bauteilen auf dem Board 5,5 mm Platz. Einen eigenen Rahmen gibt es nicht: Glas, Board und Schale sind ein fester Block. Die Werte sind an einem echten Board gemessen: Glasvorderseite bis Board-Rückseite 7,1 mm (`stack`), Bolzen 3,8 mm (`so_h`), Gewinde M2,5. Die 40-polige Stiftleiste steht etwa 3 mm aus der Öffnung in der Rückseite heraus.

**Pro-Pult Version 7 (Variante „C“) im Überblick:** [drehbares 3D-Modell](case/preview/MES-console-v7.stl) (GitHub zeigt die STL in 3D; eine Datei, ohne Farben)

![MES-pro-Pult, Version 7](case/preview/MES-console-v7.png)

**Pro-Pult (`case/mes_console.scad`, Version 7, Entwurf):** keine Einschmelzmuttern: Alle M3-Schrauben schneiden ihr Gewinde selbst in 2,6-mm-Kernlöcher. Den 8Encoder wie beim Teststück von unten einsetzen (Knöpfe abziehen, Zapfen in die beiden Löcher am Grove-Ende, zwei Stege mit 4 × M3 × 10). Das Display von oben in seine Tasche setzen, Glas oben, USB-C-Buchsen nach links; von unten die beiden langen Stege mit 4 × M3 × 8 an die vier Dome und mit 4 × M2,5 × 6 an die Gewindebolzen des Boards schrauben, das zieht das Glas auf die Auflagekante. Die beiden USB-C-Einbauverlängerungen ins Board stecken und ihre Flansche von innen an die Anschlussplatte schrauben (je 2 × M3 × 8 in Sacklöcher, hinten ist keine Schraube zu sehen; ebenso die dritte Verlängerung, HOST); die Anschlussplatte samt Platinen mit 2 × M3 × 6 in die Rückwand schrauben und das PCM1808-Modul mit 4 × M2 auf seine Bodenpfosten. Dann die Deckplatte auf die Wanne setzen und von unten durch die vier hohlen Säulen mit 4 × M3 × 8 festschrauben; oben ist keine Schraube zu sehen. Die beiden Seitenwangen vorher von innen mit je 2 × M3 × 8 anschrauben und vier Gummifüße (12,7 oder 10 mm) unten in die Vertiefungen kleben. Die Taster RESET/BOOT/POWER und der TF-Schlitz des Boards zeigen nach innen und sind von außen nicht erreichbar; das Board startet an USB-Strom von selbst.

Wer lieber ein Pult mit schräger Deckplatte möchte: in `case/mes_case.scad` `ang = 12` und `Hf = 32` setzen.

Die Bohrungen sind für M3-Gewindeeinsätze mit 4 mm Außendurchmesser ausgelegt (Bohrung 3,5 mm, 6,5 mm tief).
Bei anderen Einsätzen den Wert `ins_d` anpassen; vorher mit einem Probedruck testen.

Die 8Encoder-Einheit hat an den Enden je ca. 10 mm Platz für den Grove-Stecker.

### Maße der Bauteile

| Bauteil | Maß | Hinweis |
|---|---|---|
| M5Stack Unit 8Encoder | 128 × 24 × 23–25 mm | Ausschnitt ca. **129 × 25 mm**, die Einheit sitzt bündig in der Front |
| Display 1,3" ST7789 (Modul) | ca. 31 × 45 mm, sichtbare Fläche 240 × 240 px ≈ 23 × 23 mm | Fenster etwas größer als die sichtbare Fläche, Modul von innen |
| ESP32-S3-DevKitC-1 | ca. 63 × 26 mm, Höhe mit Stiftleisten ca. 15 mm | beide USB-C-Buchsen zur Rückwand |

Maße je nach Hersteller um 1–2 mm abweichend: **vor dem Sägen mit dem Messschieber nachmessen** und ca. 0,3 mm Spiel lassen.

### Aufteilung der Frontplatte (Teko 363)

```
 ┌──────────────────────────────────────────────────────┐  hinten (höher)
 │  ┌────────┐                                          │
 │  │Display │     ESP32 · SYNTH            ● Status    │
 │  │ 1,3"   │                                          │
 │  └────────┘                                          │
 │  ┌────────────────────────────────────────────────┐  │
 │  │ ◎   ◎   ◎   ◎   ◎   ◎   ◎   ◎   ▮  8Encoder     │  │
 │  └────────────────────────────────────────────────┘  │
 └──────────────────────────────────────────────────────┘  vorne (niedriger)
```

- 8Encoder unten, also nah an der Hand; das Display oben links, darüber oder daneben die Beschriftung.
- Die Regler 1–8 sind nummeriert wie die Display-Seiten (Druck auf Regler 1–5 wählt die Seite). Nummern oder Seitennamen über den Reglern aufkleben oder aufdrucken.

### Montage

1. **Ausschnitte in der Frontplatte:** Ecken des 8Encoder-Ausschnitts (129 × 25 mm) und des Display-Fensters anreißen und mit 6–8 mm vorbohren. Dann mit Laubsäge (Metallblatt) oder Nibbler ausschneiden und mit der Feile auf Maß bringen. Bei 1 mm Aluminium geht das gut von Hand. Kanten entgraten.
2. **8Encoder befestigen:** Die Einheit von unten in den Ausschnitt drücken, bis die Oberseite bündig ist. Von unten mit zwei kleinen Winkeln oder Abstandshaltern (M3) halten; zur Not mit Heißkleber an den Seiten fixieren. Die Regler und der Kippschalter ragen durch, die RGB-LEDs bleiben sichtbar.
3. **Display befestigen:** Das Modul von innen hinter das Fenster setzen und mit zwei M2-Schrauben und Abstandshaltern oder einem kleinen Klemmrahmen (3D-Druck) halten. Eine dünne Acrylscheibe davor schützt die Glasfläche.
4. **DevKitC einbauen:** Auf vier Abstandshaltern (M3, 5–8 mm) auf dem Boden des Unterteils hinten, die USB-C-Buchsen bündig zur Rückwand. Bei Teko-Gehäusen an die Innenrippen bzw. per Heißkleber auf einen Kunststoffträger.
5. **Rückwand:** Zwei Ausschnitte für USB-C (ca. 10 × 4,5 mm, mit Spiel für die Steckerhülle besser 12 × 7 mm): Buchse **„USB“** für Audio, MIDI und Strom, Buchse **„UART“** für Flashen und Log-Ausgabe. Dazu ein 2-mm-Loch über dem RESET-Taster (Büroklammer). BOOT wird zum Flashen im Browser normalerweise nicht gebraucht; wer möchte, setzt ein zweites Loch darüber.
6. **Status-LED:** Die RGB-LED des DevKitC sitzt innen. Entweder eine kleine Öffnung bzw. einen Lichtleiter von der LED zur Front oder eine zweite WS2812-LED an GPIO 48 (in der Firmware schon vorgesehen) direkt hinter ein Loch in der Front.
7. **Verkabelung** (Pinbelegung siehe „Bedienpanel“ oben): Das Grove-Kabel (20 cm) zum 8Encoder und die Dupont-Kabel zum Display locker innen führen, nicht über den DevKitC-Chip. Bei langen Display-Kabeln (> 15 cm) können Bildfehler auftreten; dann Kabel kürzen oder SPI-Takt senken.
8. **Belüftung und Füße:** Ein paar Schlitze oder Bohrungen im Boden genügen, der ESP32 wird nur handwarm. Vier Gummifüße unten, damit das Gehäuse beim Drehen nicht rutscht.

> Hinweis: Das Gehäuse muss nicht abgeschirmt sein. Bei einer Metallfrontplatte darf sie keine offenen Kontakte berühren; die Unterseite des DevKitC hat Lötstellen, daher die Abstandshalter.

## Demo-Songs

**⚙ Einstellungen → Demo** enthält vier Stücke, die der Synth live mit seinen eigenen Engines spielt. So bekommt man
einen Eindruck vom MES-Sound, ohne selbst zu spielen:

| Song | Genre | Klänge | Tempo | Länge |
|---|---|---|---|---|
| Night Circuit | Berlin School | Poly VA + String Machine + Mono 3-OSC | 120 BPM | 2:54 |
| Mandala | Progressive Goa | Poly VA + Drums | 138 BPM | 2:51 |
| Basalt Echo | Electro-Dub | Poly DCO + FM 4-OP + Drums | 116 BPM | 2:51 |
| Glass Garden | Ambient | Saiten & Mallets + String Machine | 72 BPM | 2:21 |

Jeder Song ist eine Liste von Abschnitten in `main/demo_songs.inc`: Szenen (Sound A aus einem Werksklang mit
Abweichungen, Sound B per Split, Effekte), Patterns je Spur in einer kompakten Schreibweise (Noten mit Dauer, Akkorde,
Arpeggien, Slides, Betonungen; Drum-Zeilen als Schrittraster) und Reglerfahrten. `main/demo.c` übersetzt das beim
Start in eine sortierte Ereignisliste und spielt sie im Audio-Task sampelgenau ab; die Regler in der Oberfläche
bewegen sich mit. Der Sequencer hält an, Effekte und volle Stimmenzahl sind während des Demos an. Danach sind voriger
Klang, Spielhilfen und Sound B wieder da.

**Aufnahme:** Mit „Ausgabe aufnehmen“ sammelt `main/rec.c` den Ausgang in einem Ringpuffer im PSRAM und schickt ihn in
Blöcken zu 2041 Frames als binäre WebSocket-Nachrichten an diesen Browser-Tab (verlustfrei 192 KB/s, mit „Sparsam
übertragen“ als IMA-ADPCM mit 48 KB/s). Am Ende bietet der Tab eine WAV-Datei und eine komprimierte Datei
(Opus/WebM über MediaRecorder, in Safari AAC/M4A) an. „Im Browser mithören“ spielt den Strom mit etwa einer Sekunde
Verzögerung mit, praktisch ohne USB-Audio-Verbindung. Ist das WLAN zu langsam, meldet die Anzeige die Länge der Lücken.

Der PC-Test `test/demo_test.c` spielt alle Songs wie im Gerät und prüft Länge, Noten, Pegel und das Wiederherstellen
des vorigen Klangs; mit einem Ordner als Argument schreibt er je Song eine WAV-Datei.

## MES-Swarm: mehrere Geräte im Verbund

Ab 0.15.0 spielen mehrere MES-Geräte zusammen. MES mini funken über ESP-NOW direkt miteinander, ein Router ist nicht
nötig. Ab 0.26.0 ist auch der MES pro dabei: Sein WLAN-Chip (ESP32-C6 über esp_hosted) kann kein ESP-NOW, deshalb nutzt
er UDP im gemeinsamen WLAN; MES mini senden auf beiden Wegen. Audio wird nicht übertragen: Jedes Gerät gibt seinen
Klang selbst aus.

1. Auf jedem Gerät **⚙ Einstellungen → MES-Swarm → Mit anderen MES-Geräten verbinden** einschalten und dieselbe
   **Gruppe** wählen.
2. Ein Gerät auf **Leiter** stellen (oder alle auf **Automatisch**: dann wird Leiter, wer die höchste Priorität hat).
3. Alle Geräte müssen auf demselben WLAN-Kanal funken: alle mit demselben Router verbinden oder alle im
   Access-Point-Modus lassen (Kanal 6). Mit einem MES pro: alle Geräte mit demselben Router verbinden oder den MES pro
   mit dem Access Point eines MES mini (`MES-XXXX`, Passwort `synth1234`). Die Geräteliste in den Einstellungen zeigt,
   über welchen Weg jedes Gerät zu hören ist.

Was der Schwarm macht:

- **Takt:** Start, Stopp, Tempo und Position des Sequencers kommen vom Leiter. Folgt der Leiter der MIDI-Clock der DAW,
  folgt der ganze Schwarm. Bei Folgern wird MIDI-Clock vom Rechner ignoriert.
- **Noten verteilen** (beim Leiter einstellen): *Reihum* gibt jede neue Note dem Gerät mit den wenigsten klingenden
  Noten (mehr Stimmen), *Layer* schickt jede Note an alle, *Split* teilt die Tastatur nach Tonlage auf die Geräte auf.
  Verteilt werden Live-Noten von USB-MIDI und von der Klaviatur der Weboberfläche; die Sequencer laufen auf jedem
  Gerät mit ihrem eigenen Pattern.
- **Fernsteuerung:** Mit „Als Leiter Klang, Preset und Pattern an die Folger senden“ übernehmen die Folger Preset,
  Pattern und alle Reglerstände des Leiters (nur bei gleicher Firmware-Version bis auf die letzte Stelle).
- **Schwarm-Musik** (ab 0.19.0, an jedem Gerät einstellen): Mit „Auf die Noten der anderen Geräte antworten“ spielt
  ein Gerät eine eigene Stimme zu dem, was die anderen spielen. *Charakter* wählt Echo, Harmonie, Gegenstimme oder
  Rhythmus; *Wahrscheinlichkeit* lässt Platz für Pausen, *Verzögerung* legt fest, wie viele Sechzehntel später die
  Antwort kommt, *Oktavlage* verschiebt sie um Oktaven, und *Antwortketten* erlaubt Antworten auf Antworten (bis zur
  dritten, jede leiser). *Tonart* und Skala gibt der Leiter für alle vor. Einfacher Einstieg: Der Leiter spielt ein
  sparsames Sequencer-Pattern, Folger 1 auf Harmonie mit Verzögerung 4, Folger 2 auf Echo eine Oktave tiefer mit
  Verzögerung 8.

Protokoll und Paketformat: [docs/specs/swarm-protocol.de.md](docs/specs/swarm-protocol.de.md).

## Firmware-Update über WLAN (OTA)

Ab Version 0.10.0 lässt sich neue Firmware ohne Kabelwechsel einspielen: **⚙ Einstellungen → Firmware-Update**.

- **Nach Update suchen** fragt bei GitHub die neueste Version ab (Branch `firmware`, Datei `VERSION.txt`) und lädt sie auf Wunsch herunter und spielt sie ein. Dafür braucht der Rechner Internet, im Access-Point-Modus des Synths geht das also nicht.
- **Datei wählen** nimmt eine heruntergeladene Firmware: `esp32_usb_synth.bin` (nur die App) oder `esp32-usb-synth-komplett.bin` (die Oberfläche schneidet die App selbst heraus). Vor dem Einspielen zeigt sie die Version der Datei.
- Die neue Firmware landet im zweiten App-Bereich (`partitions.csv`: `ota_0`/`ota_1` à 3 MB). Erst wenn sie vollständig und gültig ist, startet der Synth damit; sonst läuft die bisherige weiter. **Presets, Patterns und WLAN bleiben erhalten.**
- **Absicherungen (ab 0.11.0):**
  - SHA-256: Jeder Build veröffentlicht `SHA256SUMS.txt` (auch in `VERSION.txt` und im Release). Downloads von GitHub werden damit geprüft. Bei einer gewählten Datei zeigt die Oberfläche die Prüfsumme und vergleicht sie mit einer eingefügten. Der Synth rechnet beim Empfang selbst SHA-256 und aktiviert die Firmware nur, wenn sie zum Wert der Oberfläche passt.
  - Angenommen wird nur MES-Firmware für den jeweiligen Chip (ESP32-S3 bzw. ESP32-P4) mit eingebauter Prüfsumme; bei älteren Versionen kommt eine Warnung.
  - Vorher wird eine Komplettsicherung heruntergeladen (abschaltbar).
  - Neue Firmware läuft auf Probe und wird nach 20 s stabilem Betrieb bestätigt (Audio läuft, Webserver läuft, genug Speicher). Stürzt sie ab oder hängt, kehrt der Bootloader zur vorherigen zurück. Dafür braucht es den Bootloader ab 0.11.0, also 0.11 einmal per Kabel flashen.
- **Einmalig:** Die Version 0.10.0 selbst muss noch per Kabel geflasht werden (neue Partitionstabelle). Flashen per Kabel löscht immer den gesamten Speicher, also vorher „Bänke → Komplettsicherung herunterladen“ und danach wiederherstellen.

## Ohne Installation: Firmware aus der Cloud, Flashen im Browser

Kurzfassung für den Start: **`INSTALL.de.md`**. Die fertige Firmware jeder Version liegt unter **[Releases](https://github.com/fdodu47-beep/MES-ESP32/releases/latest)**, nach jedem Build außerdem im Branch **`firmware`**: `esp32-usb-synth-komplett.bin` (Kabel, Adresse 0x0) und `esp32_usb_synth.bin` (Update über WLAN).

Jeder Push baut die Firmware automatisch mit GitHub Actions (siehe `.github/workflows/build.yml`).

1. `esp32-usb-synth-komplett.bin` aus dem neuesten [Release](https://github.com/fdodu47-beep/MES-ESP32/releases/latest) herunterladen (oder aus dem Branch `firmware`).
2. Board in den **Download-Modus** bringen: **BOOT** gedrückt halten, kurz **RESET** drücken, **BOOT** loslassen. Dann die **USB**-Buchse (native USB) mit dem Rechner verbinden. So brauchst du keinen Treiber.
3. In **Chrome oder Edge** den offiziellen Espressif-Flasher öffnen: <https://espressif.github.io/esptool-js/>
4. Baudrate 921600, **Connect** klicken und den Port „USB JTAG/serial debug unit“ (oder ähnlich) wählen.
5. Unter **Flash Address** `0x0` eintragen, die Datei `esp32-usb-synth-komplett.bin` auswählen und **Program** klicken.
6. Nach „Leaving…“ einmal **RESET** drücken. Der Synth startet und meldet sich als Soundkarte und MIDI-Gerät an.

Spätere Updates gehen bequemer über WLAN (siehe oben). Per Kabel genauso vorgehen wie hier: Da die USB-Buchse im Betrieb dem Synth gehört, immer zuerst BOOT + RESET drücken.

Die Klangdemos jedes Builds (Engine und alle Sequencer-Patterns) gibt es als Artifact `klangdemo`.

## Bauen und Flashen (lokal, optional)

Voraussetzung: **ESP-IDF 5.3 oder neuer (5.x)**, siehe die [Installationsanleitung](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/get-started/).

```bash
cd MES-ESP32
idf.py set-target esp32s3
idf.py menuconfig          # optional: Menü "MES Multi-Engine Synth"
idf.py build
idf.py -p <UART-Port> flash monitor
```

Beim ersten `build` lädt der Komponenten-Manager TinyUSB, mDNS und led_strip automatisch herunter (`main/idf_component.yml`).

In `menuconfig` → „MES Multi-Engine Synth“ kannst du einstellen:
- WLAN-Name/-Passwort (optional, geht auch später in der Oberfläche)
- Name und Passwort des eigenen Access Points (Standard: `MES` + Gerätekennung, z. B. `MES-129C` / `synth1234`; die Kennung lässt sich abschalten)
- Hostname (Standard: `mes` → `http://mes-129c.local`, zusätzlich `http://mes.local`, abschaltbar)
- GPIOs der RGB-LED (Standard: 38 und 48, passt zu beiden Board-Revisionen)

## Erste Schritte

1. Firmware flashen, dann die **USB**-Buchse mit dem Rechner verbinden. Die UART-Buchse darf zusätzlich stecken, wenn du das Log sehen willst.
2. Der Rechner erkennt „MES“ als Audio-Eingang und als MIDI-Gerät.
3. **WLAN:** Ohne gespeicherten Zugang öffnet der Synth den Access Point `MES-XXXX` (Passwort `synth1234`, `XXXX` = letzte 4 Hex-Stellen der MAC-Adresse, z. B. `MES-129C`). Verbinde dich damit und öffne `http://192.168.4.1`. Unter ⚙ trägst du dein Heim-WLAN ein, danach ist der Synth unter `http://mes-xxxx.local` erreichbar (z. B. `http://mes-129c.local`, dieselbe Kennung wie im Swarm-Namen). Mit nur einem Gerät im Netz geht auch `http://mes.local`. Klappt `.local` nicht (manche Android-Geräte), nimm die IP aus dem Log oder dem Einstellungsdialog.
4. **DAW:** eine Audiospur mit Eingang „MES“ (Stereo) anlegen und Monitoring einschalten. Eine MIDI-Spur mit Ausgang „MES“ (bzw. „MES MIDI“) anlegen.

### Bedienung am Gerät

| Aktion | Wirkung |
|---|---|
| BOOT kurz drücken | nächstes Preset |
| BOOT 1–4 s halten | Panic (alle Noten aus) |
| BOOT 5 s halten | WLAN-Zugang löschen, Neustart als Access Point |

| LED | Bedeutung |
|---|---|
| Blau blinkend | Access-Point-Modus |
| Türkis | im Heim-WLAN |
| Grün | Audio wird zum Rechner gestreamt |
| kurz Weiß | Note empfangen |
| Rot | kein WLAN |

## MIDI-Implementierung

Omni (alle Kanäle). Die CC-Nummer steht in der Oberfläche auch neben jedem Regler.

**Für alle Engines gleich:**

| CC | Parameter | CC | Parameter |
|---|---|---|---|
| 1 | Modwheel (Vibrato bzw. Mod-Anteil) | 64 | Sustain-Pedal |
| 3 | Engine (0–12, Reihenfolge wie bei Bank Select) | 7 | Lautstärke |
| 85 | Velocity-Empfindlichkeit | 86 | Pitchbend-Bereich |
| 89 | Drive | 95 / 93 | Chorus-Modus / -Anteil |
| 30 / 31 / 94 | Delay Zeit / Feedback / Anteil | 87 / 88 / 91 | Hall Raumgröße / Dämpfung / Anteil |
| 120 | All Sound Off | 123 | All Notes Off |

**Gleiche Bedeutung in jeder Engine** (sofern vorhanden): 74 Cutoff, 71 Resonanz/Emphasis, 22 Hüllkurve → Cutoff (Env Mod), 23 Keytracking, 73/75/79/72 Lautstärke Attack/Decay/Sustain/Release, 24–26 Filter-Attack/Decay/Sustain, 76 LFO-Rate, 77 LFO → Tonhöhe, 5 Glide/Slide-Zeit, 65 Glide-Schalter (Mono 3-OSC).

**Poly VA:** 14/15 Wellenform Osc 1/2, 16/17 Osc 2 Transponierung/Verstimmung, 18 Mix, 19 Pulsbreite, 20 Rauschen, 21 Filtertyp, 27 Filter-Release, 28 LFO-Form, 29 LFO → Cutoff.
**Mono 3-OSC:** 102–109 Lage/Form/Frequenz von Osc 1–3, 110 Drift, 111–114 Mixer (Osc 1–3, Rauschen), 115 Mod-Mix, 116 Mod-Anteil, 117/118 Osc-/Filter-Modulation.
**Acid Bass:** 102 Wellenform, 103 Tune, 104 Accent.
**FM 4-OP:** 102 Algorithmus, 103 Feedback, 104 Velocity → Modulatoren, 105 LFO → Lautstärke, 108–111 Pegel Op 1–4, 112–115 Ratio Op 1–4.
**Drums:** 102–106 Bassdrum (Tune, Decay, Punch, Klick, Pegel), 107–111 Snare, 112–114 Clap, 115–117 Toms, 118/119 Hi-Hat Tune/Klang, 24/25 Hi-Hat Decay zu/offen, 26 Hi-Hat-Pegel, 27/28 Becken, 29 Rimshot, 20/21 Cowbell.
**String Machine:** 102–104 Register 16'/8'/4', 105 Klangfarbe, 106 Ensemble, 107 Phaser, 108/109 Phaser-Rate/Feedback.
**Wavetable:** 102 Tabelle, 103 Position, 104 Hüllkurve → Position, 105 LFO → Position, 106 Unisono, 107 Sub, 24–27 Mod-Hüllkurve.
**Macro Osc:** 102 Modell, 103 Harmonics, 104 Timbre, 105 Morph, 106/107 Hüllkurve → Timbre/Morph, 108 LFO → Timbre, 109 Halten, 110 LPG-Farbe.
**Saiten & Mallets:** 102 Modell, 103 Struktur, 104 Härte, 105 Position, 106 Tremolo, 74 Helligkeit, 75 Ausklang, 72 Dämpfung.
**Orgel:** 102–110 Zugriegel 16' bis 1', 111 Percussion, 112 Percussion schnell, 113 Percussion-Pegel, 114 Klick, 115 Rotor, 116 Rotor-Intensität.
**Chiptune:** 102 Wellenform, 103 Pulsbreite, 104/105 PWM Rate/Tiefe, 106 Filter, 107 Arpeggio, 108 Arp-Tempo, 109 Vibrato-Verzögerung, 110 Bits, 111 Samplerate-Teiler.
**Ambient:** 70 Klangfarbe, 102 Dichte, 94 Verstimmung, 103 Schichtung, 104 Drift, 105 Tempo der Bewegung, 106 Filter-Bewegung, 107 Textur, 108 Kammfilter, 117 Hold, 109 Shimmer, 110 Drone-Pegel, 111 Generativ, 112 Tonleiter, 113 Umfang, 114 Ausklang, 115 Helligkeit, 116 Gen-Pegel.
**Poly DCO:** 102 Lage, 103 Sägezahn, 104 Puls, 105 Pulsbreite, 106 PWM-Quelle, 107 Sub, 108 Rauschen, 109 Hochpass, 110 Hüllkurven-Polarität, 111 VCA-Modus, 112 LFO-Delay, 29 LFO → Cutoff.

**Bank Select (CC 0)** wählt die Bank = Engine (0 Poly VA, 1 Mono 3-OSC, 2 Acid Bass, 3 Poly DCO, 4 FM 4-OP, 5 Drums, 6 String Machine, 7 Wavetable, 8 Macro Osc, 9 Saiten & Mallets, 10 Orgel, 11 Chiptune, 12 Ambient), danach lädt **Program Change 0–127** den Platz 1–128 dieser Bank. Ohne Bank Select gilt die Bank der aktuellen Engine. MIDI-Clock (0xF8), Start (0xFA), Continue (0xFB) und Stop (0xFC) steuern den Sequencer.

## WebSocket-Protokoll

Die Oberfläche spricht über `ws://<gerät>/ws` mit einfachen Textzeilen. Damit kannst du auch eigene Steuerprogramme schreiben (Beschreibung am Anfang von `main/web_server.c`). `GET /api/state` liefert alle Parameter, Presets und den WLAN-Status als JSON; `POST /api/ota` nimmt ein Firmware-Update entgegen.

## Projektstruktur

```
main/
  synth.c/.h            Kern: Parameter, MIDI, Engine-Wechsel, Effekte (plattformunabhängiges C)
  synth_dsp.h           gemeinsame DSP-Bausteine (PolyBLEP, Hüllkurven, Kaskadenfilter, Notenstapel)
  eng_va.c              Engine Poly VA
  eng_mono.c            Engine Mono 3-OSC
  eng_acid.c            Engine Acid Bass
  eng_dco.c             Engine Poly DCO
  eng_fm.c              Engine FM 4-OP
  eng_drum.c            Engine Drums
  eng_str.c             Engine String Machine
  eng_wt.c              Engine Wavetable
  eng_macro.c           Engine Macro Osc
  eng_pluck.c           Engine Saiten & Mallets
  eng_organ.c           Engine Orgel
  eng_chip.c            Engine Chiptune
  eng_amb.c             Engine Ambient & Drone (mit generativem Teil)
  eng_mod.c             Engine Modular (8 Modulplätze, 17 Modultypen)
  perf.c/.h             Spielhilfen-Einstellungen: Arpeggiator, Layer/Split, MIDI-Learn, MIDI-Out (NVS)
  usb_audio_midi.c/.h   TinyUSB: Audio-Takt, MIDI-Empfang, Steuerrequests
  usb_descriptors.c     USB-Deskriptoren (UAC2 + MIDI, Composite)
  tusb_config.h         TinyUSB-Konfiguration
  presets.c/.h          Preset-Bänke im NVS (14 × 128 Plätze), Import/Export
  presets_factory.c/.h  Werksklänge (128 je Engine; 17–128 in presets_factory_more.inc, erzeugt von tools/gen_presets.py)
  seq.c/.h              Step-Sequencer (plattformunabhängig)
  seq_factory.c         Werks-Patterns (128 je Engine; ab Platz der Beispiele in seq_factory_more.inc, erzeugt von tools/gen_patterns.py)
  patterns.c/.h         Pattern-Bänke im NVS (14 × 128 Plätze)
  panel_ui.c/.h         Bedienoberfläche am Gerät (plattformunabhängig)
  panel_task.c/.h       Anbindung 8Encoder + Display
  encoder8.c/.h         Treiber M5Stack 8Encoder (I²C)
  display.c/.h          Treiber ST7789 (SPI, esp_lcd)
  gfx.c/.h, font_data.c Grafik und Schriften
  wifi.c/.h             WLAN (Heimnetz / Access Point), mDNS
  web_server.c/.h       HTTP + WebSocket, Firmware-Update (POST /api/ota)
  demo.c/.h, demo_songs.inc  Demo-Songs: Schreibweise, Übersetzung in Ereignisse, Abspielen im Audio-Task (portabel)
  rec.c/.h              Aufnahme der Demo-Ausgabe für den Browser (Ringpuffer, IMA-ADPCM, WebSocket)
  swarm.c/.h            MES-Swarm: ESP-NOW/UDP, Rollen, Takt, Notenverteilung, Fernsteuerung
  swarm_proto.c/.h      MES-Swarm-Protokoll (plattformunabhängig)
  web/index.html        Weboberfläche, Deutsch/Englisch (wird in die Firmware eingebettet)
  main.c                Tasks, BOOT-Taste, Status-LED
test/host_test.c        PC-Test der Klangerzeugung (rendert eine WAV-Datei)
partitions.csv          Partitionstabelle (1 MB NVS, zwei App-Bereiche à 3 MB für Updates über WLAN)
test/panel_render.c     PC-Test der Display-Seiten (Rohbilder)
tools/gen_font.py       erzeugt main/font_data.c (DejaVu Sans, Bitstream-Vera-Lizenz)
test/seq_demo.c         PC-Test des Sequencers (alle 1792 Werks-Patterns, hängende Töne, WAV)
test/perf_test.c        PC-Test der Spielhilfen (Arpeggiator-Modi, Latch, Layer/Split, MIDI-Learn)
test/mod_test.c         PC-Test der Modular-Engine (jeder Modultyp mit jedem Eingang, Stimmen, Last)
test/demo_sounds.c      Hörprobe docs/MES-demo-sounds.mp3 (je Engine 4 Patterns)
test/demo_test.c        PC-Test der Demo-Songs (Länge, Noten, Pegel, Wiederherstellen; wahlweise WAV je Song)
test/engines_demo.c     PC-Test aller Engines (Pegel, Stabilität, Rechenzeit, WAV)
test/swarm_test.c       PC-Test von MES-Swarm (Pakete, Zeitabgleich, Takt mit dem echten Sequencer)
test/presets_check.c    PC-Test aller Werksklänge (Pegel, Übersteuerung, hängende Töne)
tools/normalize_presets.py  Lautheitsausgleich der Werksklänge
tools/gen_presets.py    erzeugt die Werksklänge 17–128 je Engine
tools/gen_patterns.py   erzeugt die Werks-Patterns je Engine
tools/param_dump.c      Parameterliste aller Engines (für die Generatoren)
tools/preview/          baut die Web-Vorschau mit der Klangerzeugung als WebAssembly
case/mes_case.scad      parametrisches 3D-Druck-Gehäuse (OpenSCAD)
case/stl/               fertige STL-Druckdateien (rendert GitHub)
```

Aufteilung der Kerne: **Kern 1** übernimmt USB-Interrupt, TinyUSB, MIDI und Audio, **Kern 0** WLAN, Webserver und LED.

## Klangerzeugung am PC testen

```bash
E="main/synth.c $(ls main/eng_*.c | tr '\n' ' ')"
gcc -O2 -DSYNTH_HOST -Imain test/engines_demo.c $E -lm -o engines_demo && ./engines_demo engines.wav
gcc -O2 -DSYNTH_HOST -Imain test/presets_check.c $E main/presets_factory.c -lm -o presets_check && ./presets_check
gcc -O2 -DSYNTH_HOST -Imain test/seq_demo.c $E main/seq.c main/seq_factory.c main/presets_factory.c -lm -o seq_demo && ./seq_demo seq.wav
gcc -O2 -DSYNTH_HOST -Imain test/demo_sounds.c $E main/seq.c main/seq_factory.c main/presets_factory.c -lm -o demo_sounds && ./demo_sounds demo.wav
```

GitHub Actions macht das bei jedem Push automatisch; die WAV-Dateien liegen dann im Artefakt `klangdemo`.

## Vorschau der Weboberfläche ohne Gerät

`docs/webinterface-vorschau.html` im Browser öffnen (Chrome, Edge oder Firefox). Darin laufen die echte Klangerzeugung und der Sequencer des Synths als WebAssembly, alle Engines, Presets und Patterns sind spielbar (Maus, Computertastatur A–L). Speichern wirkt nur in der Vorschau. Neu bauen: `python3 tools/preview/build_preview.py` (braucht gcc, clang und wasm-ld); GitHub Actions legt sie als Artefakt `webinterface-vorschau` ab.

## Andere Boards

- **N8R8:** In `sdkconfig.defaults` die Zeile `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y` durch `..._8MB=y` ersetzen. Die zwei App-Bereiche à 3 MB passen dann noch (insgesamt 8 MB), aber knapp.
- **Boards mit Quad-PSRAM (z. B. N8R2, Super Mini):** `CONFIG_SPIRAM_MODE_OCT=y` entfernen. Ohne PSRAM ist das Delay auf 0,25 s begrenzt.
- **Boards mit nur einer USB-Buchse am nativen USB:** Flashen über diese Buchse geht nur im Download-Modus (BOOT halten, einstecken). Log-Ausgabe dann über einen USB-UART-Adapter an GPIO43/44.

## Fehlersuche

| Problem | Lösung |
|---|---|
| Rechner erkennt nichts | Kabel ist nur ein Ladekabel, oder es steckt an der UART- statt an der USB-Buchse |
| Windows zeigt das Gerät mit Fehler | Nach Änderungen an den Deskriptoren `USB_PID` in `usb_descriptors.c` hochzählen oder das Gerät im Geräte-Manager deinstallieren |
| Knackser | Lastanzeige in der Kopfzeile beobachten (Reserve sollte über 4 ms bleiben). Unter ⚙ Einstellungen das Leistungsprotokoll einschalten, die betroffenen Klänge spielen und die CSV-Datei auswerten bzw. weitergeben. DAW-Puffer vergrößern, Delay-Anteil testweise auf 0 |
| Delay nur kurz | PSRAM wird nicht erkannt: PSRAM-Modus (Octal/Quad) in `sdkconfig.defaults` prüfen |
| `.local` geht nicht | IP-Adresse aus dem Log bzw. Einstellungsdialog verwenden |
| Update-Suche findet nichts | Der Rechner braucht Internet (nicht im Access-Point-Modus des Synths), das Repo muss öffentlich sein. Alternativ die Datei aus dem Branch `firmware` herunterladen und unter „Datei wählen“ einspielen |
| Build-Fehler in TinyUSB | Version `espressif/tinyusb ~0.21.0` beibehalten. TinyUSB ändert seine Schnittstellen zwischen Versionen. |

## Versionen und Pläne

Die Versionsnummer steht in `VERSION` (erscheint in der Kopfzeile der Weboberfläche, unter ⚙ Einstellungen und im Startprotokoll). Änderungen je Version: `CHANGELOG.de.md`, Funktionsübersicht: `FEATURES.de.md`, geplante Funktionen: `ROADMAP.de.md`.

## Lizenz

Eigener Code: MIT-Lizenz (siehe `LICENSE`). TinyUSB, ESP-IDF und Komponenten unterliegen ihren eigenen Lizenzen. Die eingebettete Schrift DejaVu Sans steht unter der Bitstream-Vera-Lizenz.
