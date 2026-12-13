# Block list and CPU profiles

> Copy for reference. The authoritative version lives in the [doeklong-common](https://github.com/fdodu47-beep/doeklong-common/tree/main/specs) repository.

Draft 0.1 · [Deutsch](blocks.de.md)

## Conventions

- Signals follow VCV Rack: 1 V/octave pitch, envelopes 0–10 V, audio ±5 V, gates 0/10 V. Cables and modulation depths therefore need no conversion between MES and VCV.
- Blocks may exist in two variants: a **port** (faithful to a VCV Fundamental module, GPL-3.0) and a **light** variant (own implementation for the ESP32-S3). The loader picks the variant per device according to its CPU profile.

## CPU unit (CU)

Basis for the ESP32-S3: 48 kHz, audio block of 32 samples = 667 µs; 70 % of one core for audio ≈ 467 µs per block. **1 CU = 1 % of that ≈ 4.7 µs per block, about 35 cycles per sample at 240 MHz.**

Budget per engine on MES mini: **75 CU**; 25 CU stay reserved for the global effects. Engine cost = voices × cost per voice + fixed cost.

## Blocks of mes-dsp 1.0

Costs are **estimates for the `esp32s3` profile** and must be measured with the performance log of the web interface. Profiles `esp32p4-ws43` and `vcv` get their own column once measured.

| Block | Purpose | Main parameters | Cost (CU) |
| --- | --- | --- | --- |
| `osc.va` | analog oscillator (PolyBLEP), light | wave, pw, detune | 1 |
| `osc.vco` | port of Fundamental VCO | as VCO | to be measured |
| `osc.wavetable` | wavetable oscillator, light | table, position | 1 |
| `osc.wtvco` | port of Fundamental WT VCO | as WT VCO | to be measured |
| `fm.op` | FM operator (sine, feedback) | ratio, level, feedback | 0.6 |
| `osc.noise` | white/pink noise | color | 0.3 |
| `filter.svf` | multimode filter 12 dB | cutoff, reso, mode | 1 |
| `filter.ladder` | ladder filter 24 dB, light | cutoff, reso, drive | 3.5 |
| `filter.vcf` | port of Fundamental VCF (oversampling) | as VCF | to be measured, expensive |
| `filter.diode` | 303-style diode filter | cutoff, reso, accent | 4 |
| `env.adsr` | envelope | a, d, s, r | 0.3 |
| `mod.lfo` | LFO, also sample & hold | rate, shape, sync | 0.2 |
| `amp.vca` | amplifier | level, cv | 0.2 |
| `mix.mixer` | mixer (VC Mixer, Mixer) | levels | to be measured |
| `phys.karplus` | Karplus-Strong string | damping, brightness | 1.5 |
| `phys.resonator` | modal resonator (glass/wood/metal) | material, decay | 5 |
| `gen.random` | random source for generative parts | density, seed | 0.2 |
| `seq.step` | step sequencer (becomes MES patterns) | steps, gate, pitch | to be measured |
| `util.quantizer` | quantizer | scale, root | to be measured |
| `fx.delay` | delay, buffer in PSRAM | time, feedback, mix | to be measured |
| `fx.drive` | saturation (global) | amount, tone | 1.5 |
| `fx.chorus` | chorus (global) | rate, depth, mix | 4 |
| `fx.reverb` | reverb (global) | size, damping, mix | 15 |

## Platform profiles

| Profile | Device | Variants |
| --- | --- | --- |
| `esp32s3` | MES mini, ESP32-S3-DevKitC-1 N16R8 | light |
| `esp32p4-ws43` | MES pro, Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 | ports |
| `vcv` | MES-VCV in VCV Rack | ports |
