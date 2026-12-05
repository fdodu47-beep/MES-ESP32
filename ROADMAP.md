# Roadmap – MES Multi-Engine Synth

[Deutsch](ROADMAP.de.md) · **English**

As of: 2026-12-04 · current version: 0.12.0

Planned features, grouped by benefit. The order within each priority is a suggestion.
Finished items are ticked and marked with the version in which they were implemented.
Items in priorities 2 and 3 are suggestions.

## Priority 1 – next

- [ ] **Measure and optimise performance on the hardware**
  Measure all engines and factory sounds on the board with the performance log (0.8.0). Make engines that stay above
  85 % load or push the reserve below 4 ms more economical (voice count, filters, reverb).
  Done: USB clicks fixed (0.7.2), load display (0.7.2/0.7.3), performance log (0.8.0), first log analysed,
  Macro Osc "Additive" optimised, engine/effects split (0.8.1). Next: lower the idle load without voices
  (about 27 %), then Poly DCO, Mono 3-OSC and FM.
- [ ] **Bring up the control panel**
  Connect and test the 8Encoder and the display; open points: steps per detent, display rotation/inversion.
- [ ] **Build the enclosure** (Teko 363.8)
  Cut-outs, assembly and wiring as described in the README; then version 1.0.

## Priority 2 – next big feature

- [ ] **Modular engine – next steps**
  Sandboxed "formula" module for your own DSP expressions, more module types (delay, envelope follower, sequencer module), drag cables directly in the rack.
- [ ] **Audio input**
  1. USB audio input (the synth also appears as a speaker): DAW tracks through the synth's effects and an "Audio In"
     source in the modular engine, plus an envelope follower module. Needs clock-drift compensation between computer
     and synth.
  2. Analogue in/out with a codec board (WM8960 or ES8388) instead of separate DAC and ADC modules.
  3. Later: vocoder (8–12 bands) and a sampler (recordings in PSRAM as oscillator or granular source).
- [ ] **MIDI in/out via UART1** (GPIO 17/18, 31 250 baud), as 5-pin DIN or 3.5 mm TRS type A – same circuit, choice of
  socket only. Incoming notes like USB MIDI; outgoing sequencer/arpeggiator notes; optional software thru.
- [ ] **CV/gate (optional, for analogue gear and Eurorack)**
  - Simple first stage: clock/gate in and out (GPIO via transistor/voltage divider), so the sequencer can follow or
    drive external gear.
  - Full stage: 2 × CV out (pitch 1 V/oct, modulation) with an MCP4728 DAC and an op-amp, ±12 V via a small DC/DC
    converter, one-time calibration; 2 × CV in with an ADS1115 ADC and input protection (±10 V to 0–3.3 V).
  - Firmware: CV/gate as sources and destinations in the modular engine, sequencer and arpeggiator on the CV/gate
    outputs, external clock for the sequencer.
  - 3.5 mm mono jacks (Eurorack standard), clearly labelled to avoid confusion with TRS MIDI jacks.
- [ ] **Hardware outputs (optional)**
  I2S DAC (e.g. PCM5102A) for a line/headphone output alongside USB, MIDI DIN in/out via UART, Bluetooth LE MIDI.

## Done

- [x] Modular engine: 8 module slots, 17 module types, rack view with cables, adaptive voice count, 128 factory patches and patterns (0.12.0)

- [x] Sequencer with 32 steps, velocity/probability/ratchets per step and pattern chains; arpeggiator for all engines; layer/split; MIDI learn; notes as MIDI to the DAW; preset browser, random/variation; English factory names; SHA-256 check, trial run and rollback for updates over Wi-Fi (0.11.0)

- [x] Firmware update over Wi-Fi with update check, pattern banks per engine (128 factory patterns), English interface and documents (0.10.0)
- [x] Factory sounds on all 128 slots per engine, experimental sounds, Ambient & Drone engine with a generative part, version in the header (0.9.0)
- [x] FM engine (0.6.0), glide/slide for acid lines (0.5.0), arpeggio (Chiptune, 0.7.0)
- [x] 12 engines, preset banks, bank export/import, full backup, Bank Select (0.7.0)
- [x] Quick start guide (today `INSTALL.md`), firmware on branch `firmware` (0.7.1)
- [x] Versioning, changelog, feature list, roadmap (0.8.0)
