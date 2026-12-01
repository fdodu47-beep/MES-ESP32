# ESP32 USB Synth (Minimal-Variante)

Synthesizer mit **sieben umschaltbaren Klangerzeugungen** für den **ESP32-S3**:

- **Engines:** Poly VA (8 Stimmen), Mono 3-OSC (im Stil der klassischen Mono-Synths der 70er), Acid Bass (im Stil der Bass-Maschinen der 80er, mit Accent und Slide), Poly DCO (im Stil der Poly-Synths der frühen 80er), FM 4-OP (4-Operator-FM), Drums (synthetisches Drumkit), String Machine (String-Ensemble der 70er). Die Engine gehört zum Preset und wechselt beim Laden mit.

- **Audio über USB:** Der Synth meldet sich als USB-Soundkarte (UAC2, 48 kHz, 16 Bit, Stereo) an und erscheint in der DAW als Aufnahmequelle „ESP32 USB Synth“.
- **MIDI über USB:** treiberloses USB-MIDI-Gerät (Noten, Velocity, Pitchbend, Modwheel, Sustain, CCs, Program Change).
- **Step-Sequencer im Gerät:** 16 Schritte, Akkorde, Accent und Tie (bei Mono-Engines = Slide), Swing, synchron zur DAW per MIDI-Clock, 17 Beispiel-Patterns, Drum-Ansicht mit Instrumentnamen.
- **Weboberfläche über WLAN:** pro Engine ein eigenes Bedienfeld im Stil des Vorbilds, 64 Presets (56 Werksklänge), 64 Patterns, Sequencer-Raster, Klaviatur, WLAN-Einstellungen. Eine **Vorschau ohne Gerät** mit dem echten Klang gibt es als HTML-Datei (siehe unten).
- Kein Treiber nötig unter Windows 10/11, macOS und Linux.

Zielhardware: **ESP32-S3-DevKitC-1-N16R8** (Original von Espressif, z. B. bei Reichelt). Andere S3-Boards mit PSRAM gehen auch, siehe „Andere Boards“.

> **Status:** Die Firmware baut fehlerfrei in der Cloud (GitHub Actions, ESP-IDF 5.4, TinyUSB 0.21), die Klangerzeugung ist am PC getestet (`test/`). Auf echter Hardware wurde sie **noch nicht getestet**.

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
| **Poly DCO** | 6 Stimmen, Sägezahn + Puls + Sub-Oszillator gleichzeitig, PWM aus LFO/Hüllkurve/manuell, Rauschen, Hochpass in 4 Stufen, 24-dB-Filter mit Hüllkurve (normal/invers), LFO und Keytracking, eine ADSR für Filter und VCA (VCA wahlweise Gate), Dreieck-LFO mit Einschwing-Verzögerung |

| Baustein | Details |
|---|---|
| Effekte | Kette: Chorus → Delay → Hall. Chorus im Juno-Stil (Modi I, II, I+II, mono → stereo), Stereo-Ping-Pong-Delay (bis 0,75 s), Hall nach Freeverb-Prinzip (Raumgröße, Dämpfung, Anteil; braucht PSRAM) |
| Presets | 64 Plätze im Flash. Werksklänge: **1–16 Poly VA** (Init, Warm Pad, Acid Bass, Square Lead, Pluck, Soft Keys, Sub Bass, Brass, Strings, Reso Sweep, Glocke, Chord Stab, Trance Saw, Wobble Bass, Saw Bass, Orgel), **17–24 Mono 3-OSC** (Fat Bass, Classic Lead, Mono Brass, Funk Bass, Filter Sweep, Soft Flute, Vibrato Lead, Noise Perc), **25–32 Acid Bass** (Acid Classic, Acid Square, Squelch, Deep Acid, Rubber, Screamer, Acid Pluck, Dub Acid), **33–40 Poly DCO** (DCO Strings, PWM Pad, Poly Brass, DCO Bass, Pulse Keys, Chorus Lead, Glass Pad, Gate Organ), **41–48 FM 4-OP** (E-Piano, FM Bass, Röhrenglocke, Marimba, FM Brass, Glass Pad, Clavi, Metal Lead), **49–52 Drums** (Kit 909, Kit 808, Tight Kit, Lo-Fi Kit), **53–56 String Machine** (Ensemble Strings, Phaser Strings, Cello Ensemble, Brass Ensemble). Plätze 57–64 sind frei. |

Die Engine-Namen sind bewusst neutral gehalten; die Vorbilder sind eingetragene Marken ihrer Hersteller.

## Sequencer

| Eigenschaft | Details |
|---|---|
| Raster | 16 Schritte × 25 Töne (2 Oktaven ab frei wählbarem Grundton), mehrere Töne pro Schritt = Akkorde |
| Pro Schritt | Accent (Velocity 127 statt 92), Tie (gleicher Ton hält in den nächsten Schritt; ein anderer Ton wird angeschlagen, bevor der alte endet, Mono-Engines gleiten dann hinüber = Slide) |
| Pattern | Tempo 40–240 BPM, Swing 0–50 %, Gate (Tonlänge), Länge 1–16 Schritte |
| Speicher | 64 Pattern-Plätze im Flash, Plätze 1–17 mit Beispielen. Beim Laden wird auf Wunsch der passende Sound mitgeladen. |
| Sync | Folgt automatisch der MIDI-Clock der DAW (24 ppqn); MIDI Start/Stop/Continue steuern den Sequencer. Ohne Clock läuft er mit eigenem Tempo. |

Beispiel-Patterns und ihre Sounds:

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

Bedienung: Im Raster klicken oder ziehen setzt bzw. löscht Töne. Leertaste startet/stoppt. Für den Gleichlauf mit der DAW dort MIDI-Clock an „ESP32 Synth MIDI“ senden, dann startet der Sequencer mit der DAW im gleichen Tempo.

## Hardware

- ESP32-S3-DevKitC-1-N16R8 (zwei USB-C-Buchsen)
- USB-C-**Datenkabel**
- Sonst nichts: Die Status-LED (RGB) und die BOOT-Taste sitzen schon auf dem Board.

Die zwei Buchsen haben verschiedene Aufgaben:

| Buchse | Beschriftung | Aufgabe |
|---|---|---|
| UART | „UART“ / „COM“ | Flashen und Log-Ausgabe |
| USB | „USB“ | Audio + MIDI zum Rechner (nach dem Flashen) |

## Bedienpanel: 8 Drehregler + Display (optional)

Ohne Panel läuft alles wie gehabt über Web und MIDI. Angeschlossen wird:

| Teil | Anschluss am DevKitC |
|---|---|
| **M5Stack Unit 8Encoder** (I²C, Grove-Kabel) | Rot → **5V**, Schwarz → **GND**, Gelb (SDA) → **GPIO1**, Weiß (SCL) → **GPIO2** |
| **ST7789-Display** (z. B. Waveshare 1,3" 240×240) | VCC → **3V3**, GND → **GND**, DIN → **GPIO11**, CLK → **GPIO12**, CS → **GPIO10**, DC → **GPIO9**, RST → **GPIO14**, BL → **GPIO13** |

Die Firmware erkennt beim Start, was angeschlossen ist. Pins, Displaygröße (240×240 oder 240×320), Drehrichtung und Empfindlichkeit lassen sich in `menuconfig` unter „ESP32 USB Synth → Bedienpanel“ ändern.

**Bedienung**

| Aktion | Wirkung |
|---|---|
| Regler 1–8 drehen | Parameter der aktuellen Seite ändern (schnell drehen = größere Schritte) |
| Regler 1–5 drücken | Seite wählen. Seiten 1–3 gehören zur aktiven Engine (z. B. Poly VA: Oszillatoren, Filter, Amp & LFO; Mono 3-OSC: Oszillatoren, Mixer & Mod, Filter & Env), 4 Effekte, 5 Preset & Sequencer (mit Engine-Wahl auf Regler 7) |
| Regler 6 / 7 drücken | Preset zurück / vor |
| Regler 8 drücken | Sequencer Start/Stop |
| Kippschalter | Feineinstellung (10× feinere Schritte, Anzeige „FEIN“) |

Auf Seite 5 wählen Regler 1/2 Preset und Pattern (wird nach kurzer Pause geladen), 3–5 Tempo, Swing, Gate. Die LEDs leuchten in der Farbe der Seite, der gedrehte Regler heller, beim laufenden Sequencer wandert ein Lichtpunkt mit. Alle Änderungen erscheinen sofort auch in der Weboberfläche.

**Falls etwas nicht passt:** Regler reagieren doppelt so schnell → „Zählschritte pro Rastung“ auf 2 stellen. Falsche Drehrichtung → „Drehrichtung umkehren“. Farben falsch → „Farben invertieren“ umschalten. Bild steht auf dem Kopf → „Anzeige um 180° drehen“.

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

## Ohne Installation: Firmware aus der Cloud, Flashen im Browser

Jeder Push baut die Firmware automatisch mit GitHub Actions (siehe `.github/workflows/build.yml`).

1. Im Repository auf **Actions** gehen, den neuesten grünen Lauf „Build“ öffnen und unten bei **Artifacts** `firmware-esp32s3` herunterladen und entpacken.
2. Board in den **Download-Modus** bringen: **BOOT** gedrückt halten, kurz **RESET** drücken, **BOOT** loslassen. Dann die **USB**-Buchse (native USB) mit dem Rechner verbinden. So brauchst du keinen Treiber.
3. In **Chrome oder Edge** den offiziellen Espressif-Flasher öffnen: <https://espressif.github.io/esptool-js/>
4. Baudrate 921600, **Connect** klicken und den Port „USB JTAG/serial debug unit“ (oder ähnlich) wählen.
5. Unter **Flash Address** `0x0` eintragen, die Datei `esp32-usb-synth-komplett.bin` auswählen und **Program** klicken.
6. Nach „Leaving…“ einmal **RESET** drücken. Der Synth startet und meldet sich als Soundkarte und MIDI-Gerät an.

Für spätere Updates genauso vorgehen: Da die USB-Buchse im Betrieb dem Synth gehört, immer zuerst BOOT + RESET drücken.

Die Klangdemos jedes Builds (Engine und alle Sequencer-Patterns) gibt es als Artifact `klangdemo`.

## Bauen und Flashen (lokal, optional)

Voraussetzung: **ESP-IDF 5.3 oder neuer (5.x)**, siehe die [Installationsanleitung](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/get-started/).

```bash
cd esp32-usb-synth
idf.py set-target esp32s3
idf.py menuconfig          # optional: Menü "ESP32 USB Synth"
idf.py build
idf.py -p <UART-Port> flash monitor
```

Beim ersten `build` lädt der Komponenten-Manager TinyUSB, mDNS und led_strip automatisch herunter (`main/idf_component.yml`).

In `menuconfig` → „ESP32 USB Synth“ kannst du einstellen:
- WLAN-Name/-Passwort (optional, geht auch später in der Oberfläche)
- Name und Passwort des eigenen Access Points (Standard: `ESP32-Synth` / `synth1234`)
- Hostname (Standard: `esp32-synth` → `http://esp32-synth.local`)
- GPIOs der RGB-LED (Standard: 38 und 48, passt zu beiden Board-Revisionen)

## Erste Schritte

1. Firmware flashen, dann die **USB**-Buchse mit dem Rechner verbinden. Die UART-Buchse darf zusätzlich stecken, wenn du das Log sehen willst.
2. Der Rechner erkennt „ESP32 USB Synth“ als Audio-Eingang und als MIDI-Gerät.
3. **WLAN:** Ohne gespeicherten Zugang öffnet der Synth den Access Point `ESP32-Synth`. Verbinde dich damit und öffne `http://192.168.4.1`. Unter ⚙ trägst du dein Heim-WLAN ein, danach ist der Synth unter `http://esp32-synth.local` erreichbar. Klappt `.local` nicht (manche Android-Geräte), nimm die IP aus dem Log oder dem Einstellungsdialog.
4. **DAW:** eine Audiospur mit Eingang „ESP32 USB Synth“ (Stereo) anlegen und Monitoring einschalten. Eine MIDI-Spur mit Ausgang „ESP32 Synth MIDI“ anlegen.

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
| 3 | Engine (Poly VA / Mono 3-OSC / Acid Bass / Poly DCO / FM 4-OP / Drums / String Machine) | 7 | Lautstärke |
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
**Poly DCO:** 102 Lage, 103 Sägezahn, 104 Puls, 105 Pulsbreite, 106 PWM-Quelle, 107 Sub, 108 Rauschen, 109 Hochpass, 110 Hüllkurven-Polarität, 111 VCA-Modus, 112 LFO-Delay, 29 LFO → Cutoff.

Program Change 0–63 lädt Preset 1–64. MIDI-Clock (0xF8), Start (0xFA), Continue (0xFB) und Stop (0xFC) steuern den Sequencer.

## WebSocket-Protokoll

Die Oberfläche spricht über `ws://<gerät>/ws` mit einfachen Textzeilen. Damit kannst du auch eigene Steuerprogramme schreiben (Beschreibung am Anfang von `main/web_server.c`). `GET /api/state` liefert alle Parameter, Presets und den WLAN-Status als JSON.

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
  usb_audio_midi.c/.h   TinyUSB: Audio-Takt, MIDI-Empfang, Steuerrequests
  usb_descriptors.c     USB-Deskriptoren (UAC2 + MIDI, Composite)
  tusb_config.h         TinyUSB-Konfiguration
  presets.c/.h          Presets im NVS
  presets_factory.c/.h  56 Werksklänge (plattformunabhängig)
  seq.c/.h              Step-Sequencer (plattformunabhängig)
  seq_factory.c         Beispiel-Patterns
  patterns.c/.h         Pattern-Speicher im NVS
  panel_ui.c/.h         Bedienoberfläche am Gerät (plattformunabhängig)
  panel_task.c/.h       Anbindung 8Encoder + Display
  encoder8.c/.h         Treiber M5Stack 8Encoder (I²C)
  display.c/.h          Treiber ST7789 (SPI, esp_lcd)
  gfx.c/.h, font_data.c Grafik und Schriften
  wifi.c/.h             WLAN (Heimnetz / Access Point), mDNS
  web_server.c/.h       HTTP + WebSocket
  web/index.html        Weboberfläche (wird in die Firmware eingebettet)
  main.c                Tasks, BOOT-Taste, Status-LED
test/host_test.c        PC-Test der Klangerzeugung (rendert eine WAV-Datei)
partitions.csv          Partitionstabelle (256 KB NVS für Presets/Patterns)
test/panel_render.c     PC-Test der Display-Seiten (Rohbilder)
tools/gen_font.py       erzeugt main/font_data.c (DejaVu Sans, Bitstream-Vera-Lizenz)
test/seq_demo.c         PC-Test des Sequencers (alle Beispiel-Patterns als WAV)
test/engines_demo.c     PC-Test aller Engines (Pegel, Stabilität, Rechenzeit, WAV)
tools/preview/          baut die Web-Vorschau mit der Klangerzeugung als WebAssembly
```

Aufteilung der Kerne: **Kern 1** übernimmt USB-Interrupt, TinyUSB, MIDI und Audio, **Kern 0** WLAN, Webserver und LED.

## Klangerzeugung am PC testen

```bash
E="main/synth.c main/eng_va.c main/eng_mono.c main/eng_acid.c main/eng_dco.c main/eng_fm.c main/eng_drum.c main/eng_str.c"
gcc -O2 -DSYNTH_HOST -Imain test/engines_demo.c $E -lm -o engines_demo && ./engines_demo engines.wav
gcc -O2 -DSYNTH_HOST -Imain test/seq_demo.c $E main/seq.c main/seq_factory.c main/presets_factory.c -lm -o seq_demo && ./seq_demo seq.wav
```

GitHub Actions macht das bei jedem Push automatisch; die WAV-Dateien liegen dann im Artefakt `klangdemo`.

## Vorschau der Weboberfläche ohne Gerät

`docs/webinterface-vorschau.html` im Browser öffnen (Chrome, Edge oder Firefox). Darin laufen die echte Klangerzeugung und der Sequencer des Synths als WebAssembly, alle Engines, Presets und Patterns sind spielbar (Maus, Computertastatur A–L). Speichern wirkt nur in der Vorschau. Neu bauen: `python3 tools/preview/build_preview.py` (braucht gcc, clang und wasm-ld); GitHub Actions legt sie als Artefakt `webinterface-vorschau` ab.

## Andere Boards

- **N8R8:** In `sdkconfig.defaults` die Zeile `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y` durch `..._8MB=y` ersetzen.
- **Boards mit Quad-PSRAM (z. B. N8R2, Super Mini):** `CONFIG_SPIRAM_MODE_OCT=y` entfernen. Ohne PSRAM ist das Delay auf 0,25 s begrenzt.
- **Boards mit nur einer USB-Buchse am nativen USB:** Flashen über diese Buchse geht nur im Download-Modus (BOOT halten, einstecken). Log-Ausgabe dann über einen USB-UART-Adapter an GPIO43/44.

## Fehlersuche

| Problem | Lösung |
|---|---|
| Rechner erkennt nichts | Kabel ist nur ein Ladekabel, oder es steckt an der UART- statt an der USB-Buchse |
| Windows zeigt das Gerät mit Fehler | Nach Änderungen an den Deskriptoren `USB_PID` in `usb_descriptors.c` hochzählen oder das Gerät im Geräte-Manager deinstallieren |
| Knackser | Im Log auf „Aussetzer“ achten. WLAN-Last reduzieren, DAW-Puffer vergrößern, Delay-Anteil testweise auf 0 |
| Delay nur kurz | PSRAM wird nicht erkannt: PSRAM-Modus (Octal/Quad) in `sdkconfig.defaults` prüfen |
| `.local` geht nicht | IP-Adresse aus dem Log bzw. Einstellungsdialog verwenden |
| Build-Fehler in TinyUSB | Version `espressif/tinyusb ~0.21.0` beibehalten. TinyUSB ändert seine Schnittstellen zwischen Versionen. |

## Nächste Schritte (Ideen)

- Firmware-Update über WLAN (OTA)
- MIDI-Learn in der Oberfläche
- Sequencer-Noten zusätzlich als MIDI an die DAW senden, 32 Schritte, Pattern-Ketten
- Zweite Engine (FM im DX7-Stil), Arpeggiator, Glide/Slide für Acid-Lines

## Lizenz

Eigener Code: frei verwendbar (MIT). TinyUSB, ESP-IDF und Komponenten unterliegen ihren eigenen Lizenzen. Die eingebettete Schrift DejaVu Sans steht unter der Bitstream-Vera-Lizenz.
