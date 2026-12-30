# Features – MES Multi-Engine Synth

[Deutsch](FEATURES.de.md) · **English**

As of: 2026-12-15 · Version 0.26.0

Synthesizer on the ESP32-S3 with fourteen switchable sound engines, USB audio, USB MIDI and a web interface over Wi-Fi.
What changed when is in `CHANGELOG.md`; what is planned is in `ROADMAP.md`. Technical details of each engine are
in `README.md`.

## Sound generation

| Feature | Description |
|---|---|
| **14 engines** | Poly VA, Mono 3-OSC, Acid Bass, Poly DCO, FM 4-OP, Drums, String Machine, Wavetable, Macro Osc, Strings & Mallets, Organ, Chiptune, Ambient, Modular. Switch in the web interface, on the panel, via MIDI CC 3 or by loading a preset. |
| **Effects** | Drive, chorus (I / II / I+II), stereo ping-pong delay up to 0.75 s, reverb (Freeverb principle); shared by all engines. Chorus, delay and reverb can be switched off globally (for external effects units); the reverb also has an economy mode with half the CPU time. The effects run on the second processor core. |
| **Ambient & drone** | Self-moving soundscapes (drift, filter motion, texture, comb filter, shimmer, hold) and a generative part that plays its own notes of a scale around the held note. |
| **Playing aids** | Velocity sensitivity, pitch bend range, mod wheel, sustain pedal, glide/slide in the mono engines, arpeggio in Chiptune. Selectable voice count (all/4/2/1); with 1–2 voices higher sound quality in Poly VA, FM and Poly DCO. |
| **Modular engine** | 8 module slots with 17 module types (VCO, noise, filters, VCA, ADSR, LFO, mixer, S&H, slew, quantizer, wavefolder, comb/Karplus, ring mod, clock divider, attenuverter), patched with cables in a rack view; the voice count adapts to the patch size; patches are presets. |
| **Arpeggiator** | For all engines: up, down, up/down, random, as played, chord; 1/4–1/32 with triplets, 1–4 octaves, gate, latch; follows the sequencer tempo or MIDI clock. |
| **Layer & split** | Second sound from any preset of another engine, stacked or below a split point, with its own octave and level. |

## Presets and patterns

| Feature | Description |
|---|---|
| **Preset banks** | One bank with 128 slots per engine (1792 in total), all filled with factory sounds, including experimental sounds per engine ("Exp …"); loudness-matched; English names. |
| **Preset browser** | All presets with search, categories and favourites; random sound and variation for the active engine. |
| **Banks dialog** | Export and import a bank as a file, full backup of all banks and patterns, restore. |
| **Step sequencer** | Up to 32 steps, chords, accent, tie/slide, velocity, probability and ratchets per step, swing, gate, length, drum view, pattern chains with repeats, pattern change at the end of the cycle, follows the DAW's MIDI clock. |
| **Pattern banks** | 128 patterns per engine (1792 in total), all filled with factory patterns that suit the engine, each with a matching factory sound; your own patterns overwrite the slot. |

## Connections and operation

| Feature | Description |
|---|---|
| **USB audio** | UAC2 sound card (48 kHz, 16 bit, stereo), appears as recording source "MES"; driverless on Windows, macOS and Linux. |
| **USB MIDI** | Notes, velocity, pitch bend, mod wheel, sustain, CCs for all controls, MIDI learn, Bank Select (CC 0) + Program Change, MIDI clock/start/stop; sequencer and arpeggiator notes can be sent to the computer. |
| **Web interface** | Over Wi-Fi (own access point "MES-XXXX" or home network, http://mes-xxxx.local or http://mes.local; XXXX = device ID from the MAC address): a panel per engine, engine and preset choice in the header, separate views for synth, effects, arpeggiator & play aids and sequencer (each can be opened in its own window), presets, sequencer, keyboard (also via computer keyboard). English (default) or German (⚙ → Language / Sprache). |
| **Firmware update over Wi-Fi** | Update check on GitHub and installation directly from the web interface or from a file; two app partitions, if anything fails the previous firmware keeps running; SHA-256 check, only MES firmware for the matching chip (ESP32-S3 or ESP32-P4), automatic backup beforehand, trial run with automatic rollback; presets, patterns and Wi-Fi are kept. |
| **Control panel (optional)** | M5Stack 8Encoder and 1.3" ST7789 display, detected automatically at start-up. High-contrast display with a large view of the knob being turned; colours can be inverted and the display rotated by 180° from the web interface. Boot screen with the DoeKlong logo and the firmware version. |
| **MES-Swarm** | Several MES devices over radio (ESP-NOW without router, or UDP in the shared Wi-Fi) on a shared clock: the leader sets tempo, start/stop and position, spreads live notes (round robin, layer, split) and can control preset, pattern and controls of the followers. MES mini (ESP-NOW and UDP) and MES pro (UDP, from 0.26.0). |
| **Swarm music** | Devices in the swarm answer each other's notes with their own voice: echo, harmony, counter-voice or rhythm, with probability, delay, octave and answer chains, in a shared key set by the leader and on the swarm clock grid. |
| **Demo songs** | ⚙ Settings → Demo: four pieces (Berlin School, progressive Goa, electro-dub, ambient, about 2½–3 minutes each) that the synth plays live with its own engines, split, sound changes and control moves. The output can be recorded over Wi-Fi and downloaded as WAV or compressed (Opus/AAC); optionally listen in the browser. |
| **Preview without device** | `docs/webinterface-vorschau.html` plays the real sound engine in the browser (WebAssembly). |

## Diagnostics

| Feature | Description |
|---|---|
| **Load display** | Header: CPU load, buffer reserve, dropouts; tooltip with engine, chorus, delay, reverb and rest share and longest block. |
| **Performance log** | Optional under ⚙ Settings: one entry per second with load (split into engine, chorus, delay, reverb and rest), reserve, voices, memory, engine, preset and sequencer, plus events such as preset changes and control moves; download as CSV. An automatic performance test (about 7 minutes) plays idle, two sounds per engine and the sequencer by itself and downloads the log. |
| **Boot log** | Via the COM port (115200 baud): version, status, load and dropouts every 2 s. |
| **Version display** | Firmware version right in the header next to "MES", build time in the tooltip and under ⚙ Settings. |

## Build and installation

| Feature | Description |
|---|---|
| **Build in the cloud** | GitHub Actions builds firmware, PC tests and web preview; the finished firmware is on branch `firmware`. |
| **Flashing in the browser** | One file at address 0x0, no installation (Chrome/Edge); instructions in `INSTALL.md`; downloads under Releases. Afterwards updates over Wi-Fi. |
| **Audio demo** | `docs/MES-demo-sounds.mp3`: four factory patterns with their sound per engine. |
| **Enclosure** | Concept for the Teko 363.8 with cut-outs, assembly and wiring in the README and in `docs/gehaeuse-konzept.xlsx`; 3D-printed case with STL files in `case/stl/` (parametric, `case/mes_case.scad`); mini case for the bare DevKitC (`case/mes_mini.scad`) flat minimal case for the MES pro (`case/mes_pro.scad`) and sloped console for the MES pro with the 8Encoder, MIDI and audio jacks (`case/mes_console.scad`), all also as 3MF with the filaments already assigned (`case/3mf/`); DoeKlong logo engraved. |
