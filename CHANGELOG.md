# Änderungsprotokoll – MES Multi-Engine Synth

Die aktuelle Versionsnummer steht in der Datei `VERSION`. Sie wird in die Firmware übernommen und erscheint in der
Weboberfläche (⚙ Einstellungen), im Startprotokoll über die COM-Buchse und in `firmware/VERSION.txt`.

Schema: **Haupt.Neben.Korrektur**. Neue Funktionen erhöhen die mittlere Zahl, reine Fehlerbehebungen die letzte.
Bis zur fertig aufgebauten und getesteten Hardware (Panel, Gehäuse) bleibt die Hauptnummer 0.

## 0.8.0 – 03.12.2026
- **Versionierung:** Versionsnummer in der Datei `VERSION`, sichtbar in der Weboberfläche (⚙ und Tooltip auf „MES“),
  in `/api/state` und im Startprotokoll. Dazu dieses Änderungsprotokoll, `FEATURES.md` und `ROADMAP.md`.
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
- `LOSLEGEN.md`: Kurzanleitung für das ESP32-S3 DevKitC-1 N16R8 (Flashen, erster Start, WLAN, MIDI, Fehlersuche).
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
