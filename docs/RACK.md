# MES Rack: concept for a modular ESP32 compute box

Concept, as of 2026-12-15 · [Deutsch](RACK.de.md) · not on the roadmap, nothing here is implemented

## Summary

A box with plug-in ESP32 compute cards is feasible if each card renders whole tracks or voices and all cards share one audio clock. This paper calls it **MES Rack**: a main card with USB, web interface, sequencer and mixer, plus up to 8 slots for compute and expansion cards.

- **Audio:** cards pass their finished audio along a TDM bus in a chain, 48 kHz, 8 channels per chain, clock from the main card. Added latency about 1–5 ms, depending on card count and buffer size.
- **Control:** SPI with one chip-select line per slot. Notes and parameters use the MES-Swarm packet format, time-stamped to the sample.
- **Firmware:** every compute card runs the normal MES firmware in "card" mode, without Wi-Fi, web and USB. Engines, presets and the note distribution from MES-Swarm are reused.
- **Cost:** about 10–15 € per S3 compute card; a basic setup with 3 compute cards, audio and MIDI is roughly 90–130 € without enclosure.

**Recommendation:** take two cheaper steps first. One, spread voices onto the second S3 core as well; since 0.22.0 it already renders the effects. Two, measure the MES pro with the built-in performance test. In parallel, a cable test with two S3 boards (section "First test") can show whether clock, latency and control work as planned. A custom PCB is only worth it after that.

## Dividing the work

Work is split by track, voice or whole effect, never inside a voice. Each card renders a self-contained piece of audio and delivers it finished. Cards then never have to coordinate within a sample, and each extra card adds almost its full power.

| Mode | What a card renders | Example | Fit |
| --- | --- | --- | --- |
| Track (multitimbral) | a whole track with its own engine, preset and MIDI channel | card 1 drums, card 2 acid bass, card 3 pads | very good, simplest start |
| Voice pool | more voices of the same preset | 8 voices on the main card, 8 on card 1 = 16-voice polyphony | good, needs parameters in sync on all cards involved |
| Layer and split | the second layer or a keyboard zone | layer engine on card 2 instead of the main card | good, the logic already exists in MES and MES-Swarm |
| Effect card | one whole effect for the sum or a send | full-quality reverb on its own card | good, costs one extra buffer of latency |
| Inside one voice | oscillator on card 1, filter on card 2 | – | unsuitable: per-sample exchange, latency in every feedback path |

Two reasons rule out splitting inside a voice. Filters, FM and feedback need the previous sample's result at once, and every trip over the bus costs at least one block of 16 samples (0.33 ms). And the data exchange costs more compute than the second card saves.

The voice pool has one subtlety: a preset with LFO or arpeggiator must run identically on all cards involved. That works because all cards share the same sample counter (see audio bus) and receive parameter changes with time stamps.

## System layout

The rack has three kinds of cards on a common backplane: a main card, compute cards in the audio chain, and expansion cards for I/O.

![MES Rack system layout (labels in German)](rack/architektur.de.png)

The main card sends clock and commands to all cards; finished audio runs from card to card and back to the main card. Expansion cards connect directly to the main card.

- **Main card:** an S3 or P4 with USB, web interface, sequencer and mixer. It can render a track itself. As with the baseboard, either S3 or P4 should fit.
- **Compute cards:** an S3, later also P4, without controls. Each renders one or two tracks, a voice pool or an effect.
- **Expansion cards:** MIDI DIN, audio out and in, controls, CV/Gate. The existing designs in BASEBOARD, AUDIO-EXTENSION, MIDI and CV-GATE become cards in the same slot format.

## Audio bus: TDM chain with a shared clock

The main card generates the only audio clock; all other cards are clock slaves. So every card runs at exactly the same rate, and there are no clicks from clock drift.

**Clock and format**

- Bit clock (BCLK) and word clock (WS) come from the main card, 48 kHz as in MES today (`SYNTH_SAMPLE_RATE`).
- TDM with 8 channels of 32 bits: BCLK = 48,000 × 8 × 32 = 12.288 MHz. S3 and P4 handle this in slave mode, and so does a backplane with short traces.
- 8 channels = 4 stereo stems per chain. The main card can run a second chain on its second I2S controller for 8 stems.
- Every card counts word clocks. This sample counter is identical on all cards and serves as the shared clock for notes, parameters and sequencer.

**Why a chain and not a shared wire**

The ESP32 I2S output drives the line in other cards' time slots too and does not go high-impedance. Several cards on one data wire would therefore collide. So each card receives the TDM stream from its predecessor (input), writes its own channels into it and passes everything on (output). The last card returns to the main card. Both run full-duplex on one I2S controller.

An empty slot would break the chain. A small analog switch per slot (e.g. 74LVC1G3157, about 0.10 €) bridges it while no card is inserted. Alternatively the rule is "fill slots from 1 without gaps".

**Latency**

- Each card delays the passed-through stream by its DMA buffers: about 1.3 ms per card with 2 × 32 frames, about 0.7 ms with 2 × 16 frames.
- With 4 compute cards that adds about 3–5 ms, under 3 ms with small buffers. The main card knows each card's position and evens out the offset between stems with short delays. Otherwise layered sounds from two cards would arrive comb-filtered.
- Notes carry a time stamp "play at sample N" with about 2 ms lead. Timing is then jitter-free even when the control bus is busy.

**Output to codecs**

The final mix does not go through the chain but leaves the main card's second I2S controller as plain stereo I2S to the audio card. Both controllers share one clock source, so everything stays in sync. An ADC for audio input sits in the chain like a compute card and uses two channels.

Important for planning: MES has no I2S driver yet, audio runs over USB only. The driver is needed anyway, for the rack and for the planned MES pro audio extension.

## Control bus and card detection

The control bus is SPI at 10–20 MHz; the main card is master with its own chip-select (CS) per slot. SPI is fast enough to load presets, wavetables or samples in a fraction of a second, and the ESP32 has DMA hardware for it.

| Bus | Speed | Pro | Con | Use |
| --- | --- | --- | --- | --- |
| SPI, CS per slot | 10–20 MHz | fast, DMA, simple | one CS line per slot | control bus, recommended |
| UART | up to approx. 5 Mbit/s | 2 wires, familiar | point to point only, or with bus drivers | first cable test, firmware update via ROM bootloader |
| CAN (TWAI) | 1 Mbit/s | robust, true bus, error checking | slow for presets and wavetables, transceiver per card | only for long cables between boxes |
| I2C | 0.4–1 MHz | 2 wires, already in the project (8Encoder) | slow, fragile with many devices | expansion cards, ID EEPROM |

**Traffic on the control bus**

- The main card polls every 1 ms each card that pulls its interrupt line (IRQ) or has data to receive. One packet carries several time-stamped events.
- Content is the MES-Swarm protocol packets (note, parameter, preset, clock), plus a few rack packets: HELLO, DESCRIPTOR, ASSIGN, LOAD, STATUS.
- STATUS reports load, dropouts and temperature, so the web interface can show load per card like today's performance log.

**Detection at start-up**

1. Each slot has a detect line (PRESENT) that the card pulls to ground. The main card sees at once which slots are occupied and disables the audio bypass there.
2. Three hard-wired address pins per slot tell the card which slot it is in. Its TDM channels follow from that.
3. The main card sends HELLO; the card answers with DESCRIPTOR: card type, chip, firmware version, free memory, voice count, available engines.
4. If the firmware version does not match, the main card writes its own firmware over SPI into the card's second OTA partition and restarts it. As a fallback this works over UART with the RESET and BOOT lines per slot.
5. The main card assigns tracks, voices or effects and sends the presets.

Expansion cards without a processor (MIDI, codec, controls) carry a small I2C EEPROM with their ID (about 0.20 €), so the main card detects them automatically too.

## Firmware layers and relation to existing code

Main card and compute cards run the same MES firmware. A switch at start-up (slot pins or a setting) decides whether a chip is main card, compute card or, as today, a standalone device. So there is one build per chip, and every engine improvement reaches all cards automatically.

| Layer | Main card | Compute card | Existing code |
| --- | --- | --- | --- |
| Controls | web interface with a new "Rack" page, panel, display | none | `web_server.c`, `panel_ui.c` |
| Music | sequencer, arpeggiator, MIDI, distribution to cards | arpeggiator only in voice pool | `seq.c`, distribution modes from `swarm.c` |
| Rack management (new) | detection, assignment, firmware distribution, load display | answer HELLO, report status | new: `rack.c` |
| Protocol | build packets, time stamps | parse packets | `swarm_proto.c`, SysEx 0x40 |
| Sound | own track (optional), mixer per stem, master effects | engines, presets, track effects | `synth.c`, `eng_*.c`, `presets.c` |
| Transport (new) | SPI master, I2S TDM master, output via I2S and USB | SPI slave, I2S TDM slave | new: `rack_bus.c`; USB in `usb_audio_midi.c` |

**Relation to MES-Swarm**

At its core the rack is "MES-Swarm over wire with a return path for audio". Swarm already distributes notes round-robin, as layer or as split to followers and sets clock and position. In the rack the main card is the leader and the cards are followers. Two things are new: audio returns to the main card, and the shared word clock replaces Swarm's clock PLL. The `swarm-protocol` spec in doeklong-common gets a section for a "Rack" transport instead of inventing a second protocol.

**What a compute card gains**

- No Wi-Fi, no web server, no USB: both cores and almost all internal RAM are free for sound. Today (since 0.22.0) the engines run on core 1; core 0 renders the effects and carries UI and networking.
- With two render tasks (one track per core, or half the voices each) a card delivers roughly twice a current MES mini. That is interesting for the MES mini on its own as well.
- Internal effects can stay on the card (reverb per track) or run on the main card as master effects, depending on load.

## Power, connectors and mechanics

The backplane distributes only 5 V; each card makes its own 3.3 V. No card disturbs the others' supply, and the audio card gets its own quiet regulator.

**Power**

- An S3 loaded on both cores without Wi-Fi draws roughly 100–150 mA at 3.3 V, under 0.5 W. Eight compute cards come to about 4 W; with main card, display and codec 6–8 W.
- Supply via a separate USB-C jack with a 5 V / 3 A (15 W) adapter. The USB port to the computer often delivers only 0.5–0.9 A and is enough only for the main card and one compute card.
- Each card: 3.3 V LDO with at least 500 mA (Wi-Fi peaks at boot), 22 µF and 100 nF near the connector. A polyfuse on the backplane protects against shorts.
- Ground as a continuous plane on the backplane; the audio card's analog ground joins at one point only.

**Connectors**

For prototypes and small runs a 2 × 20, 2.54 mm female header per slot is enough (about 1 €). It can be hand-soldered, and a DevKit fits via a small adapter board. A card edge with gold fingers (like PCIe) would be more elegant but costs clearly more to manufacture and only pays off with many cards.

| Signals | Pins | Routing |
| --- | --- | --- |
| 5 V | 4 | all slots |
| Ground | 10 | all, spread between the clock lines |
| BCLK, WS, MCLK | 3 | all (clock from main card) |
| TDM_IN, TDM_OUT | 2 | chain from slot to slot |
| SPI SCK, MOSI, MISO | 3 | all |
| CS, IRQ, PRESENT, RESET, BOOT | 5 | own line per slot |
| Address 0–2 | 3 | hard-wired per slot |
| I2C SDA, SCL | 2 | all (expansion cards, EEPROM) |
| SYNC | 1 | all (start pulse, reserve) |
| MIDI TX, RX | 2 | to the MIDI card |
| Reserve | 5 | – |
| **Total** | **40** | |

**Mechanics**

- Backplane in Eurocard size 160 × 100 mm with 8 slots at 20 mm pitch. Cards 100 × 50 mm, upright, with 3D-printed guide rails.
- The enclosure can extend the existing desk-case concept: cards at the back, panel and display at the front.
- Clock lines run only across the backplane, at most 16 cm. At 12.288 MHz each clock line needs a 22–33 Ω series resistor at the source, or reflections appear.

## Cost per card

An S3 compute card costs about 10–15 €, a basic setup roughly 90–130 € without enclosure. Prices are estimates from experience and the project shopping list (SHOPPING.md), not checked against today's prices.

| Card | Contents | Price approx. |
| --- | --- | --- |
| Backplane, 8 slots | PCB 160 × 100 mm (5 pcs manufactured about 15–25 € incl. shipping), 8 headers, 8 analog switches, polyfuse, USB-C jack | 15–25 € |
| Main card S3 | ESP32-S3-DevKitC-1 N16R8 on adapter (3 on hand) | 10–15 € |
| Main card P4 | Waveshare ESP32-P4 4.3" via ribbon cable, like MES pro | price of the existing board |
| Compute card S3, prototype | DevKitC N16R8 on adapter board | 12–18 € |
| Compute card S3, custom PCB | ESP32-S3-WROOM-1 N16R8 module, LDO, connector, PCB | 9–12 € |
| Compute card P4 | P4 module without display, price and availability to check | approx. 20–30 € |
| Audio card, simple | PCM5102A (line out) and PCM1808 (line in), as in AUDIO-EXTENSION.md | 10–15 € |
| Audio card, multichannel | TDM codec with 6 inputs and 8 outputs (e.g. CS42448), jacks | 25–40 € |
| MIDI card | 6N138 optocoupler, 2 DIN or TRS jacks, EEPROM | 4–8 € |
| Controls card | 8Encoder on I2C or own pots with ADC | 5–20 € |
| CV/Gate card | existing design from CV-GATE.md | as there |
| Power supply | USB-C, 5 V / 3 A | approx. 10 € |

**Example:** backplane, S3 main card, 3 compute cards (prototype), simple audio card, MIDI card and power supply come to about 90–130 €. Add enclosure and small parts, roughly 30–80 € for printing.

## Comparison with MES pro and other paths

The MES pro and the second S3 core deliver more power sooner than the rack; the rack scales without a hard limit. The P4 figures are estimates from datasheets (S3: 2 cores at 240 MHz, P4: 2 cores at 400 MHz with a faster FPU). Nothing is measured yet; the performance test from 0.20.0 can settle it on the MES pro.

| Path | Power vs. MES mini today | Effort | Cost | Limit |
| --- | --- | --- | --- | --- |
| S3 with second render core | up to almost 2× | firmware: render task on core 0, load split | 0 € | Wi-Fi and web share core 0 |
| MES pro (P4) | est. 1.5–2.5×, with second core 3–4× | port runs already, measurement missing | existing board | one chip |
| Two S3 over cable | about 2×, with second core 3–4× | I2S driver, SPI, rack module in firmware | 0 € (DevKits on hand) | test, not a device |
| MES Rack with S3 cards | about +2× per card (both cores free) | firmware as above plus backplane, cards, enclosure | 90–130 € basic setup | 8 slots, 4–8 stereo stems |
| MES Rack with P4 main card | main card renders too, 3 I2S controllers | as above, check P4 pins | plus P4 board | as above |

**Assessment**

- For more voices and full effects on one sound, P4 plus the second core probably gets there without new hardware.
- The rack pays off if MES is to become a multitimbral device with many simultaneous tracks, individual outputs and plug-in I/O. A single chip does not offer that.
- The two are not exclusive: a P4 is the best main card, with 3 I2S controllers, more RAM and the large display.

## First test with two S3 boards over cable

Two of the three DevKits on hand are enough to answer the three core questions: is the shared clock stable, how large is the latency, and is SPI enough for control. No PCB is needed, just 9 jumper wires of at most 10 cm.

| Signal | S3 A (main card) | S3 B (compute card) |
| --- | --- | --- |
| BCLK | I2S master, output | I2S slave, input |
| WS | output | input |
| TDM data | input (from B) | output (to A) |
| SPI SCK, MOSI, MISO, CS | master | slave |
| IRQ | input | output |
| GND | GND | GND, common ground is mandatory |

The test picks its pins from the free baseboard pins (RSV1, RSV2 and the I2S pins). Each board is powered over its own USB cable; A is connected to the computer for USB audio.

**Procedure**

1. Firmware mode "rack test" as a separate build switch, not in the normal release.
2. B renders a test tone with a time marker in the signal and sends it over TDM. A measures the delay, counts dropouts and outputs the tone over USB.
3. A sends time-stamped notes over SPI. B plays the acid engine, A its own track. In the DAW, check whether both tracks line up to the sample.
4. One-hour soak test with full load on B (Organ Rotary Fast, the heaviest load according to the performance test).
5. Results into the performance log: delay, dropouts, load on both cards.

**Success criteria**

- [ ] 0 dropouts in one hour
- [ ] Added latency under 3 ms
- [ ] Note offset between A and B under 1 sample after compensation
- [ ] SPI load on A under 5 % with a dense sequencer pattern

Estimated effort: I2S TDM driver, SPI link and a lean test module, no web interface. The I2S part is then reusable for the MES pro audio extension.

## Risks and open questions

The biggest risk is the firmware and PCB effort, not the technology. The building blocks (I2S slave mode, TDM, SPI with DMA) are known and documented for the ESP32.

| Risk | Effect | Mitigation |
| --- | --- | --- |
| Chain breaks at one card | silence for all cards behind it | analog switch per slot, main card reports the faulty card |
| Latency grows with each card | noticeable from about 5 ms when playing live | small DMA buffers, second chain on the second I2S controller |
| Flash writes stall the cache (known from 0.21.0) | dropouts on the card, clicks in the mix | cards write nothing to flash while sound is playing |
| Firmware versions drift apart | cards misread packets | version check in HELLO, automatic update from the main card |
| Noise on the backplane | clicks, wrong bits | series resistors, ground between clock lines, short traces |
| More parts, more failure points | support and rebuilding harder | one firmware for all, clear card IDs, prototype with DevKits |

**Open questions for Frank**

- Which goal matters more: more voices and effects for one sound, or many tracks at once with individual outputs?
- Should the main card be S3 or P4, or selectable as on the baseboard?
- How many slots make sense: 4 for a compact box, or 8?
- Is a cable test with two S3 boards wanted before any PCB?

**Possible next steps** (only after approval; none of this is on the roadmap)

1. Measure the MES pro with the performance test and evaluate S3 core 0 as a second render core.
2. Build an I2S driver with TDM. It is needed for the MES pro audio extension anyway.
3. Cable test with two S3 boards as described above.
4. If successful: a "Rack" spec in doeklong-common, then draw the backplane and cards.
