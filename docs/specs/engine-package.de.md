# Engine-Pakete (`.mesx`)

> Kopie zur Orientierung. Die maßgebliche Fassung liegt im Repo [doeklong-common](https://github.com/fdodu47-beep/doeklong-common/tree/main/specs).

Entwurf 0.1 · [English](engine-package.md)

Eine Engine ist eine Datei, kein Programm: Sie beschreibt, welche Bausteine aus [`mes-dsp`](https://github.com/fdodu47-beep/doeklong-common/tree/main/mes-dsp) wie verkabelt sind. MES-ESP32 und MES-VCV enthalten dieselben Bausteine als nativen Code und bauen den Graphen beim Laden eines Pakets zusammen.

## Aufbau eines Pakets

Ein Paket ist ein ZIP-Archiv mit der Endung `.mesx`.

| Datei | Inhalt | Pflicht |
| --- | --- | --- |
| `engine.json` | Graph, Makros, Metadaten, CPU-Angaben ([Schema](https://github.com/fdodu47-beep/doeklong-common/blob/main/schemas/mesx-engine.schema.json)) | ja |
| `presets/bank-0.json` | bis zu 128 Presets (Werte je Makro und Bausteinparameter) | ja |
| `patterns/bank-0.json` | bis zu 128 Patterns für den Step-Sequencer | nein |
| `demo.ogg` | kurzes Klangbeispiel für Weboberfläche und GitHub | nein |
| `README.md` | Beschreibung, Englisch, optional `README.de.md` | nein |
| `SHA256SUMS` | Prüfsummen aller anderen Dateien | ja |

## Felder von `engine.json`

| Feld | Bedeutung |
| --- | --- |
| `format` | Version dieses Paketformats; MES lädt nur bekannte Hauptversionen |
| `id`, `name`, `version`, `author` | Identität der Engine, `id` in umgekehrter Schreibweise, z. B. `doeklong.material-fm` |
| `requires.dsp` | Mindestversion von `mes-dsp` |
| `voices` | Stimmenzahl je Plattformprofil (`esp32s3`, `esp32p4-ws43`, `vcv`) |
| `nodes` | Bausteine mit `id`, `type` und Startwerten (`params`) |
| `wires` | Verbindungen `from` Ausgang `to` Eingang, optional `amount` (Modulationstiefe) |
| `macros` | bis zu 8 Makros, je eines pro Encoder; jedes steuert einen oder mehrere Parameter mit Bereich und Kurve |
| `cpu` | vom Editor berechnete Kosten pro Stimme und Fixkosten in CU (siehe [Bausteine](blocks.de.md)); nur zur Information |

Siehe [`examples/material-fm/engine.json`](https://github.com/fdodu47-beep/doeklong-common/blob/main/examples/material-fm/engine.json).

## Laden und Prüfen

MES lädt eine Engine nur, wenn alle Prüfungen bestehen; sonst bleibt die bisherige Engine aktiv, und die Weboberfläche zeigt den Grund.

1. **Hochladen:** `.mesx` über die Weboberfläche (ESP32) oder per Dateidialog (VCV).
2. **Integrität:** SHA-256 aller Dateien gegen `SHA256SUMS` prüfen, wie beim OTA-Update.
3. **Version:** `format` und `requires.dsp` gegen die eingebaute Bibliothek prüfen; ein unbekannter Baustein bricht mit seinem Namen ab.
4. **Graph:** keine offenen Pflicht-Eingänge, keine Rückkopplung ohne Verzögerungsglied, jeder Makro-Parameter existiert.
5. **CPU:** Kosten aus der Bausteinliste des Geräts neu berechnen (nie der Angabe im Paket vertrauen). Über dem Budget reduziert das Gerät die Stimmenzahl und meldet das; unter einer Stimme bricht das Laden ab.
6. **Aufbau:** Bausteine im Speicher anlegen, Presets und Patterns in die Bank übernehmen.
7. **Umschalten:** am Blockende mit kurzem Ausblenden (etwa 10 ms), damit es nicht knackt.

## Speicherort

| Gerät | Ort |
| --- | --- |
| MES mini (ESP32-S3) | LittleFS im Flash |
| MES pro (ESP32-P4, Waveshare 4,3") | microSD-Karte |
| MES-VCV | Benutzerordner des Plugins |

## Offene Punkte

- Sollen Werks-Engines auch als `.mesx` mitgeliefert werden, damit sie in VCV identisch sind?
- Eigener grafischer Editor in MES-VCV oder Bearbeitung über die Modular-Engine der Weboberfläche?
