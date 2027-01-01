# Changelog – MES Multi-Engine Synth

[Deutsch](CHANGELOG.de.md) · **English**

The current version number is in the file `VERSION`. It is built into the firmware and appears in the web interface
(header and ⚙ Settings), in the boot log on the COM port and in `firmware/VERSION.txt`.

Scheme: **major.minor.patch**. New features increase the middle number, pure bug fixes the last one.
The major number stays 0 until the hardware (panel, enclosure) is fully built and tested.

## Unreleased
- **Prototype board MIDI + audio:** solder plan for a 4 × 6 cm perfboard with corner mounting, see
  [docs/PROTOBOARD.md](docs/PROTOBOARD.md). All signals come from the P4 through a
  10-way ribbon cable.
- **Base board, ribbon cable to the P4:** the docs now say that Waveshare counts the two header rows the other way round;
  wired 1:1 by number, 5 V and 3.3 V would have been swapped.
- **MIDI circuit corrected:** pin 4 (output) and pin 5 (GND) of the H11L1 optocoupler were swapped, and Q1 was drawn
  mirrored in the stripboard picture. J1 on the MIDI module and J_MIDI on the base board are now TX, 3V3, GND, RX.
- **Connector plate: USB sockets screwed from inside:** the three USB-C panel extensions (USB, UART, HOST) are held by
  2 × M3 × 8 each from inside through their flanges into blind core holes; a 1.5 mm pad behind the plate gives the thread
  room, and no screw heads show at the rear any more.
- **Console version 7, look "C" (draft, not for printing yet):** lower and lighter, 186 × 132 mm, 26 mm high at the front and
  53 at the rear (was 34/57); the eight 8Encoder knobs sit centred under the display, so on-screen labels can stand right above
  each knob; floating base set back 6 mm at the front and sides; crisp corners; orange side cheeks (separate parts, 2 × M3
  each); grey panel with a dark field round display and knobs; 0.8 mm shadow gap between panel and tray; recesses for four
  self-adhesive rubber feet. Interface 2 for the IO module: plate 140 mm wide. Connector plate: power switch (miniature
  toggle in the USB supply), third USB-C socket HOST for USB devices such as a DC-coupled CV interface in the rack, larger
  labels inlaid in white.
- **Fixed interface between console and IO module:** `case/io_interface.scad` holds the window, frame, screw positions and the
  room behind the plate; the connector plate can now change without changing the case. Two feet under the plate's shelf are
  screwed from below through the floor, so plugging in is taken by the case and not only by the two ear screws.
- **Console version 6 (draft, not for printing yet):** display goes in from the top into a pocket with a ledge (fits from a
  reference case that fits well), moved right to make room for the USB-C panel extensions; 8Encoder covered and screwed from
  behind as the confirmed test piece; rear-wall window for the connector plate; floor posts for the PCM1808 module; rounded
  corners and edges; no heat-set inserts anywhere.
- **Connector plate:** MIDI IN/OUT as 5-pin DIN sockets on breakout boards, AUDIO IN (TRRS breakout) and AUDIO OUT (PCM5102
  module) held in pockets with screwed bars, USB and UART stacked; a shelf at the back carries the MIDI perfboard (4 × 6 cm).
- **8Encoder test piece:** screwed from behind (two bars, 4 × M3 × 10, no inserts), LEDs and switch measured from the maker's
  drawing; the test print fits.
- **Connector plate for the console (draft):** `case/connector_plate.scad` – a separate plate for MIDI IN/OUT, AUDIO IN/OUT
  (3.5 mm) and a USB-C panel extension, set into a window in the rear wall from inside and screwed with M3 straight into the
  plastic; the jacks sit on a perfboard on four posts behind it. Measurements still to confirm, no print files yet.
- **Snap-fit test for the console:** `case/snap_test.scad` / `case/3mf/MES-snap-test.3mf` – 8Encoder held by four sprung hooks
  instead of screws, and a hidden snap between panel and tray, to try out before the console is changed.
- **8Encoder measurements from the maker's drawing:** unit 8 mm high (was 13), shaft pitch 13 mm (was 14), first shaft 23.4 mm
  from the Grove end (was 18.5). Console numbers 1–8 and holder posts, and the snap-fit test (hooks 1.2 mm with a hidden slot
  round the arm, so they stay soft on the lower unit), updated. Cut-out with the unit's rounded corners (R 4), test pieces with
  rounded corners.
- **Snap-fit test, second version:** the strip now covers the 8Encoder (only knobs, LEDs and the fine switch show, numbers 1–8
  engraved), and two clip bars between sprung posts hold the unit from below instead of hooks on its rounded edge.
  Panel 4 mm (the raised top of the unit is 2 mm high), the test pieces for the panel-to-tray snap are left out.
- **8Encoder test piece screwed instead of snapped:** the clip bars did not hold. Now two bars across the back, screwed with
  M3 × 10 straight into the plastic (2.6 mm core holes), and two locating pins in the unit's holes. LED holes (3.4 mm from the
  edge) and switch window (5 mm from the end, wider at the top) moved to the positions measured to scale in the maker's drawing.
- **Console for the MES pro with the 8Encoder:** `case/mes_console.scad`, 170 × 132 mm, 10° slope (34/54 mm high). Display top left
  with the glass flush in the panel (board hangs from the panel on two bars screwed into its standoffs), 8Encoder below it,
  both USB-C ports reached through short tunnels in the left wall (display 10 mm in from the wall), MIDI and audio in/out (3.5 mm) in the rear wall, optional RJ45 opening for a Eurorack CV/Gate
  module. The panel is screwed from below through the tray, no screws on top. STLs `case/stl/MES-console-*.stl`, 3MF `case/3mf/MES-console-tray.3mf` and `MES-console-panel-3colour.3mf`.
- **Flat minimal case for the MES pro:** `case/mes_pro.scad` for the Waveshare ESP32-P4 4.3" board, outside
  121.2 × 73.6 × 15.3 mm: one rigid shell with 3 mm walls, the glass flush in the rim, the board screwed from the back into
  its own threaded standoffs (M2.5). Openings for USB-C, TF card, 40-pin header, microphones and vents, RESET/BOOT/POWER
  through three small push buttons, labels USB, UART, SD, RST, BOOT, PWR engraved in the side walls. STLs `case/stl/MES-pro-all-*.stl`,
  ready 3MF `case/3mf/MES-pro-3colour.3mf`. Dimensions measured on the board (glass to board back 7.1 mm, standoffs 3.8 mm).
- **Mini case as a ready 3MF for the AMS:** The mini case now fits ESP32-S3 boards of 28 × 63.3 mm (pin rows 25.4 mm apart), outside
  33.5 × 69.4 × 19 mm. `case/3mf/MES-mini-3colour.3mf` holds the bottom, the lid and the
  inlays as one object with the filaments already assigned (1 = black, 2 = white, 3 = orange, all PETG). The file is a complete
  project for the P1S; without a filament list Bambu Studio put every part on filament 1.
  The lid now clicks in place (thin sprung tongue with a 1 mm catch that drops into a notch in the end wall;
  ramp on the way in, steep face against pulling out; lift the grip lip to open)
  and is printed upside down. Built by `tools/gen_3mf.py`; the "Case STL" workflow rebuilds it after every change to the `.scad` files.
- **Rotate display by 180° (MES pro and MES mini):** new setting "Rotate display by 180°" in the web interface under
  "Arpeggiator & play aids", stored on the device. On the MES pro it rotates the image together with the touch bar (e.g. so
  that the USB cables come out at the top); the rotation costs no extra processing time. On the MES mini it applies on top
  of the menuconfig setting "rotate display by 180°".
- **English and German texts aligned:** the English documents now match the German ones in content (changelog
  0.10.0–0.12.0, README, INSTALL, FEATURES, BASEBOARD, MIDI, shopping list); the German README now also mentions
  `POST /api/ota`. Version stamps in README, FEATURES and ROADMAP updated to 0.26.0.
- **Web interface:** three texts that stayed German in the English interface are translated (checksum field,
  "Control 1–3" for unassigned modular knobs, "Also load the matching sound when loading").

## 0.26.0 – 2026-12-15
- **MES-Swarm and swarm music on the MES pro (ESP32-P4):** the P4's Wi-Fi runs through the ESP32-C6 with esp_hosted, which does not pass ESP-NOW through. The swarm therefore also runs over **UDP in the shared Wi-Fi network** (port 47460): HELLO, BYE and PANIC as broadcast, everything else directly to each device (routers hold back broadcasts until the next beacon, direct packets not).
  - The MES mini sends on both ESP-NOW and UDP when it has a network; duplicate packets are dropped. So MES mini and MES pro play in the same swarm.
  - The MES pro must be in the same network as the others: all devices on the same router, or the MES pro connected to the access point of an MES mini (`MES-XXXX`).
  - The settings show which way each device is heard (ESP-NOW, Wi-Fi or both).
- **Swarm music sounds more musical** (after the first test with the Berlin Arp, which was answered in the wrong key and far too densely):
  - **Automatic key:** the leader detects the key from the played notes of all devices (major or minor, Krumhansl profiles, re-estimated every 2 s; a change needs to win twice in a row) and sends it to the followers. On by default; the manual key still applies when it is switched off.
  - **Answer to:** all notes, only notes on the beats (default) or only notes at the start of a bar.
  - **Maximum answers per bar:** 1–8 or unlimited (default 4).
  - Answer chains are off by default (answer played notes only).
- **Web interface:** after a preset change into another bank the interface reloads its status, with retries; before, the engine and preset columns of the performance log could stay on the old engine after one failed reload.
- **Protocol:** draft 0.4 (transport over UDP, automatic key), see `docs/specs/swarm-protocol.md`.

## 0.25.0 – 2026-12-15
- **New demo songs:** three of the four demo songs replaced by more progressive pieces: "Night Circuit" (Berlin School, 120 BPM: interlocking sequencer lines on Poly VA that are transposed in parallel, String Machine pads, a Mono 3-OSC solo with glide, long filter sweeps), "Mandala" (progressive Goa, 138 BPM: rolling offbeat bass, phrygian 16th lines, breakdown with pads and theme) and "Basalt Echo" (electro-dub, 116 BPM: broken electro beat with a deep, long bass drum, offbeat chord stabs with dub echo and echo throws, FM piano interlude). "Glass Garden" (ambient) stays.
- **Less reverb:** all demo songs use much less reverb (at most 14 % instead of up to 45 %); space now comes mostly from the delay.

## 0.24.0 – 2026-12-15
- **Less CPU time, same sound** (approach from analysing another macro oscillator port; no code taken over):
  - **Inaudible parts are not calculated:** oscillators with mixer level 0 in Mono 3-OSC (62 of 128 factory sounds) and Poly VA, the unused waveform pair in Macro Osc (VA, wavefolder, chord) with Morph at 0 or 100 %, and the chorus with mix 0 (only the input is written, so turning it up starts with the last notes).
  - **Expensive control values only when they change:** pitch, filter coefficients (exp2f, tanf, expf) and the Macro Osc "Additive" partials (8 powf + 8 expf per voice) are kept per voice and only recalculated when their input changes. Poly VA, Poly DCO, Wavetable, Acid Bass, Mono 3-OSC and Macro Osc. About 20 % fewer maths library calls over all factory sounds (Macro Osc 30 → 19, Poly VA 18.6 → 12.9 per 16 samples).
  - **LFO modulation in Mono 3-OSC per block:** with Osc 3 in "Lo" as a pure LFO (no noise share), the pitch and filter modulation are calculated once per 16 samples and interpolated in between, instead of exp2f/expf per sample. With noise or Osc 3 in the audio range everything stays per sample.
  - **More engines in IRAM:** Macro Osc now also runs from internal RAM on both boards (about 5 KB). On the MES pro (ESP32-P4) all remaining engines follow by default: Acid Bass, Drums, String Machine, Wavetable, Strings & Mallets and Chiptune (about 11 KB) plus Modular and Ambient (about 14 KB). No cold start from flash after an engine change, no cache misses from Wi-Fi. On the MES mini (ESP32-S3) these stay in flash: measurements showed hardly any gain there for 19 KB less free RAM. menuconfig: `SYNTH_DSP_IRAM_MORE`, `SYNTH_DSP_IRAM_LARGE`.
  - PC comparison of all 1792 factory sounds: 1584 bit-identical, 205 differ by at most 1 LSB (rounding), the 3 sounds with an LFO in Mono 3-OSC by at most 0.06 dB in level.
- **Roadmap:** new items Voice Character, MIDI and audio over Wi-Fi, more Macro Osc models.

## 0.23.0 – 2026-12-15
- **Demo songs:** ⚙ Settings → new tab "Demo" with four pieces in different genres that the synth plays live with its own engines (about 2–3 minutes each): "Neon Drive" (synthwave, Poly DCO + Drums), "Acid Rain" (acid house, Acid Bass + String Machine + Drums), "Pixel Quest" (chiptune with a key change, Chiptune + Drums) and "Glass Garden" (ambient, Strings & Mallets + String Machine). Every song uses the split of sound A and sound B, changes sounds between sections and moves controls such as cutoff and resonance (visible in the interface). Afterwards the previous sound, play aids and sound B are restored; the sequencer stops for the demo. Effects and full voice count are switched on for the duration of the demo.
- **Download the output:** with "Record the output" the synth sends what it plays over Wi-Fi to the browser tab; at the end there is a WAV file (48 kHz, 16 bit, stereo, lossless) and a compressed file (Opus/WebM, or AAC/M4A in Safari) to download. Optionally "Listen in the browser" (also without a USB audio connection) and "Transfer sparingly" (IMA ADPCM, a quarter of the Wi-Fi data) for a weak Wi-Fi connection. Needs PSRAM.
- The web preview without a device plays the demo songs too (real code as WebAssembly), including the download.
- PC test `test/demo_test.c`: plays all songs as on the device and checks length, notes, level, valid output and that the previous sound is restored.
- This release also contains version 0.22.0 (effects on the second core), which was not released on its own. The dry audio block on the device now only reserves 48 frames (4 KB less internal RAM).

## 0.22.0 – 2026-12-15
- **Both processor cores:** sound generation now runs on two cores. Core 1 handles events, sequencer and engines; core 0 computes chorus, delay, reverb and output of the previous block at the same time. This takes the effects off the audio core (the reverb alone was about 13 % on the S3). Output is 1 ms later in exchange; the sound is otherwise bit-identical.
- **Load display per core:** the header shows "CPU 45 % | 20 %" (audio core | effects core), the tooltip the breakdown. The performance log has the new column "Effekt-Kern %" (effects core); chorus, delay and reverb now refer to the effects core, "Peak" is the longest block on either core.

## 0.21.0 – 2026-12-14
- **Internal effects can be switched off:** Effects tab → "Internal effects": chorus, delay and reverb are not computed at all, regardless of the preset, for example when using external effects units. The setting applies to the device and is saved. When switched back on, the effects start with empty buffers.
- **Economy reverb:** Effects tab → "Internal effects" → reverb quality. The reverb then runs at half the sample rate (same reverb times, slightly fewer highs in the tail) and needs about 40 % less CPU time. Applies to the device and is saved; the default stays "Full".
- **Selectable voice count with a quality mode:** Play aids → "Voices": all, 4, 2 or 1. The limit applies to all polyphonic engines. With 1 or 2 voices Poly VA and FM 4-OP run at double sample rate with a half-band filter (7 dB and 11–13 dB less aliasing on high notes in the test), and Poly DCO uses the fully non-linear, oversampled ladder filter of the mono engines. The default stays "All", so all factory sounds sound unchanged.
- **Changing the engine loads a preset:** switching the engine (web interface, panel, MIDI CC 3) loads the last preset chosen for that engine, slot 001 the first time. Previously no preset was selected afterwards. The choice per engine is saved.
- **Settings with tabs:** the ⚙ dialog is wider and split into tabs (General, MES-Swarm, Swarm music, Performance, Update, Controls). No more scrolling; the browser remembers the last tab. The "Swarm" and "● Log" indicators open the matching tab directly.
- **Fewer clicks and load spikes** (from the first automatic performance test):
  - **Modular:** every note cleared 64 KB of comb filter buffers in PSRAM, an engine change even 384 KB. That took several milliseconds and pushed the reserve down to 1.4 ms. The buffers now count as silent until first written; the sound is bit-identical.
  - **Strings & Mallets on note-on:** every plucked string cleared 8 KB of PSRAM; a 6-note chord caused a 228 % spike. The clearing is gone; the sound is bit-identical.
  - **Ambient and Strings & Mallets:** an engine change no longer clears the shimmer or string buffers (64 KB and 48 KB), also bit-identical.
  - **Engine change:** the old engine fades out over 10 ms instead of being cut off mid-note.
  - **Dropout count:** the buffer is checked after every rendered block, not only on wake-up, so dropouts during a long block are counted too.
- **Faster organ:** the partials come from a recursion on a rotating fundamental instead of nine table lookups per voice and sample. The spectrum differs by at most 0.01 dB. The organ loop now also runs from IRAM.

## 0.20.0 – 2026-12-14
- **Automatic performance test:** ⚙ Settings → Performance log → "Start performance test". In about 7 minutes the test plays 30 s of idle, two sounds per engine (the first of the bank and the most demanding factory sound, three for Mono 3-OSC) with a held 6-note chord and 30 s of sequencer by itself, records the performance log meanwhile and downloads the CSV file at the end. The previous preset is loaded again afterwards. It can be cancelled at any time. USB audio should be open on the computer so the reserve is measured too.

## 0.19.0 – 2026-12-14
- **Swarm music (ESP32-S3):** MES devices answer each other. Every device in the swarm reports the notes it plays (sequencer, arpeggiator, keyboard, MIDI); devices with answering switched on play their own voice in response. Settings under ⚙ → MES-Swarm → Swarm music:
  - **Character:** echo (same note later), harmony (third, fifth, sixth or octave above), counter-voice (moving downwards on the offbeat) or rhythm (short motif of root and fifth).
  - **Probability** (rests), **delay** in sixteenths (1–16), **octave** (−2 to +2), **answer chains** (answers to answers, up to the third generation; each generation is quieter so chains fade out).
  - **Key and scale** (major, minor, dorian, pentatonic, chromatic) set by the leader; answers always stay in the scale.
  - While the swarm clock runs, answers land on the leader's sixteenth grid.
- **Protocol:** draft 0.3 with the new packets PLAYED (`22`) and KEY (`23`), see `docs/specs/swarm-protocol.md`.
- **PC test:** answer logic (scale, range, chain end, probability) in `test/swarm_test.c`.

## 0.18.0 – 2026-12-14
- **Lower idle load (performance stages 0 and 1):** no audible change in sound; compared on the PC across all 1792 factory sounds (level at most 0.03 dB, spectrum at most 0.2 dB difference).
  - **Effects sleep while nothing plays:** chorus, delay and reverb pause as soon as input and tail are below -120 dB and resume immediately with the next note. With mix 0 the delay no longer runs; it only records the input so that it repeats the latest notes as soon as it is turned up.
  - **Reverb in blocks:** each comb and allpass filter processes 16 samples at a time instead of reloading all 24 filters for every sample (same result).
  - **Saturation without division:** `softclip()` (output and all filters) comes from a table; a floating-point division is a subroutine call on the ESP32-S3. Error below 0.00001.
  - **Math flags for the sound code:** divisions by constants become multiplications (`-freciprocal-math`, `-fno-math-errno` and others); the PC tests use the same flags.
  - **Time-critical code in internal RAM:** the render loop with effects plus Poly VA, Mono 3-OSC, Poly DCO and FM 4-OP run from IRAM instead of flash. Both cores share the instruction cache, so Wi-Fi and the web server no longer evict the sound code.
- **More precise load display:** measured with the CPU cycle counter instead of the system timer (which cost time itself), split into engine, chorus, delay, reverb and rest: in the header tooltip, as separate columns in the performance log and in the boot log. This splits the former "of which effects+rest %" column.
- Audio task stack 6 KB (was 4 KB), since the effects now keep block buffers on the stack.
- **Internal RAM:** the IRAM for the sound code costs about 16 KB of internal RAM. To compensate, the MES mini prefers PSRAM for the Wi-Fi and network stack buffers (`CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP`). The IRAM placement can be switched off with `SYNTH_DSP_IRAM` in menuconfig.

## 0.17.0 – 2026-12-14
- **Unique Wi-Fi names per device:** the access point for first setup is now called "MES-XXXX" instead of "MES-Synth", with the last 4 hex digits of the MAC address (e.g. "MES-129C", the same ID as in the swarm name "mes-129c"). Several devices can now be set up at the same time. Password unchanged: `synth1234`.
- **Own mDNS address per device:** each device announces itself as `http://mes-xxxx.local` (e.g. `http://mes-129c.local`) and uses this name towards the router (DHCP). Previously all devices were called `mes.local`; with several devices on the network the mDNS service then renamed one to `mes-2.local` or similar. `http://mes.local` remains as a short name but is only unique with one device on the network. The settings dialog (⚙) shows both addresses.
- **menuconfig:** new switches "append device ID to the access point name" and "also answer at http://<hostname>.local" (both on). Default access point name is now `MES`.

## 0.16.0 – 2026-12-14
- **Web interface:** the effects (drive & chorus, delay, reverb) and master (velocity, pitch bend range, volume) have their own "Effects" tab next to synth, arpeggiator & play aids and sequencer, and like those can be opened in their own window (↗). The synth page now shows only the engine panel. Direct link: `http://mes.local/#fx`.

## 0.15.2 – 2026-12-14
- **Web interface:** the settings dialog (⚙) now has a close button at the bottom like the other windows.

## 0.15.1 – 2026-12-14
- **Web interface:** engine and preset lists stayed empty with 0.15.0. Most likely cause: not enough contiguous internal memory for the status response (`/api/state`, 32 KB) since MES-Swarm added its receive buffer and task. Large response buffers of the web server and the MES-Swarm receive buffer now live in PSRAM; the interface retries loading the status up to three times.

## 0.15.0 – 2026-12-14
- **MES-Swarm (ESP32-S3):** several MES devices linked over ESP-NOW, no router needed. Settings under ⚙ → MES-Swarm: role (automatic, leader, follower), group 1–16, priority. Protocol: `docs/specs/swarm-protocol.md`.
  - **Shared clock:** the leader sets tempo, start/stop and position of the sequencer (also when it follows MIDI clock from the DAW itself). Followers align their clock like NTP and pull their sequencer in; a device joining a running swarm comes in on the right step. If the leader drops out, followers keep running at the last tempo.
  - **Spreading notes:** live notes (USB MIDI, web keyboard) are sent by the leader round robin to the device with the fewest sounding notes, as a layer to all, or as a split by pitch.
  - **Remote control:** optionally the leader sends preset, pattern and all control values to the followers (only with the same firmware major and minor version).
  - The header shows role and number of devices; list of all devices with firmware, role, engine and free voices.
- **Sequencer:** counts its position in ticks (24 per quarter note) and can jump to a tick; basis for MES-Swarm, existing behaviour unchanged (sequencer demo bit-identical).
- **PC test** `test/swarm_test.c`: packets, time sync, leader election, note spreading and clock following with the real sequencer (deviation at most 1 ms with a 1.7 ms time sync error).
- MES pro (ESP32-P4): MES-Swarm stays off there until ESP-NOW through the ESP32-C6 has been checked.

## 0.14.1 – 2026-12-09
- **Web interface:** the logo in the header now has a black background (white bars, orange bottom bar) in light and dark mode, and a click on it opens the website https://www.doeklong.de/ in a new window.

## 0.14.0 – 2026-12-09
- **New label DoeKlong:** the logo (rounded square with four staggered bars, the bottom one orange, plus the wordmark) replaces FUlabs everywhere. Source: `case/doeklong_logo.scad`; SVG files `docs/doeklong-logo.svg` (light background) and `docs/doeklong-logo-dark.svg` (dark background), generated by `tools/gen_logo.py`.
- **Boot screen on the device display:** logo, "DoeKlong", "MES · Multi-Engine Synth" and the firmware version for 1.5 s after power-on.
- **Web interface:** logo next to "MES" in the header and as the browser tab icon.
- **Mini case in three colours:** black case, white lettering and logo square, orange bottom bar as 0.6 mm inlays in the lid; one STL per colour (`MES-mini-all-black/-white/-orange.stl`, single parts `MES-mini-base.stl`, `MES-mini-lid-black/-white/-orange.stl`) for printers with several filaments. `MES-mini-lid.stl` and `MES-mini-all.stl` are replaced.
- **Large case:** DoeKlong logo engraved on the top panel; STL files re-rendered.

## 0.13.0 – 2026-12-07
- **Device display easier to read:** black background with white bold text, thicker value bars; while a knob is turned a large view shows its value in 44 px type with a thick bar and all 8 knobs as columns (2.5 s). Messages in large type. New web setting "Invert display colours" (Arpeggiator & play aids) in case a module shows dark text on a light background.
- **Mini case** for the bare DevKitC (31 × 69 × 19 mm, sliding lid); FUlabs logo engraved on both cases.
- **3D-printed case:** parametric flat case 156 × 94 × 36 mm (`case/mes_case.scad`, optionally sloped) with ready-to-print STL files in
  `case/stl/` (bottom, top panel, holder bars, all parts on one plate; display, 8Encoder and USB on the left side); STL files are rendered automatically on GitHub.

## 0.12.0 – 2026-12-04
- **New engine 14: Modular.** A small modular system with 8 module slots. Each slot has a module type, two inputs
  and three controls.
  - Module types: VCO (sine/triangle/saw/square with morphing and FM), noise, low-, high- and band-pass filter, VCA,
    ADSR, LFO (6 shapes), mixer, sample & hold, slew, quantizer (8 scales), wavefolder, comb/Karplus-Strong, ring mod,
    clock divider, attenuverter.
  - Inputs come from any module (also later ones, so feedback is possible) or from note, gate, velocity, mod wheel,
    a random value per note and a sixteenth-note clock that follows the sequencer tempo or MIDI clock.
  - Patches are ordinary presets: save, export, share, MIDI learn, arpeggiator and layer/split all work.
  - The voice count adapts to the patch size (up to 6 voices) so that large patches do not overload the device.
- **Rack view in the web interface:**
  - Module cards with type and input selection, cables between the jacks.
  - Controls with the right names and units for each module type.
  - Display of the load per module and the voices for the patch.
- **128 factory patches** (16 hand-made, e.g. West Coast Fold, Karplus Pluck, Random Melody, Clock Arp, Ring Bell,
  plus 112 generated) and **128 matching patterns**.
- Random sound (🎲) on the Modular engine keeps the patching and only changes the controls.
- **Web interface layout:**
  - The engine is chosen from a list in the header (no longer on each engine page).
  - Synth, arpeggiator & play aids and sequencer are separate views with tabs.
  - ↗ opens the current view in its own window (e.g. the sequencer on a second screen); all windows stay in sync.
  - The keyboard stays visible in every view.
- Control panel: three pages for the modular controls.
- PC test `test/mod_test.c` checks every module type with every kind of input.

## 0.11.0 – 2026-12-04
**Musical**
- **Sequencer with 32 steps:** length 1–32. The grid shows steps 1–16 or 17–32 and follows the playhead.
- **Per-step velocity, probability and ratchets:** three new rows under Accent/Tie.
  - Click cycles through values, the mouse wheel fine-tunes, a double-click resets.
  - Ratchets repeat the step 2–4 times.
  - With probability a step plays only sometimes.
- **Pattern chains:** "Then" picks the next pattern and "×" the number of repeats; the change happens exactly at the
  end of the cycle. "Switch at the end" also queues a manually chosen pattern while the sequencer runs.
- **Arpeggiator for all engines:**
  - Modes: up, down, up/down, random, as played, chord.
  - Rates 1/4 to 1/32 with triplets, 1–4 octaves, gate and latch.
  - Follows the sequencer tempo or the MIDI clock and also arpeggiates chords from the sequencer.
- **Layer and split:** a second sound (any preset of another engine) is stacked on top or sits left of the split
  point. It has its own octave and level and needs roughly twice the processing time.
- **MIDI learn:** switch on, click a control, move a knob on your controller. Assignments are stored and shown as a
  list in the Play aids card, where you can remove them.
- **Notes as MIDI to the computer:** notes from the sequencer and arpeggiator can optionally be sent to the DAW
  over USB MIDI.
- Factory drum patterns now have hi-hat dynamics, ghost notes and ratchets (trap hats, fills); some patterns
  are 32 steps long with a variation in the second bar.

**Ease of use**
- **Preset browser** (☰): all 1664 presets with search, categories (bass, lead, pad, keys, pluck, bells, strings
  & brass, organ, chords, drums, FX, ambient…) and favourites (★, stored in the browser).
- **Random sound (🎲) and variation (≈)** for the active engine; effects and master stay unchanged.
- German factory sound names are now English (e.g. "Kirchenglocke" → "Church Bell", "Orgel" → "Organ").

**Safety for updates over Wi-Fi**
- **SHA-256 checksum:** GitHub publishes `SHA256SUMS.txt` (also in `VERSION.txt`). The web interface
  checks downloads against it, shows the checksum of a chosen file and can compare it with one you paste in.
  The synth computes SHA-256 while receiving and only activates the firmware if it matches.
- Only MES firmware for the ESP32-S3 with a built-in checksum is accepted; a warning is shown for older versions.
- A full backup is downloaded automatically before the update (can be switched off).
- **Trial run with automatic rollback:** new firmware first runs on trial and is confirmed after 20 s of stable
  operation; if it crashes or hangs, the synth returns to the previous firmware by itself. Active after flashing 0.11
  once by cable (the bootloader is not replaced over Wi-Fi).
- Update over Wi-Fi confirmed working on the hardware.

## 0.10.2 – 2026-12-04
- The quick start guides are now called `INSTALL.md` (English) and `INSTALL.de.md` (German).
- **Firmware downloads on GitHub under Releases:** every build creates a release `vX.Y.Z` with
  `esp32-usb-synth-komplett.bin` (cable) and `esp32_usb_synth.bin` (update over Wi-Fi) and the changes of that version.

## 0.10.1 – 2026-12-04
- **English is now the default language** of the web interface; German can be selected under ⚙ Settings →
  Language / Sprache (the choice is remembered by the browser).
- The documents are now English by default (`README.md`, `FEATURES.md`, `ROADMAP.md`, `CHANGELOG.md`,
  `QUICKSTART.md`, today `INSTALL.md`); the German versions are `*.de.md`.
- `firmware/VERSION.txt` is written in English.

## 0.10.0 – 2026-12-04
- **Patterns per engine:** every engine has its own bank with **128 patterns** (1664 in total), all filled with factory
  patterns that suit the sound: bass lines, arpeggios, chords, pads, melodies, ostinatos, drum grooves (techno, house,
  electro, breakbeat, hip-hop, trap, disco, garage, dub, minimal, rock, funk, Latin, half-time, shuffle, ambient),
  organ comping, drones and generative textures, plus experimental patterns. Each one brings a matching factory sound of
  the same engine. Generated by `tools/gen_patterns.py`; the PC test plays all 1664 patterns and checks for hanging notes.
- The pattern selection in the web interface and on the panel shows the bank of the active engine; saving stores into
  that bank. New storage area for patterns: the up to 64 patterns from 0.9.0 and earlier are no longer visible.
  The full backup now only contains patterns you saved yourself; older backups are restored into the Poly VA bank.
- **Firmware update over Wi-Fi (OTA):** under ⚙ Settings → Firmware update. "Check for updates" asks GitHub for the
  latest version and installs it directly if you want; alternatively choose a file (app-only or complete file).
  Two app partitions of 3 MB each: if anything goes wrong, the previous firmware keeps running. Presets, patterns and
  Wi-Fi are kept. **Once**, this version has to be flashed by cable (new partition table).
- **English interface:** language selection under ⚙ (default follows the browser language); all texts, control names,
  switches and messages are translated. English documents: `README.md`, `FEATURES.md`, `ROADMAP.md`,
  `CHANGELOG.md`, `QUICKSTART.md` (today `INSTALL.md`; English has been the main language since 0.10.1, the German
  versions are named `*.de.md`).
- **Audio demo** `docs/MES-demo-sounds.mp3` renewed: four factory patterns with their sound per engine.
- The build additionally puts `esp32_usb_synth.bin` (for the update over Wi-Fi) on branch `firmware`.

## 0.9.0 – 2026-12-03
- **New engine "Ambient" (no. 13):** drone textures from up to 6 detuned oscillators per note (timbre continuously from
  sine to noise band, stacking in octaves, fifths or chords), slow random motion of pitch, partials and filter, noise
  texture with crackle, comb filter, shimmer, attack/release up to 30 s and hold. **Generative:** while a key is held
  (or hold is on), the engine plays bell-like notes of a selectable scale around the held note (sparse/medium/dense,
  range, ring-out, brightness). Own panel, panel pages, MIDI CCs.
- **All 128 slots per engine filled with factory sounds** (1664 in total): slots 17–128 are generated by
  `tools/gen_presets.py` from sound categories per engine (bass, lead, pad, keys, pluck, brass, effects …), plus a block
  of **experimental sounds** ("Exp …") per engine. All sounds are checked on the PC (no clipping, no hanging notes) and
  loudness-matched.
- **Bug fixed – noises/clicks:** the delay (all engines), the String Machine ensemble, the organ rotor and the strings
  engine could read a value outside their buffer because of a rounding error. This could cause clicks, noise or tones
  building up. Found with a memory checker (AddressSanitizer) that now runs over all sounds; the PC test additionally
  detects invalid values in the output.
- **Firmware version right in the header** of the web interface (next to "MES").
- MIDI Bank Select (CC 0) and engine selection (CC 3) now 0–12.

## 0.8.1 – 2026-12-03
- **Analysis of the first performance log:** all engines run without dropouts; typical load 30–55 %, peaks up to about
  80 % with the Poly DCO pads. Only Macro Osc briefly reached 96 % load with only 0.2 ms reserve.
- **Macro Osc, model Additive:** partials via recursion instead of eight table look-ups per voice and sample (much less
  processing time, same sound).
- **Dropout counter corrected:** when an audio stream starts (e.g. when Windows or the DAW opens the input) the buffer is
  briefly empty; this was wrongly counted as a dropout and pushed the reserve to 0 ms.
- **Load display and log split:** additionally "of which engine %" and "of which effects+rest %" (in the header tooltip
  and as columns in the log). This shows whether an engine or the effects cause the load.
- **The log records control moves** (e.g. "Control Model = Additive"), so load peaks without a saved preset can be
  attributed to a sound.

## 0.8.0 – 2026-12-03
- **Versioning:** version number in the file `VERSION`, visible in the web interface (⚙ and tooltip on "MES"), in
  `/api/state` and in the boot log. Plus this changelog, the feature list and the roadmap.
- **Performance log (optional):** under ⚙ Settings → "Performance log" the web interface records CPU load, peak, buffer
  reserve, dropouts, voices, free memory, engine, preset and sequencer state every second, plus events such as engine and
  preset changes. "Download (CSV)" saves the file `mes-protokoll-YYYYMMDD-HHMM.csv` (also opens in Excel). While
  recording, the header shows "● Log". The setting is remembered by the browser.
- The device additionally reports free internal memory (current and minimum) and the uptime.

## 0.7.3 – 2026-12-03
- **Clearer load display:** "CPU x % · reserve y ms". Yellow from 85 % load or below 4 ms reserve, red only at 100 % load,
  below 2 ms reserve or real dropouts. The block peak is in the tooltip (before, the display turned red on single long
  blocks although nothing was audible).

## 0.7.2 – 2026-12-03
- **No more clicks over USB:** audio buffer enlarged from 8 to 16 ms (about 8 ms in reserve, about 4 ms more latency),
  USB task with highest priority, flash in QIO mode at 80 MHz, instruction cache 32 KB.
- **New load display** in the header (CPU, peak, dropouts); boot log every 2 s with the same values.

## 0.7.1 – 2026-12-03
- `LOSLEGEN.md` (today `INSTALL.md`/`INSTALL.de.md`): quick start guide for the ESP32-S3 DevKitC-1 N16R8 (flashing,
  first start, Wi-Fi, MIDI, troubleshooting).
- The build additionally puts the finished firmware on branch `firmware`.

## 0.7.0 – 2026-12-02
- **Name "MES" (Multi-Engine Synth):** USB device "MES", Wi-Fi "MES-Synth", address http://mes.local.
- **12 engines:** additionally Wavetable, Macro Osc, Strings & Mallets, Organ and Chiptune.
- **Preset banks:** 12 banks × 128 slots, 16 factory sounds per engine (192 in total), levels of all factory sounds matched.
- **Banks dialog:** export/import a bank as a file, back up/restore everything.
- **MIDI:** Bank Select (CC 0) plus Program Change.
- NVS partition enlarged to 1 MB (the first flash of this version erases previously saved presets).
- README: enclosure and assembly (Teko 363.8, cut-outs, assembly, wiring).

## 0.6.0 – 2026-12-01
- Three more engines: FM 4-OP, Drums, String Machine.

## 0.5.0 – 2026-12-01
- Switchable engines: Poly VA, Mono 3-OSC, Acid Bass, Poly DCO, each with its own web panel.

## 0.4.0 – 2026-12-01
- Control panel: M5Stack 8Encoder (I²C) and 1.3" ST7789 display (SPI), detected automatically.
- Enclosure concept as a spreadsheet (`docs/gehaeuse-konzept.xlsx`).

## 0.3.0 – 2026-12-01
- Effects: drive, chorus (I / II / I+II), reverb (the delay was added later).

## 0.2.0 – 2026-12-01
- Step sequencer with example patterns and MIDI clock sync, factory sounds, 64 preset and 64 pattern slots.

## 0.1.0 – 2026-12-01
- First version: Poly VA synth on the ESP32-S3 with USB audio (UAC2), USB MIDI and a web interface over Wi-Fi.
- Build in the cloud (GitHub Actions), flashing in the browser without installation.
