# ESP32 USB Synth (Minimal-Variante)

Polyphoner virtuell-analoger Synthesizer für den **ESP32-S3**:

- **Audio über USB:** Der Synth meldet sich als USB-Soundkarte (UAC2, 48 kHz, 16 Bit, Stereo) an und erscheint in der DAW als Aufnahmequelle „ESP32 USB Synth“.
- **MIDI über USB:** treiberloses USB-MIDI-Gerät (Noten, Velocity, Pitchbend, Modwheel, Sustain, CCs, Program Change).
- **Step-Sequencer im Gerät:** 16 Schritte, Akkorde, Accent und Tie, Swing, synchron zur DAW per MIDI-Clock, 8 Beispiel-Patterns.
- **Weboberfläche über WLAN:** alle Parameter, 64 Presets (16 Werksklänge), 64 Patterns, Sequencer-Raster, Klaviatur, WLAN-Einstellungen.
- Kein Treiber nötig unter Windows 10/11, macOS und Linux.

Zielhardware: **ESP32-S3-DevKitC-1-N16R8** (Original von Espressif, z. B. bei Reichelt). Andere S3-Boards mit PSRAM gehen auch, siehe „Andere Boards“.

> **Status:** Die Firmware baut fehlerfrei in der Cloud (GitHub Actions, ESP-IDF 5.4, TinyUSB 0.21), die Klangerzeugung ist am PC getestet (`test/`). Auf echter Hardware wurde sie **noch nicht getestet**.

---

## Klangerzeugung

| Baustein | Details |
|---|---|
| Stimmen | 8, Voice-Stealing (leiseste ausklingende, sonst älteste Stimme) |
| Oszillatoren | 2 pro Stimme: Saw / Square (PWM) / Tri / Sine, bandbegrenzt (PolyBLEP), Osc 2 transponier- und verstimmbar, Rauschen |
| Filter | resonantes State-Variable-Filter (Zavalishin/Simper), Lowpass/Bandpass/Highpass, Hüllkurve, Keytracking, LFO |
| Hüllkurven | 2× ADSR (Filter, Amp), exponentiell |
| LFO | Sine/Tri/Saw/Square → Tonhöhe und Cutoff, Modwheel gibt zusätzliches Vibrato |
| Drive | Sättigung vor dem Filter (pro Stimme), Pegel automatisch ausgeglichen |
| Effekte | Kette: Chorus → Delay → Hall. Chorus im Juno-Stil (Modi I, II, I+II, mono → stereo), Stereo-Ping-Pong-Delay (bis 0,75 s), Hall nach Freeverb-Prinzip (Raumgröße, Dämpfung, Anteil; braucht PSRAM) |
| Presets | 64 Plätze im Flash. Plätze 1–16 haben Werksklänge: Init, Warm Pad, Acid Bass, Square Lead, Pluck, Soft Keys, Sub Bass, Brass, Strings, Reso Sweep, Glocke, Chord Stab, Trance Saw, Wobble Bass, Saw Bass, Orgel. Plätze 17–64 sind frei. |

Latenz von MIDI bis Audio: ca. 4–6 ms plus Puffer der DAW.

## Sequencer

| Eigenschaft | Details |
|---|---|
| Raster | 16 Schritte × 25 Töne (2 Oktaven ab frei wählbarem Grundton), mehrere Töne pro Schritt = Akkorde |
| Pro Schritt | Accent (Velocity 127 statt 92), Tie (Ton hält in den nächsten Schritt, ohne neu anzuschlagen) |
| Pattern | Tempo 40–240 BPM, Swing 0–50 %, Gate (Tonlänge), Länge 1–16 Schritte |
| Speicher | 64 Pattern-Plätze im Flash, Plätze 1–8 mit Beispielen. Beim Laden wird auf Wunsch der passende Sound mitgeladen. |
| Sync | Folgt automatisch der MIDI-Clock der DAW (24 ppqn); MIDI Start/Stop/Continue steuern den Sequencer. Ohne Clock läuft er mit eigenem Tempo. |

Beispiel-Patterns und ihre Sounds:

| Pattern | Tempo | Sound |
|---|---|---|
| Acid Line | 126 | Acid Bass |
| Berlin Arp | 118 | Pluck |
| Techno Bass | 130 | Sub Bass |
| House Stabs | 124 | Chord Stab |
| Ambient Pad | 80 | Warm Pad |
| Trance Gate | 138 | Trance Saw |
| Synthpop Bass | 112 | Saw Bass |
| Melodie | 100 | Square Lead |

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
| Regler 1–5 drücken | Seite wählen: 1 Oszillatoren, 2 Filter, 3 Amp & LFO, 4 Effekte, 5 Preset & Sequencer |
| Regler 6 / 7 drücken | Preset zurück / vor |
| Regler 8 drücken | Sequencer Start/Stop |
| Kippschalter | Feineinstellung (10× feinere Schritte, Anzeige „FEIN“) |

Auf Seite 5 wählen Regler 1/2 Preset und Pattern (wird nach kurzer Pause geladen), 3–5 Tempo, Swing, Gate. Die LEDs leuchten in der Farbe der Seite, der gedrehte Regler heller, beim laufenden Sequencer wandert ein Lichtpunkt mit. Alle Änderungen erscheinen sofort auch in der Weboberfläche.

**Falls etwas nicht passt:** Regler reagieren doppelt so schnell → „Zählschritte pro Rastung“ auf 2 stellen. Falsche Drehrichtung → „Drehrichtung umkehren“. Farben falsch → „Farben invertieren“ umschalten. Bild steht auf dem Kopf → „Anzeige um 180° drehen“.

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

| CC | Parameter | CC | Parameter |
|---|---|---|---|
| 1 | Modwheel (Vibrato) | 64 | Sustain-Pedal |
| 7 | Lautstärke | 71 | Resonanz |
| 72 | Amp Release | 73 | Amp Attack |
| 74 | Cutoff | 75 | Amp Decay |
| 76 | LFO Rate | 77 | LFO → Tonhöhe |
| 79 | Amp Sustain | 85 | Velocity-Empfindlichkeit |
| 86 | Pitchbend-Bereich | 87 / 88 | Hall Raumgröße / Dämpfung |
| 89 | Drive | 91 | Hall-Anteil |
| 93 | Chorus-Anteil | 94 | Delay-Anteil |
| 95 | Chorus-Modus (Aus/I/II/I+II) | | |
| 14 / 15 | Wellenform Osc 1 / 2 | 16 / 17 | Osc 2 Transponierung / Verstimmung |
| 18 | Mix Osc 1/2 | 19 | Pulsbreite |
| 20 | Rauschen | 21 | Filtertyp |
| 22 | Hüllkurve → Cutoff | 23 | Keytracking |
| 24–27 | Filter-Hüllkurve A/D/S/R | 28 | LFO-Form |
| 29 | LFO → Cutoff | 30 / 31 | Delay-Zeit / Feedback |
| 120 | All Sound Off | 123 | All Notes Off |

Program Change 0–63 lädt Preset 1–64. MIDI-Clock (0xF8), Start (0xFA), Continue (0xFB) und Stop (0xFC) steuern den Sequencer.

## WebSocket-Protokoll

Die Oberfläche spricht über `ws://<gerät>/ws` mit einfachen Textzeilen. Damit kannst du auch eigene Steuerprogramme schreiben (Beschreibung am Anfang von `main/web_server.c`). `GET /api/state` liefert alle Parameter, Presets und den WLAN-Status als JSON.

## Projektstruktur

```
main/
  synth.c/.h            Klangerzeugung (plattformunabhängiges C)
  usb_audio_midi.c/.h   TinyUSB: Audio-Takt, MIDI-Empfang, Steuerrequests
  usb_descriptors.c     USB-Deskriptoren (UAC2 + MIDI, Composite)
  tusb_config.h         TinyUSB-Konfiguration
  presets.c/.h          Presets im NVS
  presets_factory.c/.h  16 Werksklänge (plattformunabhängig)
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
```

Aufteilung der Kerne: **Kern 1** übernimmt USB-Interrupt, TinyUSB, MIDI und Audio, **Kern 0** WLAN, Webserver und LED.

## Klangerzeugung am PC testen

```bash
cd test
gcc -O2 -DSYNTH_HOST -I../main host_test.c ../main/synth.c -lm -o host_test
./host_test demo.wav
gcc -O2 -DSYNTH_HOST -I../main seq_demo.c ../main/synth.c ../main/seq.c ../main/seq_factory.c ../main/presets_factory.c -lm -o seq_demo
./seq_demo sequencer-demo.wav
```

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
