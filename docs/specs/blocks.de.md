# Bausteinliste und CPU-Profile

> Kopie zur Orientierung. Die maßgebliche Fassung liegt im Repo [doeklong-common](https://github.com/fdodu47-beep/doeklong-common/tree/main/specs).

Entwurf 0.1 · [English](blocks.md)

## Konventionen

- Signale folgen VCV Rack: Tonhöhe 1 V/Oktave, Hüllkurven 0–10 V, Audio ±5 V, Gates 0/10 V. Kabel und Modulationstiefen brauchen zwischen MES und VCV daher keine Umrechnung.
- Bausteine können zwei Varianten haben: einen **Port** (originalgetreu nach einem VCV-Fundamental-Modul, GPL-3.0) und eine **Sparvariante** (Eigenentwicklung für den ESP32-S3). Der Lader wählt die Variante pro Gerät nach dessen CPU-Profil.

## CPU-Einheit (CU)

Rechenbasis ESP32-S3: 48 kHz, Audioblock 32 Samples = 667 µs; 70 % eines Kerns für Audio ≈ 467 µs pro Block. **1 CU = 1 % davon ≈ 4,7 µs pro Block, etwa 35 Takte pro Sample bei 240 MHz.**

Budget pro Engine auf MES mini: **75 CU**; 25 CU bleiben für die globalen Effekte reserviert. Kosten einer Engine = Stimmen × Kosten pro Stimme + Fixkosten.

## Bausteine von mes-dsp 1.0

Die Kosten sind **Schätzwerte für das Profil `esp32s3`** und werden mit dem Leistungsprotokoll der Weboberfläche nachgemessen. Die Profile `esp32p4-ws43` und `vcv` bekommen nach dem Messen eine eigene Spalte.

| Baustein | Zweck | Wichtige Parameter | Kosten (CU) |
| --- | --- | --- | --- |
| `osc.va` | Analog-Oszillator (PolyBLEP), Sparvariante | wave, pw, detune | 1 |
| `osc.vco` | Port des Fundamental VCO | wie VCO | noch messen |
| `osc.wavetable` | Wavetable-Oszillator, Sparvariante | table, position | 1 |
| `osc.wtvco` | Port des Fundamental WT VCO | wie WT VCO | noch messen |
| `fm.op` | FM-Operator (Sinus, Feedback) | ratio, level, feedback | 0,6 |
| `osc.noise` | Rauschen weiß/rosa | color | 0,3 |
| `filter.svf` | Multimode-Filter 12 dB | cutoff, reso, mode | 1 |
| `filter.ladder` | Kettenfilter 24 dB, Sparvariante | cutoff, reso, drive | 3,5 |
| `filter.vcf` | Port des Fundamental VCF (Oversampling) | wie VCF | noch messen, teuer |
| `filter.diode` | 303-artiges Diodenfilter | cutoff, reso, accent | 4 |
| `env.adsr` | Hüllkurve | a, d, s, r | 0,3 |
| `mod.lfo` | LFO, auch Sample & Hold | rate, shape, sync | 0,2 |
| `amp.vca` | Verstärker | level, cv | 0,2 |
| `mix.mixer` | Mischer (VC Mixer, Mixer) | levels | noch messen |
| `phys.karplus` | Karplus-Strong-Saite | damping, brightness | 1,5 |
| `phys.resonator` | Modal-Resonator (Glas/Holz/Metall) | material, decay | 5 |
| `gen.random` | Zufallsquelle für generative Teile | density, seed | 0,2 |
| `seq.step` | Step-Sequencer (wird zu MES-Patterns) | steps, gate, pitch | noch messen |
| `util.quantizer` | Quantisierer | scale, root | noch messen |
| `fx.delay` | Delay, Puffer im PSRAM | time, feedback, mix | noch messen |
| `fx.drive` | Sättigung (global) | amount, tone | 1,5 |
| `fx.chorus` | Chorus (global) | rate, depth, mix | 4 |
| `fx.reverb` | Hall (global) | size, damping, mix | 15 |

## Plattformprofile

| Profil | Gerät | Varianten |
| --- | --- | --- |
| `esp32s3` | MES mini, ESP32-S3-DevKitC-1 N16R8 | Sparvarianten |
| `esp32p4-ws43` | MES pro, Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 | Ports |
| `vcv` | MES-VCV in VCV Rack | Ports |
