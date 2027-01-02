# Roadmap – MES Multi-Engine Synth

[Deutsch](ROADMAP.de.md) · **English**

As of: 2026-12-30 · current version: 0.26.0

Planned features, grouped by benefit. The order within each priority is a suggestion.
Finished items are ticked and marked with the version in which they were implemented.
Items in priorities 2 and 3 are suggestions.

## Priority 1 – next

- [ ] **Measure and optimise performance on the hardware**
  Measure all engines and factory sounds on the board with the performance log (0.8.0). Make engines that stay above
  85 % load or push the reserve below 4 ms more economical (voice count, filters, reverb).
  Done: USB clicks fixed (0.7.2), load display (0.7.2/0.7.3), performance log (0.8.0), first log analysed,
  Macro Osc "Additive" optimised, engine/effects split (0.8.1), idle load lowered and load split by chorus, delay
  and reverb (0.18.0, stages 0 and 1), automatic performance test (0.20.0), load spikes on Modular/engine change
  removed, faster organ, effects can be switched off, economy reverb, voice limit with quality mode (0.21.0), effects on the second core
  (0.22.0), saving tricks (0.24.0, approach from analysing another port, no code taken over): inaudible parts are not
  calculated (silent oscillators, chorus at mix 0), expensive control values only when they change, LFO modulation in
  Mono 3-OSC per block, Macro Osc in IRAM, on the P4 all remaining engines too (no cold start after an engine
  change; measured on S3 and P4: on the S3 the extra IRAM brought hardly any gain). Next: possibly split an engine's voices across both cores,
  then stage 2 (fast exp2 approximation for all engines, Poly DCO, Mono 3-OSC and FM).
- [ ] **Bring up the control panel**
  Connect and test the 8Encoder and the display; open points: steps per detent, display rotation/inversion.
- [ ] **Build the enclosure** (Teko 363.8)
  Cut-outs, assembly and wiring as described in the README; then version 1.0.
- [x] **Demo songs** (0.23.0) – four songs in different genres played live by the synth (⚙ Settings → Demo), output downloadable as WAV or compressed.

## New platform – ESP32-P4 with 4.3" touch display (planned)

- [ ] **Port to the Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3** – the ESP32-S3 stays supported (one code base, two
  firmware files).
  - Why: dual-core RISC-V at 400 MHz instead of 240 MHz (headroom for heavy engines and the modular engine), 480 × 800
    IPS touch display, 32 MB PSRAM, 32 MB flash, USB 2.0 high speed, onboard audio codec (ES8311) with microphones.
  - Checked: one of the two USB-C ports is wired to the ESP32-P4's USB OTG 2.0 high-speed interface; the other one is
    USB-to-UART for flashing. Device mode (USB audio/MIDI to the computer) still has to be verified on the board.
  - Wi-Fi runs through the ESP32-C6 co-processor (SDIO) – web interface and update over Wi-Fi have to be adapted.
  - New on-device interface for the touch screen in landscape: engine panel, modular rack with cables, sequencer
    grid, preset browser, play aids. The 8Encoder can still be connected via I²C (40-pin header, GPIO 7/8) for
    hands-on knobs.
  - Audio: the board only has a speaker header, no headphone/line jack. Analogue output therefore stays an extension
    (DAC/codec board); USB audio remains the main output.
- [ ] **Re-evaluate the hardware extensions for the P4 version**: separate SPI display and codec board are probably
  no longer needed; MIDI, CV/gate and audio input are planned on the free pins of the 40-pin header.

## Priority 2 – next big feature

- [ ] **Modular engine – next steps**
  Sandboxed "formula" module for your own DSP expressions, more module types (delay, envelope follower, sequencer module), drag cables directly in the rack.
- [ ] **Voice Character (analogue-style variation per voice)**
  Every voice gets its own fixed offset for pitch, cutoff, resonance, envelope and level, plus a slow drift. One
  global "Character" control sets the amount, a random button rolls new offsets. Chords and pads sound wider and less
  sterile. Costs hardly any CPU time, because the offsets are only calculated at note-on or in the slow control rate,
  not per sample. Saved in the preset, 0 % switches it off completely. Most useful for Poly VA, Poly DCO, String
  Machine and Wavetable. Later idea: "voice aging" and fixed voice personalities.
- [ ] **Macro Osc – more models**
  New models such as wave terrain, phase distortion, speech, particles and grain cloud. Basis is only the original
  macro oscillator source under the MIT licence (no code from GPL ports, otherwise the whole firmware would have to
  be GPL). Needs about 380 KB of flash for wavetables; on the MES mini probably only 2–4 voices for these models.
  A larger task.
- [ ] **Audio input**
  1. USB audio input (the synth also appears as a speaker): DAW tracks through the synth's effects and an "Audio In"
     source in the modular engine, plus an envelope follower module. Needs clock-drift compensation between computer
     and synth.
  2. Analogue in/out with a codec board (WM8960 or ES8388) instead of separate DAC and ADC modules.
  3. Later: vocoder (8–12 bands) and a sampler (recordings in PSRAM as oscillator or granular source).
     Part of the sampler: a USB drive mode, switched on at the device or in the web interface, in which the MES
     appears on the computer as a drive for copying samples (and optionally patches and firmware). Start on the
     MES pro with the microSD slot (the card can also go straight into the computer); on the MES mini only about
     9 MB of flash would be free (estimated). A separate mode because writing can interrupt the sound briefly and
     computer and MES must not write at the same time; normal audio and MIDI stay unchanged. Needs a changed
     partition layout, so one flash over cable. Firmware updates and bank export/import already work over Wi-Fi.
- [ ] **MIDI in/out via UART1** (GPIO 17/18, 31 250 baud), as 5-pin DIN or 3.5 mm TRS type A – same circuit, choice of
  socket only. Incoming notes like USB MIDI; outgoing sequencer/arpeggiator notes; optional software thru.
  Hardware draft (schematic, stripboard, parts list): [docs/MIDI.md](docs/MIDI.md).
- [ ] **CV/gate (optional, for analogue gear and Eurorack)**
  - Simple first stage: clock/gate in and out (GPIO via transistor/voltage divider), so the sequencer can follow or
    drive external gear.
  - Full stage as an add-on board (draft: [docs/CV-GATE.md](docs/CV-GATE.md)): 4 × CV out with MCP4728 and TL074
    (CV 1/2 0–10 V for pitch 1 V/oct, CV 3/4 ±5 V), 4 × gate out (GPIO4–7), 2 × CV in ±10 V with ADS1115,
    2 × gate in (GPIO15/16); powered via USB with a DC/DC converter or Eurorack ±12 V; built on perfboard, one-time
    calibration with multiturn trimmers.
  - Firmware: CV/gate as sources and destinations in the modular engine, sequencer and arpeggiator on the CV/gate
    outputs, external clock for the sequencer.
  - 3.5 mm mono jacks (Eurorack standard), clearly labelled to avoid confusion with TRS MIDI jacks.
- [ ] **Hardware outputs (optional)**
  I2S DAC (e.g. PCM5102A) for a line/headphone output alongside USB, MIDI DIN in/out via UART, Bluetooth LE MIDI.

- [ ] **MES-Swarm: several MES devices linked**
  Shared clock over ESP-NOW (no router); a leader spreads notes round robin, as layer or split across the other
  devices and remote-controls presets, parameters and patterns. No audio over radio.
  Protocol: [docs/specs/swarm-protocol.md](docs/specs/swarm-protocol.md).
  Done: implementation for the ESP32-S3 with settings in the web interface (0.15.0); MES pro over UDP in the shared
  Wi-Fi, since esp_hosted does not pass ESP-NOW through (0.26.0).
  Next: measure the clock deviation with two devices (record both USB outputs), also MES mini with MES pro, status on
  the displays, adjustable split ranges.
- [ ] **Swarm music: devices answer each other** (idea from the brainstorming)
  Several MES devices find each other over radio without a router. Each plays its own voice, listens to the notes of
  the others and answers with intervals and rhythms, so that a generative interplay emerges.
  Builds on MES-Swarm (radio, shared clock and groups exist). New would be:
  - a packet type with which every device reports the notes it plays (not only the leader);
  - a shared key and scale, set by the leader;
  - an answer logic per device: interval to the heard note (third, fifth, octave … within the scale), delay in steps
    (echo, canon, counter-rhythm), answer probability, density and rests, so the swarm does not run into constant fire;
  - controls in the web interface (character per device, e.g. "echo", "harmony", "counter-voice") and a start impulse
    from the leader or from a played note.
  Done: answer logic with echo, harmony, counter-voice and rhythm, probability, delay, octave, answer chains up to
  the third generation, shared key from the leader, settings in the web interface (0.19.0, ESP32-S3; ESP32-P4 from 0.26.0).
  Next: a start impulse from the leader (generative seed without a played note), density limit per bar, answers
  with their own engine or preset per device, test with three devices.
- [ ] **MIDI over Wi-Fi (network MIDI, RTP-MIDI)**
  The MES appears as a network MIDI device: notes, CC, clock and SysEx over Wi-Fi instead of or alongside the USB
  cable. Built into some operating systems, on others a free RTP-MIDI driver is needed; discovery via mDNS. The data rate
  is tiny and the latency usually a few milliseconds. Fits MES-Swarm (devices in the same network, also with a
  router or for the MES pro, where ESP-NOW may not be available). Optional, can be switched off in the web interface.
- [ ] **Audio over Wi-Fi (experimental, can be switched off, for testing)**
  Stream the synth output to the computer over Wi-Fi, as an addition to USB audio, not a replacement. Expect 20–50 ms
  of buffer because Wi-Fi fluctuates – too slow for live playing, but useful for listening along or recording.
  The radio costs CPU time that is already tight on the MES mini (risk of dropouts again); focus is therefore the
  MES pro. First step: test latency, dropouts and CPU load on both boards, then decide whether it stays.
- [ ] **MES as a controller for VCV Rack**
  Stage 1: controller mode, 8 encoders send MIDI CC 16–31 on channel 16 (mapping in VCV with MIDI-Map).
  Stage 2: module "MES Bridge" in the DoeKlong VCV plugin with SysEx feedback for the display.
  Stage 3: levels/scope from VCV on the display. Protocol: [docs/specs/sysex-protocol.md](docs/specs/sysex-protocol.md).
- [ ] **Engine packages (`.mesx`) and shared DSP library**
  Engines as data (graph of blocks), exchangeable between MES-ESP32 and VCV; DSP blocks from the repository
  `doeklong-common` as a submodule. Specification: [docs/specs/engine-package.md](docs/specs/engine-package.md).
- [ ] **Audio extension MES pro**
  Line out (PCM5102A) and line in (PCM1808) on the P4: [docs/AUDIO-EXTENSION.md](docs/AUDIO-EXTENSION.md).
- [ ] **MES Rack: box with plug-in ESP32 compute cards** (low priority, concept: [docs/RACK.md](docs/RACK.md))
  Main card with USB, web interface, sequencer and mixer, plus slots for compute cards (each card renders whole tracks,
  voices or one effect, never inside a voice) and expansion cards (MIDI, audio, controls, CV/gate).
  Audio as an I2S TDM chain with a shared clock, control over SPI using MES-Swarm packets. Staged plan, each step only
  after approval:
  1. Spread voices onto S3 core 0 as well and measure the MES pro with the performance test.
  2. I2S driver with TDM (also needed for the MES pro audio extension).
  3. Cable test with two S3 boards: clock, latency under 3 ms, 0 dropouts in one hour, note offset under 1 sample.
  4. If successful: "Rack" spec in doeklong-common, then draw the backplane and cards.

## Hardware extensions – drafts

| Document | Content |
|---|---|
| [docs/BASEBOARD.md](docs/BASEBOARD.md) | Prototype base board for ESP32-S3 and ESP32-P4 that all add-on boards plug into |
| [docs/MIDI.md](docs/MIDI.md) | MIDI in/out as DIN or TRS (3.3 V) |
| [docs/CV-GATE.md](docs/CV-GATE.md) | CV/gate module: 4 CV out, 4 gate out, 2 CV in, 2 gate in |
| [docs/AUDIO-EXTENSION.md](docs/AUDIO-EXTENSION.md) | Line out and line in for MES pro (ESP32-P4) |
| [docs/RACK.md](docs/RACK.md) | Concept: box with plug-in ESP32 compute cards (low priority) |
| [docs/ESP32-P4.md](docs/ESP32-P4.md) | MES on the Waveshare ESP32-P4 4.3" touch board (flashing, testing) |
| [docs/SHOPPING.md](docs/SHOPPING.md) | Shopping list |

## Done

- [x] Modular engine: 8 module slots, 17 module types, rack view with cables, adaptive voice count, 128 factory patches and patterns (0.12.0)

- [x] Sequencer with 32 steps, velocity/probability/ratchets per step and pattern chains; arpeggiator for all engines; layer/split; MIDI learn; notes as MIDI to the DAW; preset browser, random/variation; English factory names; SHA-256 check, trial run and rollback for updates over Wi-Fi (0.11.0)

- [x] Firmware update over Wi-Fi with update check, pattern banks per engine (128 factory patterns), English interface and documents (0.10.0)
- [x] Factory sounds on all 128 slots per engine, experimental sounds, Ambient & Drone engine with a generative part, version in the header (0.9.0)
- [x] FM engine (0.6.0), glide/slide for acid lines (0.5.0), arpeggio (Chiptune, 0.7.0)
- [x] 12 engines, preset banks, bank export/import, full backup, Bank Select (0.7.0)
- [x] Quick start guide (today `INSTALL.md`), firmware on branch `firmware` (0.7.1)
- [x] Versioning, changelog, feature list, roadmap (0.8.0)
