# MES – Multi-Engine Synth (ESP32-S3)

<img src="docs/doeklong-logo.svg" alt="DoeKlong" width="220">

[Deutsch](README.de.md) · **English**

Version **0.26.0** (see `VERSION`) · Features: `FEATURES.md` · Changes: `CHANGELOG.md` · Plans: `ROADMAP.md` · Installation: `INSTALL.md` · Shopping list: `docs/SHOPPING.md` · Firmware download: [Releases](https://github.com/fdodu47-beep/MES-ESP32/releases/latest) · Audio demo: `docs/MES-demo-sounds.mp3` (four factory patterns with their sound per engine, rendered with `test/demo_sounds.c`) · Demo songs: ⚙ Settings → Demo (see [Demo songs](#demo-songs))

**MES** is a synthesizer with **fourteen switchable sound engines** for the **ESP32-S3**:

- **Engines:** Poly VA, Mono 3-OSC (in the style of the classic mono synths of the 70s), Acid Bass (in the style of the bass machines of the 80s, with accent and slide), Poly DCO (in the style of the poly synths of the early 80s), FM 4-OP, Drums (synthetic drum kit), String Machine, Wavetable, Macro Osc (8 models), Strings & Mallets (physical modelling), Organ (drawbars + rotor), Chiptune, Ambient (drone textures with generative notes).
- **Presets:** one bank with **128 slots** per engine, all 128 filled with factory sounds (1792 in total, including experimental sounds "Exp …" per engine), loudness-matched. Export/import banks as files, full backup of all banks and patterns, MIDI Bank Select. The engine belongs to the preset and changes when it is loaded.

- **Audio over USB:** the synth appears as a USB sound card (UAC2, 48 kHz, 16 bit, stereo) and shows up in the DAW as recording source "MES".
- **MIDI over USB:** class-compliant USB MIDI device (notes, velocity, pitch bend, mod wheel, sustain, CCs, Bank Select, Program Change).
- **Step sequencer in the device:** up to 32 steps, chords, accent and tie (= slide for mono engines), velocity, probability and ratchets per step, pattern chains, swing, synchronised to the DAW via MIDI clock. **128 patterns per engine**, all filled with factory patterns that suit the engine's sound (bass lines, arpeggios, chords, pads, melodies, drum grooves, drones …). Drum view with instrument names.
- **Modular engine:** patch up to 8 modules with cables in the web interface; patches are ordinary presets (save, export, share), 128 factory patches.
- **Play aids:** arpeggiator for all engines, layer/split with a second engine, MIDI learn, sequencer/arpeggiator notes as MIDI to the DAW, preset browser with categories and favourites, random sound and variation.
- **Web interface over Wi-Fi:** a panel per engine, preset and pattern banks, sequencer grid, keyboard, Wi-Fi settings, load display and performance log, **English (default) or German** (⚙ → Language / Sprache). A **preview without device** with the real sound is available as an HTML file (see below).
- **Firmware update over Wi-Fi:** install new firmware right from the web interface, with update check on GitHub. Presets, patterns and Wi-Fi are kept.
- No driver needed on Windows 10/11, macOS and Linux.

Target hardware: **ESP32-S3-DevKitC-1-N16R8** (original by Espressif or compatible). Other S3 boards with PSRAM work too, see "Other boards".

> **Status:** the firmware builds cleanly in the cloud (GitHub Actions, ESP-IDF 5.4, TinyUSB 0.21), the sound generation is tested on the PC (`test/`). On the ESP32-S3 DevKitC-1 N16R8, USB audio, USB MIDI and the web interface run; the control panel and the enclosure are not tested yet.

---

## Sound generation

Choose the engine in the web interface, on the panel (page 5, encoder 7), via MIDI CC 3 or simply by loading a preset. Effects, drive and master apply to all engines.

| Engine | Structure |
|---|---|
| **Poly VA** | 8 voices, 2 oscillators (saw/square with PWM/tri/sine, PolyBLEP) + noise, resonant state-variable filter (LP/BP/HP), 2× ADSR, LFO to pitch and cutoff |
| **Mono 3-OSC** | monophonic (last-note priority, single trigger), 3 oscillators in footages 32'–2' with 6 waveforms each, osc 3 also as LFO ("Lo"), mixer with noise (drive = mixer overdrive), non-linear 24 dB cascade filter (2× oversampled, emphasis up to self-oscillation), filter and loudness contour (ADS + decay switch), keyboard control 0/⅓/⅔/1, glide (off/always/legato), modulation from osc 3 and noise to oscillators and/or filter, mod wheel = mod amount, slight oscillator drift |
| **Acid Bass** | monophonic, saw or square, resonant filter with 3-pole tap and high-pass in the feedback path, env mod, decay, accent (velocity ≥ 110: louder, short decay, filter "wah" that builds up over accent sequences), slide (legato notes glide, via tie in the sequencer), drive acts after the filter here |
| **FM 4-OP** | 8 voices, 4 operators with ratio + fine, level, waveform (sine/half/abs/quarter) and own ADSR, 8 algorithms (diagram in the interface), feedback on operator 4, velocity → modulators (brightness), LFO to pitch and volume |
| **Drums** | synthetic kit: kick (tune, decay, punch, click), snare (two tones + noise, snappy), clap, three toms, closed/open hi-hat (open is choked), cymbal (six inharmonic squares as in the analogue originals), rimshot, cowbell. Notes as in General MIDI: 36 kick, 37 rimshot, 38 snare, 39 clap, 41/45/48 toms, 42 closed hi-hat, 46 open, 49 cymbal, 56 cowbell |
| **String Machine** | 16 voices, registers 16'/8'/4' (strings = sawtooth, brass = square), shared tone filter, AR envelope, vibrato, ensemble with three delays offset by 120°, 4-stage phaser with feedback |
| **Wavetable** | 8 voices, 4 tables (analogue, formant, glass, digital) with 16 waves each, generated additively and band-limited at start-up, position via mod envelope and LFO, unison detune, sub sine, resonant low-pass |
| **Macro Osc** | 6 voices, 8 models (VA, wavefolder, FM 2-OP, formant/vowels, additive, chord, swarm, noise filter) with harmonics/timbre/morph, low-pass gate (percussive or sustained), envelope and LFO to timbre/morph. Inspired by modern macro oscillator modules, own code |
| **Strings & Mallets** | 8 voices, physical modelling: string (Karplus-Strong with pluck position and stiffness), marimba, vibraphone, bell, tube (modal synthesis with 6 resonators), hardness, position, damping, tremolo |
| **Organ** | 12 voices, 9 drawbars (16' to 1', 0–8 each), percussion 2nd/3rd (single trigger), key click, drive as overdrive, rotor effect with horn and bass rotor (slow/fast with ramp time, mod wheel switches) |
| **Chiptune** | 4 voices, pulse (PWM), 4-bit triangle, saw, noise (LFSR), pulse+triangle, ADSR, multimode filter, arpeggio (up, up+down), delayed vibrato, bitcrusher, sample rate divider |
| **Ambient** | 4 drone voices with up to 6 detuned oscillators each (sine → triangle → saw → noise band, continuous), stacking (octave, fifth, major, minor, sus), slow random motion of pitch, partials and filter, noise texture with crackle, comb filter on the lowest note, shimmer (fed back one octave up), attack/release up to 30 s, hold. **Generative:** while a key is held (or hold is on), the engine plays its own notes of a scale (major, minor, pentatonic, Dorian, Lydian, whole tone, fifths) around the held note |
| **Modular** | Up to 6 voices (fewer for large patches). 8 module slots, each with a module type, two inputs and three controls. Types: VCO (sine/triangle/saw/square, morphing, FM), noise, low-/high-/band-pass, VCA, ADSR, LFO (6 shapes), mixer, sample & hold, slew, quantizer (8 scales), wavefolder, comb/Karplus-Strong, ring mod, clock divider, attenuverter. Inputs: any module, note, gate, velocity, mod wheel, random per note, sixteenth clock. Patches are presets. |
| **Poly DCO** | 6 voices, sawtooth + pulse + sub oscillator at the same time, PWM from LFO/envelope/manual, noise, 4-step high-pass, 24 dB filter with envelope (normal/inverted), LFO and key tracking, one ADSR for filter and VCA (VCA optionally gate), triangle LFO with fade-in delay |

| Block | Details |
|---|---|
| Effects | Chain: chorus → delay → reverb. Chorus in the style of the poly synths of the early 80s (modes I, II, I+II, mono → stereo), stereo ping-pong delay (up to 0.75 s), reverb based on the Freeverb principle (room size, damping, mix; needs PSRAM) |
| Presets | **One bank with 128 slots per engine** (14 × 128 = 1792) in flash, all slots with factory sounds: 1–16 hand-tuned, 17–128 generated by `tools/gen_presets.py` from sound categories per engine (plus a block of experimental sounds "Exp …" each). Saving always goes to the bank of the current engine. The factory sounds are loudness-matched (`tools/normalize_presets.py`). |

The engine names are deliberately neutral; the originals are registered trademarks of their manufacturers.

## Sequencer

| Property | Details |
|---|---|
| Grid | up to 32 steps (shown as two pages of 16) × 25 notes (2 octaves from a freely selectable root note), several notes per step = chords |
| Per step | Accent (velocity 127 instead of 92), tie (the same note holds into the next step; a different note is triggered before the old one ends, mono engines then glide = slide), velocity (1–127), probability (%), ratchet (2–4 repeats within the step) |
| Pattern | Tempo 40–240 BPM, swing 0–50 %, gate (note length), length 1–32 steps; chain: next pattern and number of repeats; pattern change at the end of the cycle |
| Storage | **One bank with 128 patterns per engine** (14 × 128 = 1792). The pattern selection always shows the bank of the active engine. All slots have factory patterns: first the hand-written examples below, then patterns generated by `tools/gen_patterns.py` to suit the engine (e.g. Acid: acid lines; Drums: grooves from techno to Latin; Organ: comping; Ambient: drones and generative textures; plus a few experimental "Exp …" per engine). Each pattern brings a matching factory sound of the same engine, which is loaded with it if "with sound" is ticked. Your own patterns overwrite the factory slot. |
| Sync | Follows the DAW's MIDI clock automatically (24 ppqn); MIDI start/stop/continue control the sequencer. Without clock it runs at its own tempo. |

Hand-written example patterns (the first slots of their engine bank):

| Pattern | Tempo | Sound |
|---|---|---|
| Acid Line | 126 | Acid Classic (Acid Bass) |
| Berlin Arp | 118 | Pluck |
| Techno Bass | 130 | Sub Bass |
| House Stabs | 124 | Chord Stab |
| Ambient Pad | 80 | Warm Pad |
| Trance Gate | 138 | Trance Saw |
| Synthpop Bass | 112 | Saw Bass |
| Melodie | 100 | Square Lead |
| Acid Slide | 132 | Squelch (Acid Bass) |
| Mono Lead | 110 | Classic Lead (Mono 3-OSC) |
| Funk Mono | 104 | Funk Bass (Mono 3-OSC) |
| DCO Stabs | 120 | Poly Brass (Poly DCO) |
| Techno 909 | 130 | Kit 909 (Drums) |
| Electro 808 | 112 | Kit 808 (Drums) |
| House Groove | 124 | Kit 909 (Drums) |
| FM Keys | 96 | E-Piano (FM 4-OP) |
| String Pad | 84 | Ensemble Strings (String Machine) |

Operation: clicking or dragging in the grid sets or clears notes. Space starts/stops. To run in sync with the DAW, send MIDI clock to "MES" there; the sequencer then starts with the DAW at the same tempo.

## Hardware

- ESP32-S3-DevKitC-1-N16R8 (two USB-C ports)
- USB-C **data cable**
- Nothing else: the status LED (RGB) and the BOOT button are already on the board.

The two ports have different jobs:

| Port | Label | Job |
|---|---|---|
| UART | "UART" / "COM" | Flashing and log output |
| USB | "USB" | Audio + MIDI to the computer (after flashing) |

### Hardware extensions (drafts)

| Document | Content |
|---|---|
| [docs/BASEBOARD.md](docs/BASEBOARD.md) | Prototype base board for ESP32-S3 and ESP32-P4 that all add-on boards plug into |
| [docs/MIDI.md](docs/MIDI.md) | MIDI in/out as DIN or TRS (3.3 V) |
| [docs/PROTOBOARD.md](docs/PROTOBOARD.md) | Solder plan 4 × 6 cm perfboard: MIDI in/out and audio distribution for the console |
| [docs/CV-GATE.md](docs/CV-GATE.md) | CV/gate module: 4 CV out, 4 gate out, 2 CV in, 2 gate in |
| [docs/AUDIO-EXTENSION.md](docs/AUDIO-EXTENSION.md) | Line out and line in for MES pro (ESP32-P4) |
| [docs/RACK.md](docs/RACK.md) | Concept: modular box with plug-in ESP32 compute cards (not planned yet) |
| [docs/ESP32-P4.md](docs/ESP32-P4.md) | MES on the Waveshare ESP32-P4 4.3" touch board (flashing, testing) |
| [docs/SHOPPING.md](docs/SHOPPING.md) | Shopping list |

## Control panel: 8 encoders + display (optional)

Without the panel everything works via web and MIDI as before. Connections:

| Part | Connection on the DevKitC |
|---|---|
| **M5Stack Unit 8Encoder** (I²C, Grove cable) | red → **5V**, black → **GND**, yellow (SDA) → **GPIO1**, white (SCL) → **GPIO2** |
| **ST7789 display** (e.g. Waveshare 1.3" 240×240) | VCC → **3V3**, GND → **GND**, DIN → **GPIO11**, CLK → **GPIO12**, CS → **GPIO10**, DC → **GPIO9**, RST → **GPIO14**, BL → **GPIO13** |

The firmware detects at start-up what is connected. Pins, display size (240×240 or 240×320), direction and sensitivity can be changed in `menuconfig` under "MES Multi-Engine Synth → Bedienpanel". The panel display is currently in German.

**Operation**

| Action | Effect |
|---|---|
| Turn encoders 1–8 | Change the parameters of the current page (turn fast = bigger steps) |
| Press encoders 1–5 | Select the page. Pages 1–3 belong to the active engine (e.g. Poly VA: oscillators, filter, amp & LFO; Mono 3-OSC: oscillators, mixer & mod, filter & env), 4 effects, 5 preset & sequencer (engine selection on encoder 7) |
| Press encoder 6 / 7 | Previous / next preset |
| Press encoder 8 | Sequencer start/stop |
| Toggle switch | Fine adjustment (10× finer steps, display shows "FEIN") |

While a knob is turned the display shows a large view for 2.5 seconds: name, value in large type, a thick bar and all 8 knobs as columns below. If the display shows dark text on a light background, tick "Invert display colours" under "Arpeggiator & play aids" in the web interface. If the image is upside down, tick "Rotate display by 180°" there.

On page 5, encoders 1/2 select preset and pattern from the bank of the active engine (loaded after a short pause), 3–5 tempo, swing, gate. The LEDs light up in the page colour, the encoder being turned brighter, and with the sequencer running a dot of light moves along. All changes appear immediately in the web interface too.

**If something is off:** encoders react twice as fast → set "steps per detent" to 2. Wrong direction → "reverse direction". Wrong colours → toggle "invert colours". Picture upside down → "rotate display by 180°".

## Presets, banks and backup

- **Banks:** every engine has its own bank with 128 slots. The preset selection at the top of the web interface always shows the bank of the active engine; on the device, encoder 1 on page 5 browses the same bank, the BOOT button jumps to the next used slot.
- **Saving:** "Save" stores the current sound in the bank of its engine. A factory sound you overwrite reappears after the slot is erased.
- **Banks (button "Banks"):** choose a bank and **export** it as a `.json` file or **import** a bank file. The values are stored with parameter names, so banks stay readable after firmware updates. Slots with the same number are overwritten on import.
- **Full backup:** downloads all 13 preset banks and all patterns you saved yourself into one file (`MES-Sicherung-<date>.json`); "Restore backup" plays it back. Recommended before every flash by cable (which erases the memory). Backups up to 0.9.0 (64 pattern slots) end up in the Poly VA pattern bank when restored.
- **Pattern banks:** like the presets, 128 slots per engine; "Save" in the sequencer stores the pattern in the bank of the active engine.
- **Storage:** 1 MB flash (NVS) for presets, patterns and Wi-Fi data.

## Enclosure and assembly

A **sloped console enclosure** is ideal for the synth, the 8Encoder and the display: display and encoders are easy to see and use when seated. An overview with all dimensions and costs is also in `docs/gehaeuse-konzept.xlsx` (German).

### Suitable ready-made enclosures (Teko, series PULT-36 / PULT)

| Model | Outer size (W × D × H rear/front) | Suitability | Price approx. |
|---|---|---|---|
| **Teko 363.8** | 216 × 130 × 77/46 mm, front panel 1 mm aluminium | **Recommended:** plenty of room for 8Encoder, display and DevKitC, spare room for later buttons or jacks | €12–19 |
| Teko 104.9 (series PULT) | 215 × 130 × 77/40 mm, black | same size, black: looks good for a synth | approx. €14 |
| Teko 362.8 | 161 × 97 × 61/39 mm | compact but tight: the 8Encoder (128 mm) fills almost the whole width | €7–8 |

Sources (Germany/Europe): Reichelt (Teko 362/363, cheapest if you are ordering there anyway), Conrad/Völkner, Bürklin (also the black 104.9), TME, SOS electronic.

Alternative: a **3D-printed console enclosure** of about 180 × 95 mm, 32 mm high at the front and 58 mm at the back, 12° slope. Print it yourself, at a makerspace or via a printing service (JLC3DP, Craftcloud; approx. €10–25). The most elegant option is a front panel made as a black PCB with white silkscreen (e.g. JLCPCB).

### 3D-printed case (STL)

Ready-to-print files are in `case/stl/`, the parametric model in `case/mes_case.scad` (OpenSCAD). When the
dimensions in the `.scad` file change, GitHub re-renders the STL files automatically (workflow "Case STL", no
firmware build), and `tools/gen_3mf.py` builds the multi-colour 3MF from them (printer, process and filament settings in `tools/bambu_p1s_petg.json`, made by `tools/gen_bambu_profile.py` from the system profiles).

| File | Part | Printing |
|---|---|---|
| `MES-case-tray.stl` | bottom 156 × 94 mm, flat, height with panel 36 mm | upright, no supports |
| `MES-case-panel.stl` | top panel with display window and 8Encoder cut-out | face down, no supports |
| `MES-case-holders.stl` | holder bars: 2 × 8Encoder, 1 × display | flat |
| `MES-mini-all-black.stl` + `-white.stl` + `-orange.stl` (or `MES-mini-base.stl` + `MES-mini-lid-black/-white/-orange.stl`) | **mini case** 33.5 × 69.4 × 19 mm for an ESP32-S3 board of 28 × 63.3 mm (no display, no encoders), sliding lid without screws that clicks in place (thin sprung tongue with a catch and a grip lip); **three colours:** black case, white lettering and logo square, orange bottom bar (inlays 0.6 mm deep in the lid) | bottom upright, lid upside down with the top on the plate (already placed like that), so the inlays come out clean and the catch needs no support. Load the three files of a set **together** and answer "load as a single object with multiple parts" with yes, then give each part its filament (AMS) |
| **`case/3mf/MES-mini-3colour.3mf`** | **mini case, ready for AMS:** a complete project for the P1S (0.4 mm nozzle, 0.20 mm Standard) with the same three parts as one object and three PETG filaments already assigned (1 = black, 2 = white, 3 = orange) | open in Bambu Studio as a project, check that the objects list shows filaments 1, 2 and 3, map the filaments to your AMS slots when sending the print |
| `MES-pro-all-black.stl` + `-white.stl` + `-orange.stl` | **pro case (flat, minimal)** 121.2 × 73.6 × 15.3 mm for the Waveshare ESP32-P4 4.3" board: **one rigid shell** with 3 mm walls and a closed back, the glass lies flush in the rim (the rim stands 0.3 mm proud). The board goes in from the front and is held by 4 × M2.5 × 8 countersunk screws from the back into the threaded standoffs on the board. Openings for both USB-C ports, the TF card, the 40-pin header (ribbon cable), the microphones and vent slots; RESET, BOOT and POWER through three small push buttons (separate parts, printed with the shell). Labels USB, UART, SD, RST, BOOT, PWR engraved in the side walls next to the openings; logo and "MES pro" in white and orange on the back | back on the bed (already placed like that); no supports needed |
| **`case/3mf/MES-pro-3colour.3mf`** | **pro case, ready for AMS:** like the mini 3MF, a complete P1S project with three PETG filaments assigned | as for the mini 3MF |
| `MES-console-tray.stl` + `MES-console-panel-black.stl` + `-white.stl` + `-orange.stl` (or `case/3mf/MES-console-tray.3mf` + **`MES-console-panel-3colour.3mf`**) | **pro console, version 7 – draft, do not print yet** (`case/mes_console.scad`; the print files still hold version 5): 186 × 132 mm, 26 mm high at the front and 53 mm at the rear, for the ESP32-P4 4.3" board **and the 8Encoder**. Look "C": floating base, crisp corners, orange side cheeks, grey panel with a dark field round display and knobs, shadow gap between panel and tray, recesses for four rubber feet; the eight knobs sit centred under the display. The display goes in from the top: the glass lies in a pocket on a ledge, flush with the panel, and two bars pull the board down from behind (fits taken from a reference case that fits well). Display moved right, so the two USB-C panel extensions (USB, UART) fit on the left of the board; logo and name in the strip beside it. The panel covers the 8Encoder (knob, LED and switch holes, numbers 1–8 engraved) and holds it with two screwed bars, as the confirmed test piece. Rear wall: window for the connector plate (`case/connector_plate.scad`, 140 mm wide: MIDI IN/OUT as 5-pin DIN, AUDIO IN/OUT, USB, UART, a third USB-C socket HOST for USB devices such as a DC-coupled CV interface, power switch, labels inlaid in white, shelf for the MIDI perfboard; the plate is held by two ear screws into the frame and two screws from below into its shelf). Everything the case needs to know about this IO module is fixed in `case/io_interface.scad` (window, frame, screw positions, room behind the plate), so the IO module can be changed and reprinted on its own while tray and panel stay as they are. Floor: four posts for the PCM1808 module. Rounded edges; all screws cut their own thread (no heat-set inserts) | tray upright on its floor; panel face down (four colours) together with the holder bars; side cheeks outer face down |
| `MES-snap-test.stl` (or `case/3mf/MES-snap-test.3mf`) | **snap-fit test** for the console (`case/snap_test.scad`): a strip of panel that covers the 8Encoder, with holes only for the eight knobs, the nine LEDs and the fine switch and the numbers 1–8 engraved; two locating pins go into the unit's holes at the Grove end, and two bars across its back are screwed into posts with 4 × M3 × 10 that cut their own thread (no heat-set inserts). Pull off the knobs to fit it and push them back on afterwards | all parts already placed; no supports |
| `MES-case-all.stl` | all parts together, laid out (156 × 252 mm) | one build plate (A1/P1S/P2S), PETG/PLA |

Material PETG or PLA (ASA on an enclosed printer), 0.2 mm layers, 3–4 walls, 15–20 % infill. The engraving "MES"
and the DoeKlong logo (0.6 mm deep) is on the build-plate side; a colour change after 0.6 mm or filling it with paint
afterwards makes it stand out.

**Small parts:** 14 M3 heat-set inserts (8 in the bottom, 6 in the panel), 4 × M3 × 8 countersunk (panel),
4 × M3 × 6 (perfboard), 6 × M3 × 8 (holder bars), some 1–2 mm foam rubber, 4 rubber feet.

**Assembly:**
- **8Encoder:** push it into the cut-out from below (guide ribs at the ends) until the top is flush. Screw the two
  holder bars across it onto the four posts with 1–2 mm foam in between (the posts are sized for a 22.7 mm unit).
- **Display:** the module sits in a rail and can slide lengthwise until the picture is centred in the window. Then
  screw the holder bar over it with a foam pad.
- **Perfboard 76 × 28 mm** (cut from a 100 × 70 board) with socket strips for the DevKitC: drill four 3.2 mm holes
  to match the posts (69 × 21 mm spacing). The DevKitC lies crosswise, its USB ports face the opening in the left
  side wall. Screw the board in first, then plug in the DevKitC.
- **Top panel:** fasten it to the corner pillars with four countersunk screws.

Engraving: the DoeKlong logo (`case/doeklong_logo.scad`; the same shape as `docs/doeklong-logo.svg`, which `tools/gen_logo.py` builds from it) and "MES". On the mini case the logo and "MES" are coloured inlays in the top of the lid (see the table above). In the mini case the DevKitC stands on its pin headers in two slotted rails; the lid slides in from the antenna end and clicks in place; to open it, lift the small lip at the end of the lid with a thumbnail and slide the lid out. RESET and BOOT can be reached with a paper clip through the USB opening.

**Pro case (`case/mes_pro.scad`):** first push the three buttons into their holes in the top wall from the inside (the wide base stays inside; they sit snug, a strip of tape outside holds them while you put the board in). Then lay the board with the glass up into the shell, the USB-C ports towards the side with the two openings, and screw it from the back with four M2.5 × 8 countersunk screws into its threaded standoffs; four spacers on the back plate (1.7 mm) give the parts on the board 5.5 mm of room. There is no separate frame: glass, board and shell form one solid block. The values are measured on a real board: glass front to back of the board 7.1 mm (`stack`), standoffs 3.8 mm (`so_h`), M2.5 thread. The 40-pin header sticks out of the opening in the back by about 3 mm.

**Pro console version 7 (look "C") at a glance:** [rotatable 3D model](case/preview/MES-console-v7.stl) (GitHub shows the STL in 3D; one file, without colours)

![MES pro console, version 7](case/preview/MES-console-v7.png)

**Pro console (`case/mes_console.scad`, version 7, draft):** no heat-set inserts: all M3 screws cut their own thread in 2.6 mm core holes. Fit the 8Encoder from below as on the test piece (pull off the knobs, pins into the two holes at the Grove end, two bars with 4 × M3 × 10). Set the display into its pocket from the top, glass up, USB-C ports to the left; from below, screw the two long bars to the four posts with 4 × M3 × 8 and to the board's standoffs with 4 × M2.5 × 6, which pulls the glass onto the ledge. Plug the two USB-C panel extensions into the board and screw their flanges to the connector plate from inside (2 × M3 × 8 each, into blind holes, so no screws show at the rear; the same for the third extension, HOST); screw the connector plate unit into the rear wall with 2 × M3 × 6 and the PCM1808 module onto its floor posts with 4 × M2. Then put the panel on the tray and screw it from below through the four hollow columns with 4 × M3 × 8; no screws are visible on top. Screw the two side cheeks on from inside with 2 × M3 × 8 each before the panel goes on, and stick four rubber feet (12.7 or 10 mm) into the recesses underneath. The RESET/BOOT/POWER buttons and the TF slot of the board face inwards and cannot be reached from outside; the board starts by itself on USB power.

For a console with a sloped top panel set `ang = 12` and `Hf = 32` in `case/mes_case.scad`.

The holes are sized for M3 heat-set inserts with 4 mm outer diameter (hole 3.5 mm, 6.5 mm deep). For other
inserts change `ins_d`; test with a small print first.

The 8Encoder has approx. 10 mm room at each end for the Grove plug.

### Component dimensions

| Part | Size | Note |
|---|---|---|
| M5Stack Unit 8Encoder | 128 × 24 × 23–25 mm | cut-out approx. **129 × 25 mm**, the unit sits flush in the front |
| 1.3" ST7789 display (module) | approx. 31 × 45 mm, visible area 240 × 240 px ≈ 23 × 23 mm | window slightly larger than the visible area, module from the inside |
| ESP32-S3-DevKitC-1 | approx. 63 × 26 mm, height with pin headers approx. 15 mm | both USB-C ports towards the rear panel |

Dimensions vary by 1–2 mm between manufacturers: **measure with calipers before cutting** and leave about 0.3 mm clearance.

### Front panel layout (Teko 363)

```
 ┌──────────────────────────────────────────────────────┐  rear (higher)
 │  ┌────────┐                                          │
 │  │Display │     ESP32 · SYNTH            ● Status    │
 │  │ 1.3"   │                                          │
 │  └────────┘                                          │
 │  ┌────────────────────────────────────────────────┐  │
 │  │ ◎   ◎   ◎   ◎   ◎   ◎   ◎   ◎   ▮  8Encoder     │  │
 │  └────────────────────────────────────────────────┘  │
 └──────────────────────────────────────────────────────┘  front (lower)
```

- 8Encoder at the bottom, close to the hand; the display top left, with the labelling above or beside it.
- Encoders 1–8 are numbered like the display pages (pressing encoder 1–5 selects the page). Stick or print numbers or page names above the encoders.

### Assembly

1. **Cut-outs in the front panel:** mark the corners of the 8Encoder cut-out (129 × 25 mm) and the display window and pre-drill with 6–8 mm. Then cut out with a fretsaw (metal blade) or nibbler and file to size. With 1 mm aluminium this is easy by hand. Deburr the edges.
2. **Mount the 8Encoder:** push the unit into the cut-out from below until the top is flush. Hold it from below with two small brackets or spacers (M3); if needed, fix it at the sides with hot glue. The encoders and the toggle switch protrude, the RGB LEDs stay visible.
3. **Mount the display:** place the module behind the window from the inside and hold it with two M2 screws and spacers or a small clamping frame (3D print). A thin acrylic pane in front protects the glass.
4. **Install the DevKitC:** on four spacers (M3, 5–8 mm) on the floor of the lower part at the back, USB-C ports flush with the rear panel. In Teko enclosures, use the inner ribs or hot glue on a plastic carrier.
5. **Rear panel:** two cut-outs for USB-C (approx. 10 × 4.5 mm, better 12 × 7 mm to leave room for the plug housing): port **"USB"** for audio, MIDI and power, port **"UART"** for flashing and log output. Plus a 2 mm hole above the RESET button (paper clip). BOOT is normally not needed for flashing in the browser; add a second hole above it if you like.
6. **Status LED:** the DevKitC's RGB LED is inside. Either a small opening or a light pipe from the LED to the front, or a second WS2812 LED on GPIO 48 (already supported by the firmware) directly behind a hole in the front.
7. **Wiring** (pin assignment see "Control panel" above): route the Grove cable (20 cm) to the 8Encoder and the Dupont cables to the display loosely inside, not across the DevKitC chip. Long display cables (> 15 cm) can cause picture errors; shorten them or lower the SPI clock.
8. **Ventilation and feet:** a few slots or holes in the bottom are enough, the ESP32 only gets hand-warm. Four rubber feet so the enclosure does not slide when turning the encoders.

> Note: the enclosure does not need shielding. A metal front panel must not touch any open contacts; the underside of the DevKitC has solder joints, hence the spacers.

## Demo songs

**⚙ Settings → Demo** has four pieces that the synth plays live with its own engines, so you can get an impression of
the MES sound without playing yourself:

| Song | Genre | Sounds | Tempo | Length |
|---|---|---|---|---|
| Night Circuit | Berlin School | Poly VA + String Machine + Mono 3-OSC | 120 BPM | 2:54 |
| Mandala | Progressive Goa | Poly VA + Drums | 138 BPM | 2:51 |
| Basalt Echo | Electro-Dub | Poly DCO + FM 4-OP + Drums | 116 BPM | 2:51 |
| Glass Garden | Ambient | Strings & Mallets + String Machine | 72 BPM | 2:21 |

Each song is a list of sections in `main/demo_songs.inc`: scenes (sound A from a factory preset with deviations,
sound B per split, effects), patterns per track in a compact notation (notes with duration, chords, arpeggios,
slides, accents; drum lines as a step grid) and control moves. `main/demo.c` turns this into a sorted event list
when the song starts and plays it in the audio task sample-accurately; the controls in the interface move along.
The sequencer stops; effects and the full voice count are on during the demo. Afterwards the previous sound, play aids
and sound B are restored.

**Recording:** with "Record the output", `main/rec.c` collects the output in a ring buffer in PSRAM and sends it in
blocks of 2041 frames as binary WebSocket messages to this browser tab (lossless 192 KB/s, or with "Transfer sparingly"
as IMA ADPCM at 48 KB/s). At the end the tab offers a WAV file and a compressed file (Opus/WebM via MediaRecorder,
AAC/M4A in Safari). "Listen in the browser" plays the stream along with about one second of delay, useful without a
USB audio connection. If the Wi-Fi is too slow, the display reports the length of the gaps.

The PC test `test/demo_test.c` plays all songs as on the device and checks length, notes, levels and restoring the
previous sound; with a folder as argument it writes one WAV file per song.

## MES-Swarm: several devices linked

From 0.15.0 several MES devices play together. MES minis talk to each other directly over ESP-NOW, no router needed.
From 0.26.0 the MES pro joins too: its Wi-Fi chip (ESP32-C6 via esp_hosted) cannot do ESP-NOW, so it uses UDP in the
shared Wi-Fi network; MES minis send on both ways. Audio is not transmitted: every device outputs its own sound.

1. On every device, switch on **⚙ Settings → MES-Swarm → Link with other MES devices** and choose the same **group**.
2. Set one device to **Leader** (or all to **Automatic**: then the one with the highest priority becomes leader).
3. All devices must use the same Wi-Fi channel: connect all to the same router or leave all in access point mode
   (channel 6). With an MES pro: connect all devices to the same router, or connect the MES pro to the access point of
   an MES mini (`MES-XXXX`, password `synth1234`). The device list in the settings shows how each device is heard.

What the swarm does:

- **Clock:** start, stop, tempo and position of the sequencer come from the leader. If the leader follows MIDI clock
  from the DAW, the whole swarm follows. Followers ignore MIDI clock from the computer.
- **Spreading notes** (set on the leader): *round robin* gives each new note to the device with the fewest sounding
  notes (more voices), *layer* sends each note to all, *split* divides the keyboard by pitch across the devices.
  Live notes from USB MIDI and from the web keyboard are spread; the sequencers run on every device with their own
  pattern.
- **Remote control:** with "As leader, send sound, preset and pattern to the followers", the followers take over the
  leader's preset, pattern and all control values (only with the same firmware version apart from the last digit).
- **Swarm music** (from 0.19.0, set on each device): with "Answer the notes of the other devices" a device plays its
  own voice in response to what the others play. *Character* chooses echo, harmony, counter-voice or rhythm;
  *probability* leaves room for rests, *delay* sets how many sixteenths later the answer comes, *octave* moves it up or
  down, and *answer chains* allows answers to answers (up to the third, each quieter). The leader sets *key* and
  scale for everyone. A simple start: leader plays a sparse sequencer pattern, follower 1 on harmony with delay 4,
  follower 2 on echo one octave lower with delay 8.

Protocol and packet format: [docs/specs/swarm-protocol.md](docs/specs/swarm-protocol.md).

## Firmware update over Wi-Fi (OTA)

From version 0.10.0 on, new firmware can be installed without switching cables: **⚙ Settings → Firmware update**.

- **Check for updates** asks GitHub for the latest version (branch `firmware`, file `VERSION.txt`) and downloads and installs it if you want. The computer needs internet access for this, so it does not work in the synth's access point mode.
- **Choose file** takes a downloaded firmware: `esp32_usb_synth.bin` (app only) or `esp32-usb-synth-komplett.bin` (the interface extracts the app itself). Before installing, it shows the version of the file.
- The new firmware is written to the second app partition (`partitions.csv`: `ota_0`/`ota_1` with 3 MB each). Only when it is complete and valid does the synth start with it; otherwise the previous one keeps running. **Presets, patterns and Wi-Fi are kept.**
- **Safeguards (from 0.11.0):**
  - SHA-256: every build publishes `SHA256SUMS.txt` (also in `VERSION.txt` and the release). Downloads from GitHub are checked against it. For a chosen file the interface shows its checksum and compares it with one you paste in. The synth computes SHA-256 itself while receiving and only activates the firmware if it matches the value sent by the interface.
  - Only MES firmware for the matching chip (ESP32-S3 or ESP32-P4) with a built-in checksum is accepted; a warning is shown for older versions.
  - A full backup is downloaded beforehand (can be switched off).
  - New firmware runs on trial and is confirmed after 20 s of stable operation (audio running, web server up, enough memory). If it crashes or hangs, the bootloader returns to the previous firmware. This needs the bootloader of 0.11.0 or later, so flash 0.11 once by cable.
- **Once:** version 0.10.0 itself has to be flashed by cable (new partition table). Flashing by cable always erases the entire memory, so first use "Banks → Download full backup" and restore it afterwards.

## No installation: firmware from the cloud, flashing in the browser

Short version for getting started: **`INSTALL.md`**. The finished firmware of every version is under **[Releases](https://github.com/fdodu47-beep/MES-ESP32/releases/latest)**; after every build it is also on branch **`firmware`**: `esp32-usb-synth-komplett.bin` (cable, address 0x0) and `esp32_usb_synth.bin` (update over Wi-Fi).

Every push builds the firmware automatically with GitHub Actions (see `.github/workflows/build.yml`).

1. Download `esp32-usb-synth-komplett.bin` from the latest [release](https://github.com/fdodu47-beep/MES-ESP32/releases/latest) (or from branch `firmware`).
2. Put the board into **download mode**: hold **BOOT**, press **RESET** briefly, release **BOOT**. Then connect the **USB** port (native USB) to the computer. This way no driver is needed.
3. Open the official Espressif flasher in **Chrome or Edge**: <https://espressif.github.io/esptool-js/>
4. Baud rate 921600, click **Connect** and choose the port "USB JTAG/serial debug unit" (or similar).
5. Enter `0x0` as **Flash Address**, choose the file `esp32-usb-synth-komplett.bin` and click **Program**.
6. After "Leaving…" press **RESET** once. The synth starts and registers as a sound card and MIDI device.

Later updates are more convenient over Wi-Fi (see above). By cable, proceed as described here: since the USB port belongs to the synth during operation, always press BOOT + RESET first.

The sound demos of every build (engines and sequencer patterns) are available as the artifact `klangdemo`.

## Building and flashing locally (optional)

Requirement: **ESP-IDF 5.3 or newer (5.x)**, see the [installation guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/get-started/).

```bash
cd MES-ESP32
idf.py set-target esp32s3
idf.py menuconfig          # optional: menu "MES Multi-Engine Synth"
idf.py build
idf.py -p <UART port> flash monitor
```

On the first `build` the component manager downloads TinyUSB, mDNS and led_strip automatically (`main/idf_component.yml`).

In `menuconfig` → "MES Multi-Engine Synth" you can set:
- Wi-Fi name/password (optional, can also be set later in the interface)
- Name and password of the synth's own access point (default: `MES` + device ID, e.g. `MES-129C` / `synth1234`; the ID can be switched off)
- Host name (default: `mes` → `http://mes-129c.local`, additionally `http://mes.local`, can be switched off)
- GPIOs of the RGB LED (default: 38 and 48, fits both board revisions)

## First steps

1. Flash the firmware, then connect the **USB** port to the computer. The UART port may be connected as well if you want to see the log.
2. The computer detects "MES" as an audio input and as a MIDI device.
3. **Wi-Fi:** without saved credentials the synth opens the access point `MES-XXXX` (password `synth1234`, `XXXX` = last 4 hex digits of the MAC address, e.g. `MES-129C`). Connect to it and open `http://192.168.4.1`. Under ⚙ enter your home Wi-Fi; afterwards the synth is reachable at `http://mes-xxxx.local` (e.g. `http://mes-129c.local`, the same ID as in the swarm name). With only one device on the network `http://mes.local` works too. If `.local` does not work (some Android devices), use the IP address from the log or the settings dialog.
4. **DAW:** create an audio track with input "MES" (stereo) and switch on monitoring. Create a MIDI track with output "MES" (or "MES MIDI").

### Operation on the device

| Action | Effect |
|---|---|
| Press BOOT briefly | next preset |
| Hold BOOT 1–4 s | panic (all notes off) |
| Hold BOOT 5 s | delete Wi-Fi credentials, restart as access point |

| LED | Meaning |
|---|---|
| Blue blinking | access point mode |
| Cyan | in the home Wi-Fi |
| Green | audio is streamed to the computer |
| Brief white | note received |
| Red | no Wi-Fi |

## MIDI implementation

Omni (all channels). The CC number is also shown next to each control in the interface.

**The same for all engines:**

| CC | Parameter | CC | Parameter |
|---|---|---|---|
| 1 | Mod wheel (vibrato or mod amount) | 64 | Sustain pedal |
| 3 | Engine (0–12, same order as Bank Select) | 7 | Volume |
| 85 | Velocity sensitivity | 86 | Pitch bend range |
| 89 | Drive | 95 / 93 | Chorus mode / mix |
| 30 / 31 / 94 | Delay time / feedback / mix | 87 / 88 / 91 | Reverb room size / damping / mix |
| 120 | All Sound Off | 123 | All Notes Off |

**Same meaning in every engine** (where available): 74 cutoff, 71 resonance/emphasis, 22 envelope → cutoff (env mod), 23 key tracking, 73/75/79/72 amp attack/decay/sustain/release, 24–26 filter attack/decay/sustain, 76 LFO rate, 77 LFO → pitch, 5 glide/slide time, 65 glide switch (Mono 3-OSC).

**Poly VA:** 14/15 waveform osc 1/2, 16/17 osc 2 transpose/detune, 18 mix, 19 pulse width, 20 noise, 21 filter type, 27 filter release, 28 LFO shape, 29 LFO → cutoff.
**Mono 3-OSC:** 102–109 range/shape/frequency of osc 1–3, 110 drift, 111–114 mixer (osc 1–3, noise), 115 mod mix, 116 mod amount, 117/118 osc/filter modulation.
**Acid Bass:** 102 waveform, 103 tune, 104 accent.
**FM 4-OP:** 102 algorithm, 103 feedback, 104 velocity → modulators, 105 LFO → volume, 108–111 level op 1–4, 112–115 ratio op 1–4.
**Drums:** 102–106 kick (tune, decay, punch, click, level), 107–111 snare, 112–114 clap, 115–117 toms, 118/119 hi-hat tune/tone, 24/25 hi-hat decay closed/open, 26 hi-hat level, 27/28 cymbal, 29 rimshot, 20/21 cowbell.
**String Machine:** 102–104 registers 16'/8'/4', 105 timbre, 106 ensemble, 107 phaser, 108/109 phaser rate/feedback.
**Wavetable:** 102 table, 103 position, 104 envelope → position, 105 LFO → position, 106 unison, 107 sub, 24–27 mod envelope.
**Macro Osc:** 102 model, 103 harmonics, 104 timbre, 105 morph, 106/107 envelope → timbre/morph, 108 LFO → timbre, 109 hold, 110 LPG colour.
**Strings & Mallets:** 102 model, 103 structure, 104 hardness, 105 position, 106 tremolo, 74 brightness, 75 ring-out, 72 damping.
**Organ:** 102–110 drawbars 16' to 1', 111 percussion, 112 percussion fast, 113 percussion level, 114 click, 115 rotor, 116 rotor intensity.
**Chiptune:** 102 waveform, 103 pulse width, 104/105 PWM rate/depth, 106 filter, 107 arpeggio, 108 arp rate, 109 vibrato delay, 110 bits, 111 sample rate divider.
**Ambient:** 70 timbre, 102 density, 94 detune, 103 stacking, 104 drift, 105 motion tempo, 106 filter motion, 107 texture, 108 comb filter, 117 hold, 109 shimmer, 110 drone level, 111 generative, 112 scale, 113 range, 114 ring-out, 115 brightness, 116 gen level.
**Poly DCO:** 102 range, 103 sawtooth, 104 pulse, 105 pulse width, 106 PWM source, 107 sub, 108 noise, 109 high-pass, 110 envelope polarity, 111 VCA mode, 112 LFO delay, 29 LFO → cutoff.

**Bank Select (CC 0)** selects the bank = engine (0 Poly VA, 1 Mono 3-OSC, 2 Acid Bass, 3 Poly DCO, 4 FM 4-OP, 5 Drums, 6 String Machine, 7 Wavetable, 8 Macro Osc, 9 Strings & Mallets, 10 Organ, 11 Chiptune, 12 Ambient), then **Program Change 0–127** loads slot 1–128 of that bank. Without Bank Select the bank of the current engine applies. MIDI clock (0xF8), start (0xFA), continue (0xFB) and stop (0xFC) control the sequencer.

## WebSocket protocol

The interface talks to `ws://<device>/ws` with simple text lines. You can use this to write your own control programs (description at the top of `main/web_server.c`). `GET /api/state` returns all parameters, presets and the Wi-Fi status as JSON; `POST /api/ota` takes a firmware update.

## Project structure

```
main/
  synth.c/.h            core: parameters, MIDI, engine switching, effects (portable C)
  synth_dsp.h           shared DSP building blocks (PolyBLEP, envelopes, cascade filter, note stack)
  eng_va.c              engine Poly VA
  eng_mono.c            engine Mono 3-OSC
  eng_acid.c            engine Acid Bass
  eng_dco.c             engine Poly DCO
  eng_fm.c              engine FM 4-OP
  eng_drum.c            engine Drums
  eng_str.c             engine String Machine
  eng_wt.c              engine Wavetable
  eng_macro.c           engine Macro Osc
  eng_pluck.c           engine Strings & Mallets
  eng_organ.c           engine Organ
  eng_chip.c            engine Chiptune
  eng_amb.c             engine Ambient & Drone (with generative part)
  eng_mod.c             engine Modular (8 module slots, 17 module types)
  perf.c/.h             play aids settings: arpeggiator, layer/split, MIDI learn, MIDI out (NVS)
  usb_audio_midi.c/.h   TinyUSB: audio clock, MIDI input, control requests
  usb_descriptors.c     USB descriptors (UAC2 + MIDI, composite)
  tusb_config.h         TinyUSB configuration
  presets.c/.h          preset banks in NVS (14 × 128 slots), import/export
  presets_factory.c/.h  factory sounds (128 per engine; 17–128 in presets_factory_more.inc, generated by tools/gen_presets.py)
  seq.c/.h              step sequencer (portable)
  seq_factory.c         factory patterns (128 per engine; after the examples in seq_factory_more.inc, generated by tools/gen_patterns.py)
  patterns.c/.h         pattern banks in NVS (14 × 128 slots)
  panel_ui.c/.h         on-device user interface (portable)
  panel_task.c/.h       glue for 8Encoder + display
  encoder8.c/.h         driver M5Stack 8Encoder (I²C)
  display.c/.h          driver ST7789 (SPI, esp_lcd)
  gfx.c/.h, font_data.c graphics and fonts
  wifi.c/.h             Wi-Fi (home network / access point), mDNS
  web_server.c/.h       HTTP + WebSocket, firmware update (POST /api/ota)
  demo.c/.h, demo_songs.inc  demo songs: notation, translation into events, playback in the audio task (portable)
  rec.c/.h              recording of the demo output for the browser (ring buffer, IMA ADPCM, WebSocket)
  swarm.c/.h            MES-Swarm: ESP-NOW/UDP, roles, clock, note spreading, remote control
  swarm_proto.c/.h      MES-Swarm protocol (platform-independent)
  web/index.html        web interface, German/English (embedded into the firmware)
  main.c                tasks, BOOT button, status LED
partitions.csv          partition table (1 MB NVS, two app partitions of 3 MB for updates over Wi-Fi)
test/host_test.c        PC test of the sound generation (renders a WAV file)
test/panel_render.c     PC test of the display pages (raw images)
test/seq_demo.c         PC test of the sequencer (all 1792 factory patterns, hanging notes, WAV)
test/perf_test.c        PC test of the play aids (arpeggiator modes, latch, layer/split, MIDI learn)
test/mod_test.c         PC test of the modular engine (every module type with every input, voices, load)
test/engines_demo.c     PC test of all engines (level, stability, processing time, WAV)
test/swarm_test.c       PC test of MES-Swarm (packets, time sync, clock with the real sequencer)
test/presets_check.c    PC test of all factory sounds (level, clipping, hanging notes, invalid values)
test/demo_sounds.c      audio demo docs/MES-demo-sounds.mp3 (4 patterns per engine)
test/demo_test.c        PC test of the demo songs (length, notes, level, restore; optionally WAV per song)
tools/gen_font.py       generates main/font_data.c (DejaVu Sans, Bitstream Vera licence)
tools/normalize_presets.py  loudness matching of the factory sounds
tools/gen_presets.py    generates factory sounds 17–128 per engine
tools/gen_patterns.py   generates the factory patterns per engine
tools/param_dump.c      parameter list of all engines (for the generators)
tools/preview/          builds the web preview with the sound generation as WebAssembly
case/mes_case.scad      parametric 3D-printed case (OpenSCAD)
case/stl/               ready-to-print STL files (rendered on GitHub)
```

Core assignment: **core 1** handles USB interrupt, TinyUSB, MIDI and audio, **core 0** Wi-Fi, web server and LED.

## Testing the sound generation on the PC

```bash
E="main/synth.c $(ls main/eng_*.c | tr '\n' ' ')"
gcc -O2 -DSYNTH_HOST -Imain test/engines_demo.c $E -lm -o engines_demo && ./engines_demo engines.wav
gcc -O2 -DSYNTH_HOST -Imain test/presets_check.c $E main/presets_factory.c -lm -o presets_check && ./presets_check
gcc -O2 -DSYNTH_HOST -Imain test/seq_demo.c $E main/seq.c main/seq_factory.c main/presets_factory.c -lm -o seq_demo && ./seq_demo seq.wav
gcc -O2 -DSYNTH_HOST -Imain test/demo_sounds.c $E main/seq.c main/seq_factory.c main/presets_factory.c -lm -o demo_sounds && ./demo_sounds demo.wav
```

GitHub Actions does this automatically on every push; the WAV files are then in the artifact `klangdemo`.

## Preview of the web interface without a device

Open `docs/webinterface-vorschau.html` in the browser (Chrome, Edge or Firefox). It runs the synth's real sound generation and sequencer as WebAssembly; all engines, presets and patterns are playable (mouse, computer keyboard A–L). Saving only affects the preview. Rebuild: `python3 tools/preview/build_preview.py` (needs gcc, clang and wasm-ld); GitHub Actions stores it as the artifact `webinterface-vorschau`.

## Other boards

- **N8R8:** in `sdkconfig.defaults` replace the line `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y` with `..._8MB=y`. The two app partitions of 3 MB each then still fit (8 MB in total), but leave little room.
- **Boards with quad PSRAM (e.g. N8R2, Super Mini):** remove `CONFIG_SPIRAM_MODE_OCT=y`. Without PSRAM the delay is limited to 0.25 s.
- **Boards with only one USB port on native USB:** flashing via this port only works in download mode (hold BOOT, plug in). Log output then via a USB-UART adapter on GPIO43/44.

## Troubleshooting

| Problem | Solution |
|---|---|
| The computer detects nothing | The cable is charge-only, or it is plugged into the UART port instead of the USB port |
| Windows shows the device with an error | After changes to the descriptors, increment `USB_PID` in `usb_descriptors.c` or uninstall the device in Device Manager |
| Clicks | Watch the load display in the header (the reserve should stay above 4 ms). Switch on the performance log under ⚙ Settings, play the affected sounds and analyse or share the CSV file. Increase the DAW buffer, set the delay mix to 0 for a test |
| Delay only short | PSRAM is not detected: check the PSRAM mode (octal/quad) in `sdkconfig.defaults` |
| `.local` does not work | Use the IP address from the log or the settings dialog |
| Update check finds nothing | The computer needs internet access (not in the synth's access point mode) and the repository must be public. Alternatively download the file from branch `firmware` and install it via "Choose file" |
| Build errors in TinyUSB | Keep version `espressif/tinyusb ~0.21.0`. TinyUSB changes its interfaces between versions. |

## Versions and plans

The version number is in `VERSION` (shown in the header of the web interface, under ⚙ Settings and in the boot log). Changes per version: `CHANGELOG.md`, feature overview: `FEATURES.md`, planned features: `ROADMAP.md`.

## Licence

Own code: MIT licence (see `LICENSE`). TinyUSB, ESP-IDF and components are subject to their own licences. The embedded font DejaVu Sans is under the Bitstream Vera licence.
