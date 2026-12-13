# Konverter VCV → MES (vcv2mes)

> Kopie zur Orientierung. Die maßgebliche Fassung liegt im Repo [doeklong-common](https://github.com/fdodu47-beep/doeklong-common/tree/main/specs).

Entwurf 0.1 · [English](vcv2mes.md)

VCV-Patches aus Standard-Modulen lassen sich automatisch in `.mesx`-Engines umwandeln. Eine `.vcv`-Datei ist seit Rack 2 ein mit Zstandard komprimiertes tar-Archiv mit einer `patch.json`, die alle Module, Reglerwerte und Kabel enthält.

## Entscheidungen

- MES steht unter GPL-3.0-or-later. Damit darf der DSP-Code der VCV-Fundamental-Module direkt in `mes-dsp` übernommen werden; importierte Patches klingen in MES-VCV praktisch identisch.
- `mes-dsp` nutzt die VCV-Spannungskonventionen (siehe [Bausteine](blocks.de.md)). Kabel und Modulationstiefen passen dadurch ohne Umrechnung, auch beim Export einer MES-Engine als `.vcv`.
- Für den ESP32 ersetzt eine schlanke Anpassungsschicht die Rack-SDK-Funktionen (`rack::dsp`, SIMD-Typen wie `float_4` als skalare Versionen).

## Ablauf

1. `.vcv` entpacken und `patch.json` lesen.
2. Jedes Modul über die Tabelle unten einem MES-Baustein zuordnen, Reglerwerte umrechnen.
3. `MIDI-CV` wird zum Noten- und Gate-Eingang; seine Polyphonie bestimmt die Stimmenzahl. `Audio` wird zum Ausgang.
4. Kabel übernehmen; Rückkopplungen erhalten automatisch ein Verzögerungsglied.
5. Bericht: nicht unterstützte Module auflisten und überspringen, CPU-Kosten je Plattformprofil berechnen.

Der Konverter läuft als Importfunktion im DoeKlong-VCV-Plugin und zusätzlich im Browser in der MES-Weboberfläche (Patch hineinziehen, `.mesx` herunterladen), ohne lokale Installation.

## Zuordnung VCV Fundamental → MES

| VCV-Modul | MES-Baustein (Port) | Sparvariante | Hinweis |
| --- | --- | --- | --- |
| VCO | `osc.vco` | `osc.va` | |
| WT VCO | `osc.wtvco` | `osc.wavetable` | Wavetable aus den Patch-Assets übernehmen |
| VCF | `filter.vcf` | `filter.ladder` | Original mit Oversampling, teuer auf dem S3 |
| VCA, VCA-1 | `amp.vca` | – | |
| ADSR | `env.adsr` | – | |
| LFO | `mod.lfo` | – | |
| Noise | `osc.noise` | – | |
| Random | `gen.random` | – | |
| VC Mixer, Mixer | `mix.mixer` | – | neuer Baustein |
| Delay | `fx.delay` | – | neuer Baustein, Puffer im PSRAM |
| SEQ3 | `seq.step` | – | wird zu MES-Patterns, neuer Baustein |
| Quantizer | `util.quantizer` | – | neuer Baustein |
| MIDI-CV | Engine-Eingang | – | bestimmt die Stimmenzahl |
| Audio | Engine-Ausgang | – | |
| Scope, Notes | – | – | werden ignoriert |
