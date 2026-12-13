# VCV → MES converter (vcv2mes)

> Copy for reference. The authoritative version lives in the [doeklong-common](https://github.com/fdodu47-beep/doeklong-common/tree/main/specs) repository.

Draft 0.1 · [Deutsch](vcv2mes.de.md)

VCV patches built from standard modules can be converted automatically into `.mesx` engines. Since Rack 2, a `.vcv` file is a tar archive compressed with Zstandard that contains a `patch.json` with all modules, parameter values and cables.

## Decisions

- MES is licensed GPL-3.0-or-later, so DSP code of the VCV Fundamental modules may be ported directly into `mes-dsp`; imported patches sound practically identical in MES-VCV.
- `mes-dsp` uses the VCV voltage conventions (see [blocks](blocks.md)), so cables and modulation depths need no conversion, also when exporting an MES engine as `.vcv`.
- For the ESP32 a thin compatibility layer replaces the Rack SDK helpers (`rack::dsp`, SIMD types such as `float_4` as scalar versions).

## Process

1. Unpack `.vcv` and read `patch.json`.
2. Map each module to an MES block using the table below and convert parameter values.
3. `MIDI-CV` becomes the note and gate input; its polyphony sets the voice count. `Audio` becomes the output.
4. Take over cables; feedback loops automatically get a delay element.
5. Report: list and skip unsupported modules, compute CPU cost per platform profile.

The converter runs as an import function in the DoeKlong VCV plugin and additionally in the browser in the MES web interface (drop a patch, download a `.mesx`), without local installation.

## Mapping VCV Fundamental → MES

| VCV module | MES block (port) | Light variant | Note |
| --- | --- | --- | --- |
| VCO | `osc.vco` | `osc.va` | |
| WT VCO | `osc.wtvco` | `osc.wavetable` | take the wavetable from the patch assets |
| VCF | `filter.vcf` | `filter.ladder` | original with oversampling, expensive on the S3 |
| VCA, VCA-1 | `amp.vca` | – | |
| ADSR | `env.adsr` | – | |
| LFO | `mod.lfo` | – | |
| Noise | `osc.noise` | – | |
| Random | `gen.random` | – | |
| VC Mixer, Mixer | `mix.mixer` | – | new block |
| Delay | `fx.delay` | – | new block, buffer in PSRAM |
| SEQ3 | `seq.step` | – | becomes MES patterns, new block |
| Quantizer | `util.quantizer` | – | new block |
| MIDI-CV | engine input | – | sets the voice count |
| Audio | engine output | – | |
| Scope, Notes | – | – | ignored |
