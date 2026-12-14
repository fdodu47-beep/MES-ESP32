# MIDI/SysEx protocol: controller mode and MES Bridge

> Copy for reference. The authoritative version lives in the [doeklong-common](https://github.com/fdodu47-beep/doeklong-common/tree/main/specs) repository.

Draft 0.1 · [Deutsch](sysex-protocol.de.md)

MES has two controller modes:

- **CC absolute** (stage 1): works with the built-in VCV module MIDI-Map, no plugin needed.
- **Bridge** (stage 2): relative encoders plus SysEx feedback for the display, together with the VCV module *MES Bridge*.

All controller data uses **MIDI channel 16**, so it does not mix with notes for the engines.

## Controller messages (MES → computer)

| Element | Message | CC absolute | Bridge |
| --- | --- | --- | --- |
| Encoders 1–8 | CC 16–23 | value 0–127; MES keeps the state per encoder and page | relative: 64 = no change, 65–79 = +1…+15, 63–49 = −1…−15 |
| Encoder buttons 1–8 | CC 24–31 | 127 = pressed, 0 = released | as CC absolute |
| Fine mode | Shift held | half step size | the Bridge divides deltas by 8 |

MES bundles encoder movement every 10 ms into one message, so the USB bus does not overflow when turning fast.

## SysEx frame (Bridge only)

`F0 7D 4D 45 53 <version> <command> <data…> F7`

- `7D` is the manufacturer ID for non-commercial and development use. A product that is sold would need its own ID.
- `4D 45 53` = "MES" in ASCII, `version` = `01`.
- All data bytes are 0–127. Text is 7-bit ASCII terminated by `00`. 14-bit values are two bytes, most significant first.

## Commands VCV → MES

| Command | Name | Data | Purpose |
| --- | --- | --- | --- |
| `01` | HELLO_ACK | protocol version | reply to HELLO, Bridge is ready |
| `10` | MODULE | page, page count, module name (max. 24), plugin name (max. 16) | header line on the display |
| `11` | PARAM | slot 0–7, name (max. 12), type (0 continuous, 1 stepped, 2 switch), step count (14 bit) | label of an encoder |
| `12` | VALUE | slot, value (14 bit), display text (max. 10, e.g. "1.2 kHz") | current value, also when changed with the mouse in VCV |
| `13` | EMPTY | slot | slot without parameter, display shows "–" |
| `20` | METER | 8 levels, 0–127 each | level meter (stage 3) |
| `21` | SCOPE | 64 points, 0–127 each | small oscilloscope (stage 3) |

## Commands MES → VCV

| Command | Name | Data | Purpose |
| --- | --- | --- | --- |
| `00` | HELLO | firmware version (3 bytes), capabilities (bit mask: display, scope, fine mode) | sign-on, every 2 s until HELLO_ACK |
| `30` | PAGE | 0 = back, 1 = next, 2–127 = page directly | page switching for more than 8 parameters |
| `31` | REFRESH | – | request all MODULE, PARAM and VALUE data again |
| `32` | MODE | 0 = Bridge active, 1 = encoders control the MES engine | combined mode: the Bridge ignores encoders while 1 is set |
| `40` | SWARM | swarm packet in 7-bit groups, see [swarm-protocol.md](swarm-protocol.md) | MES-Swarm over USB MIDI, both directions |

## Rules

- The Bridge sends VALUE only on change and at most 30 times per second per slot.
- When the selected module in VCV changes, the Bridge sends MODULE, then PARAM and VALUE for all 8 slots.
- Unknown commands are ignored, so older firmware works with a newer Bridge and vice versa.
- The Bridge talks only to a MIDI device whose name contains "MES".

## Example

Encoder 3 shows the cutoff of the Fundamental VCF at 1.2 kHz (value 9000 of 16383):

```
F0 7D 4D 45 53 01 11 02 43 75 74 6F 66 66 00 00 00 00 F7   PARAM: slot 2, "Cutoff", continuous
F0 7D 4D 45 53 01 12 02 46 28 31 2E 32 20 6B 48 7A 00 F7   VALUE: slot 2, 9000, "1.2 kHz"
```

## Open points

- MES currently receives MIDI in omni mode and maps CCs to engine parameters (MIDI learn and default CCs). The controller mode must make sure that CC 16–31 on channel 16 does not also change engine parameters.
- Do the encoders of the M5Stack 8Encoder have push buttons, and how many detents per turn?
- Display layout for 240 × 240 pixels: 8 slots in 2 columns of 4 rows plus a header line.
