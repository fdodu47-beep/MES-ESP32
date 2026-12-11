# MES auf dem Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 (Phase 1, in Arbeit)

Diese Anleitung gilt für den Branch `p4-port`. Der ESP32-S3 wird weiter unterstützt; beide Firmware-Dateien entstehen
aus derselben Codebasis.

## Was in Phase 1 geht

| Bereich | Stand |
|---|---|
| Klangerzeugung, Sequencer, Presets, Patterns | unverändert vom S3 übernommen |
| USB-Audio (48 kHz Stereo) + USB-MIDI | über die Buchse **„USB OTG“** (High-Speed, ein Paket pro Millisekunde wie beim S3) – **auf dem Board testen** |
| WLAN, Weboberfläche, mes.local, Update über WLAN | über den ESP32-C6 auf der Platine (esp_hosted, SDIO) – **testen** |
| Display | bisherige Panel-Grafik doppelt so groß (480 × 640) im Hochformat |
| Touch | Leiste unten: 8 Felder = 8 Regler (wischen = drehen, tippen = drücken), Balken „FEIN“ = Feineinstellung |
| 8Encoder (optional) | an der Stiftleiste GPIO7 (SDA) / GPIO8 (SCL), teilt sich den Bus mit dem Touch-Controller |
| 8Angle (optional, statt 8Encoder) | gleicher Anschluss, wird automatisch erkannt (0x43). Potis wirken relativ: ca. 1/100 des Wegs = ein Schritt, ganzer Weg ≈ ganzer Wertebereich; kein Springen beim Seitenwechsel. Schalter = FEIN. Seiten und Preset-Tasten über die Touch-Leiste (8Angle hat keine Tasten) |
| BOOT-Taste | GPIO35 (testen): kurz = nächstes Preset, 1–4 s = Panic, > 5 s = WLAN zurücksetzen |
| RGB-LED | gibt es auf dem Board nicht |
| Lautsprecher/Codec ES8311 | noch nicht genutzt |

Neue Touch-Oberfläche mit LVGL (Engine-Bedienfeld, Rack, Sequencer-Raster) folgt in Phase 2.

## Firmware holen

Jeder Push auf den Branch `p4-port` baut in GitHub Actions (Reiter **Actions → Build**) auch den Job
**„Firmware bauen (ESP32-P4, Waveshare 4,3")“**. Unten auf der Seite des Laufs liegt das Paket
**`firmware-esp32p4`** mit

- `esp32p4-usb-synth-komplett.bin` – komplette Firmware, wird an Adresse **0x0** geflasht
- `esp32p4_usb_synth.bin` – nur das Programm, für spätere Updates über WLAN

Nach dem Merge nach `main` landen beide Firmwares (S3 und P4) im Branch `firmware` und im GitHub-Release.
Dann findet **Einstellungen → Firmware-Update → Nach Update suchen** auf dem P4 automatisch `esp32p4_usb_synth.bin`.
Bis dahin über **Datei wählen …** `esp32p4_usb_synth.bin` oder `esp32p4-usb-synth-komplett.bin` einspielen
(die S3-Dateien lehnt der P4 ab und umgekehrt).

## Flashen

1. Board über die Buchse **„USB TO UART“** mit dem Rechner verbinden.
2. In Chrome/Edge <https://espressif.github.io/esptool-js/> öffnen, Baudrate 921600, **Connect**.
   Hängt es bei „Waiting for power-on sync“: **BOOT** gedrückt halten und das Board kurz stromlos machen.
3. Beim ersten Mal **Erase Flash**, dann `esp32p4-usb-synth-komplett.bin` an **0x0** flashen, danach **RST**.

## Testen (bitte Ergebnisse zurückmelden)

1. **Startbild und Panel** erscheinen auf dem Display? Steht das Bild richtig herum?
2. **Touch-Leiste**: Feld 1 antippen wählt Seite 1, auf Feld 3 nach oben wischen dreht Regler 3 auf.
   Reagiert die Leiste an der falschen Stelle (gespiegelt/vertauscht), bitte beschreiben, wo.
3. **USB-Audio/MIDI**: zweites Kabel an **„USB OTG“**. Erkennt der Rechner „MES“ als Soundkarte und MIDI-Gerät?
   Klingt es sauber? Die Kopfzeile der Weboberfläche zeigt CPU-Last und Reserve.
4. **WLAN**: Access Point „MES-Synth“ (Passwort `synth1234`) taucht auf? http://192.168.4.1 öffnen, dann ins Heimnetz
   wechseln und http://mes.local testen.
5. **Konsole** (falls etwas nicht geht): an „USB TO UART“ z. B. mit dem Flasher-Fenster oder PuTTY (115200 Baud) die
   Startmeldungen lesen. Interessant sind Zeilen mit `display`, `usb`, `wifi`, `esp_hosted` und die Chip-Revision.

## Bekannte Risiken

- **Chip-Revision**: die Firmware ist für ESP32-P4 ab Revision v3.0 gebaut (wie die Waveshare-Beispiele). Ältere
  Vorserien-Chips (v1.x) starten damit nicht.
- **WLAN-Koprozessor**: Host-Seite esp_hosted 1.4 wie in den Waveshare-Beispielen. Passt die Firmware auf dem C6 nicht
  dazu, startet WLAN nicht; dann muss der C6 einmal aktualisiert werden.
- **Touch-Ausrichtung** und **USB High-Speed-Audio** sind ungetestet.

## Selbst bauen

ESP-IDF **5.5.5** oder neuer (5.x) installieren, dann im Projektordner:

```
idf.py set-target esp32p4
idf.py build
```

Für den ESP32-S3 entsprechend `idf.py set-target esp32s3` (ESP-IDF ab 5.3).
