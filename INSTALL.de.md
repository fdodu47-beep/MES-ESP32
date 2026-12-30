# MES – Installation (ESP32-S3 DevKitC-1 N16R8)

**Deutsch** · [English](INSTALL.md)

Für den ersten Test brauchst du nur das Board und ein USB-C-**Datenkabel** (reine Ladekabel funktionieren nicht). Display und Drehregler können später dazukommen; die Firmware erkennt sie beim Start automatisch.

## Was liegt wo

| Datei | Wozu |
|---|---|
| `esp32-usb-synth-komplett.bin` | Die komplette Firmware (Bootloader, Partitionen, Programm) in einer Datei, wird an Adresse **0x0** geflasht. Download: auf GitHub unter **[Releases](https://github.com/fdodu47-beep/MES-ESP32/releases/latest)** (neueste Version) oder im Branch **`firmware`**. |
| `esp32_usb_synth.bin` | Nur das Programm, für das **Update über WLAN** (siehe unten); ebenfalls unter Releases |
| `VERSION.txt` (Branch `firmware`) | Von welchem Stand die Firmware ist |
| `docs/webinterface-vorschau.html` | Die Weboberfläche zum Ausprobieren im Browser, ganz ohne Board |
| `README.de.md` | Alles im Detail: Engines, Presets, Sequencer, Panel, Gehäuse, Fehlersuche |


## 1. Flashen (einmalig, ca. 2 Minuten)

1. Board in den **Download-Modus** bringen: **BOOT** gedrückt halten, kurz **RST** drücken, **BOOT** loslassen.
2. Die Buchse **„USB“** mit dem Rechner verbinden. So brauchst du keinen Treiber.
   *(Alternativ geht auch die Buchse „COM“ ohne BOOT/RST; Windows lädt dafür meist automatisch einen Treiber.)*
3. In **Chrome oder Edge** den Espressif-Flasher öffnen: <https://espressif.github.io/esptool-js/>
4. Baudrate **921600**, auf **Connect** klicken und den Port „USB JTAG/serial debug unit“ (bzw. „USB-Enhanced-SERIAL“ an der COM-Buchse) wählen.
5. Bei **Flash Address** `0x0` eintragen, `esp32-usb-synth-komplett.bin` auswählen und auf **Program** klicken.
6. Wenn „Leaving…“ erscheint, einmal **RST** drücken.

Hat das Board vorher eine andere Firmware, vorher einmal **Erase Flash** klicken.

## 2. Erster Start

- Das Kabel an der Buchse **„USB“** lassen bzw. umstecken. Der Rechner erkennt **„MES“** als Soundkarte (48 kHz) und als MIDI-Gerät.
- Im Audio-Programm bzw. in der DAW „MES“ als Eingang wählen, um den Synth zu hören.

## 3. Weboberfläche

1. Mit dem WLAN **„MES-XXXX“** verbinden, Passwort **`synth1234`**. `XXXX` sind die letzten 4 Hex-Stellen der MAC-Adresse, z. B. „MES-129C“; so lassen sich mehrere Geräte bei der Erstinbetriebnahme auseinanderhalten. Der Name steht auch im Startprotokoll über die COM-Buchse.
2. Im Browser **http://192.168.4.1** öffnen.
3. Auf der Tastatur spielen oder einen Sequencer-Pattern starten. Der Ton kommt über USB am Rechner an. Für einen ersten Eindruck: **⚙ Einstellungen → Demo** spielt vier Songs live (auch als WAV aufnehmbar).
4. Über das **Zahnrad (⚙ Einstellungen)** kannst du das Board in dein Heimnetz bringen. Danach ist es unter **http://mes-xxxx.local** erreichbar (z. B. http://mes-129c.local, Kennung wie beim Access Point, kleingeschrieben). Mit nur einem Gerät im Netz geht auch **http://mes.local**; bei mehreren Geräten ist dieser Kurzname nicht eindeutig.

## 4. MIDI

- **Program Change** 0–127 wählt den Klang in der aktuellen Bank.
- **CC0 (Bank Select)** 0–12 wählt die Engine/Bank, **CC3** schaltet die Engine direkt um.
- Ohne Rechner: der **BOOT**-Taster springt zum nächsten Klang.
- **MIDI-Buchsen** (mit [MIDI-Modul](docs/MIDI.de.md)): IN funktioniert sofort. Noten an OUT und Thru schaltest du in der Weboberfläche unter „Arpeggiator & Spielhilfen“ ein.

## Spätere Updates über WLAN

Ab Version 0.10.0 brauchst du für Updates kein Kabel mehr: **⚙ Einstellungen → Firmware-Update**.
- **Nach Update suchen** fragt bei GitHub nach einer neueren Version und spielt sie auf Wunsch direkt ein (der Rechner braucht dafür Internet).
- Oder **Datei wählen** und `esp32_usb_synth.bin` bzw. `esp32-usb-synth-komplett.bin` auswählen, dann **Installieren**.
- Presets, Patterns und WLAN bleiben erhalten. Klappt etwas nicht, startet die bisherige Firmware.
- Die Firmware wird mit SHA-256 geprüft, vorher wird eine Komplettsicherung heruntergeladen. Ab 0.11 läuft neue Firmware zuerst auf Probe; startet sie nicht stabil, kehrt der Synth von selbst zur bisherigen zurück (dafür 0.11 einmal per Kabel flashen).

Flashen per Kabel (Schritt 1) löscht dagegen immer den ganzen Speicher. Vorher unter **Bänke → Komplettsicherung herunterladen** sichern.

## Sprache

Die Oberfläche startet auf Englisch. Unter **⚙ Settings → Language / Sprache** auf **Deutsch** umstellen; die Wahl merkt sich der Browser.

## Leistung prüfen

Oben in der Kopfzeile zeigt **„CPU x % · Reserve y ms“**, wie stark der Synth ausgelastet ist. Normal sind eine
Reserve um 8 ms und eine CPU-Last unter 85 %. Für eine genaue Auswertung unter **⚙ Einstellungen → Leistungsprotokoll**
„Aufzeichnen“ einschalten, die Klänge spielen und danach **Herunterladen (CSV)** klicken. Die Datei kann man in Excel
öffnen oder zur Auswertung weitergeben.

## Wenn etwas hakt

| Problem | Lösung |
|---|---|
| Browser findet keinen Port | Datenkabel verwenden, Download-Modus (BOOT halten, RST drücken) wiederholen, anderen USB-Anschluss am Rechner probieren |
| Rechner erkennt „MES“ nicht | Kabel steckt an „COM“ statt „USB“, oder nach dem Flashen fehlte das RST |
| WLAN „MES-XXXX“ taucht nicht auf | Einmal RST drücken und 10 Sekunden warten |
| Knackser | Puffer in der DAW vergrößern, testweise Delay auf 0 |

Bei Problemen hilft ein Foto vom Board oder die Meldung aus dem Flasher-Fenster, z. B. in einem Issue auf GitHub.
