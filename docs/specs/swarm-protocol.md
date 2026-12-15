# MES-Swarm: protocol for linking devices

> Copy for reference. The authoritative version lives in the [doeklong-common](https://github.com/fdodu47-beep/doeklong-common/tree/main/specs) repository.

Draft 0.4 · [Deutsch](swarm-protocol.de.md)

MES-Swarm links several MES devices (MES mini, MES pro, later also the MES Bridge in VCV Rack) over radio. The devices
run on the same clock, one device can spread notes across all of them and remote-control the others. **Audio is not
transmitted:** every device outputs its own sound (USB or line out).

## Goals and limits

| Goal | Value |
| --- | --- |
| Clock deviation between two devices | below 1 ms (target), below 3 ms (limit) |
| Delay of a note from leader to follower | below 5 ms |
| Devices per group | up to 8 |
| Groups on the same channel | 16 |
| Router required | no (ESP-NOW); for the MES pro a shared Wi-Fi network (UDP) |

## Transport

- **ESP-NOW** is the default: broadcast to `FF:FF:FF:FF:FF:FF`, no router, no pairing. A packet holds at most
  **250 bytes** (ESP-NOW v1). The larger packets of ESP-NOW v2 are not used, so that all devices stay compatible.
- **UDP** over the shared Wi-Fi network, port `47460`, for devices without ESP-NOW. On the MES pro the Wi-Fi runs
  through the ESP32-C6 with esp_hosted, which does not pass ESP-NOW through (checked December 2026: esp_hosted only
  forwards the ESP-NOW init setting, there is no send or receive path). The packet content is the same.
  - HELLO, BYE and PANIC go as broadcast to `255.255.255.255`, so that devices find each other.
  - All other packets go directly (unicast) to every member that was heard over UDP in the last 4 s but not over
    ESP-NOW in the last 3 s. A router holds back broadcasts and multicasts until its next beacon (often 100–300 ms),
    direct packets are forwarded at once. Multicast (`239.77.69.83` in draft 0.1) is therefore not used.
  - The sender address of a received UDP packet is the member's address for direct packets.
- A device with ESP-NOW (MES mini) sends on **both** transports when it has a network. A packet can then arrive twice;
  the second copy is dropped by sender and sequence number. So an MES pro can join a swarm of MES minis.
- ESP-NOW transmits on the channel the Wi-Fi is currently using. All ESP-NOW devices of a group must use **the same
  Wi-Fi channel**: if a device is connected to a router, the router sets the channel. UDP devices must be in **the same
  network** as the others: connected to the same router, or as a client of a device's access point.
- Over USB MIDI (for the MES Bridge) a packet is wrapped in SysEx, see *Bridge over MIDI*.

## Roles

- **Leader:** sets clock and transport, spreads notes, may remote-control. Exactly one per group.
- **Follower:** follows the clock, plays received notes, accepts remote control.
- **Role selection:** by default the role is set on the device (*Leader* or *Follower*). In *Auto*, the device with
  the highest priority becomes leader; on a tie, the lower device ID wins. A new leader is only chosen after 3 s
  without a HELLO from the current one.
- **Leader loss:** followers keep running at the last tempo, the sequencer does not stop. After 2 s without a leader
  they end all notes the leader started (no hanging notes).

## Packet layout

All numbers are little-endian. A 12-byte header is followed by the payload.

| Byte | Field | Content |
| --- | --- | --- |
| 0–1 | magic | `4D 57` ("MW") |
| 2 | version | `01` |
| 3 | type | packet type, see below |
| 4 | group | group 0–15 |
| 5 | flags | bit 0 = from leader, bit 1 = repeat |
| 6–9 | src | device ID: the lower 4 bytes of the Wi-Fi MAC address |
| 10–11 | seq | sequence number per sender, to detect duplicates and losses |

The payload follows, at most 238 bytes. A device drops packets with another group, an unknown version or a sequence
number it has already seen. Unknown types are ignored.

## Packet types

| Type | Name | Sender | Payload | When |
| --- | --- | --- | --- | --- |
| `01` | HELLO | all | platform (u8: 0 mini, 1 pro, 2 VCV), firmware (3 × u8), role (u8: 0 follower, 1 leader, 2 auto), priority (u8), free voices (u8), engine (u8), name (16 chars, padded with `00`) | every second |
| `02` | BYE | all | – | when leaving the swarm |
| `10` | BEAT | leader | leader time (u64, µs), tempo (f32, BPM), tick (u32, 24 per quarter), running (u8), pattern (u16) | on every quarter note, at least every 250 ms |
| `11` | TRANSPORT | leader | command (u8: 0 stop, 1 start, 2 continue, 3 locate), execution time (u64, leader time in µs), tick (u32) | on every change, sent twice 10 ms apart |
| `12` | SYNC_REQ | follower | t1 (u64, own time when sending) | every 2 s, every 250 ms during the first 10 s |
| `13` | SYNC_RESP | leader | target (u32), t1 (u64), t2 (u64, leader time on receipt), t3 (u64, leader time when sending) | reply to SYNC_REQ |
| `20` | NOTE | leader | target (u32, 0 = all), status (u8, MIDI note on/off with channel), note (u8), velocity (u8) | immediately |
| `21` | VOICEMAP | leader | mode (u8: 0 off, 1 round robin, 2 layer, 3 split), count (u8), per member: ID (u32), voices (u8), lowest note (u8), highest note (u8) | on change and every 5 s |
| `22` | PLAYED | all | note (u8), velocity (u8, 1–127), generation (u8: 0 = played by a person or the sequencer, 1–3 = answer) | for every note on the device itself plays, sent within 5 ms |
| `23` | KEY | leader | root (u8, 0 = C … 11 = B), scale (u8: 0 major, 1 minor, 2 dorian, 3 major pentatonic, 4 minor pentatonic, 5 chromatic) | right after VOICEMAP |
| `30` | PARAM | leader | target (u32), parameter (u16, index as in `synth.h`), value (f32) | on change, at most 30 times per second per parameter |
| `31` | PRESET | leader | target (u32), engine (u8), bank (u8), slot (u8) | on change |
| `32` | PATTERN | leader | target (u32), pattern index (u16) | on change |
| `7F` | PANIC | all | – | all notes off on all devices |

Target `0` means "all followers". PARAM, PRESET and PATTERN are only accepted if leader and follower report the same
firmware major and minor version in HELLO, because the parameter index may change between versions.

## Clock synchronisation

1. **Time alignment:** the follower measures its offset to leader time like NTP: it sends SYNC_REQ with t1, the
   leader replies with t2 and t3, the follower records t4 on receipt.
   Offset = ((t2 − t1) + (t3 − t4)) / 2, round trip = (t4 − t1) − (t3 − t2).
   Of the last 8 measurements, the one with the shortest round trip counts.
2. **Following the clock:** from BEAT the follower knows which tick belongs to which leader time. It converts this to
   its own time and, in every audio block (1 ms), hands the due ticks to its sequencer like a MIDI clock. If it is
   behind, it catches up with at most 3 ticks per block; if it is ahead, it waits. If the deviation exceeds a quarter
   note (24 ticks), it jumps straight to the right position. BEAT packets are only used after the first time
   alignment.
3. **Start and stop:** TRANSPORT names the start time at the leader. A follower that receives the packet a few
   milliseconds later catches up on these ticks at once. A start in the future is allowed as well: the follower then
   waits until that time.
4. **Joining:** a follower that joins a running swarm comes in on the next sixteenth note matching the leader's
   position (step = tick / 6 modulo pattern length).
5. For the sequencer, Swarm is a clock source like MIDI clock. If MIDI clock from a DAW arrives at the leader, it takes
   priority; the leader passes the DAW clock on to the swarm.

## Spreading notes

The leader receives notes (keyboard, DAW, sequencer, arpeggiator) and spreads them according to VOICEMAP:

- **Off:** every device only plays what it receives itself.
- **Round robin:** each new note goes to the member with the most free voices, the leader included.
- **Layer:** each note goes to all members (sounds stacked).
- **Split:** each member has a note range.

A note off always goes to the device that received the note on. Note offs are repeated once after 20 ms (flag
*repeat*), because ESP-NOW broadcasts are not acknowledged. A duplicate note off does no harm.

## Swarm music: devices answer each other

Besides spreading notes, every device can answer what the others play. Each device plays its own voice; the swarm
becomes a small ensemble.

1. **Listening:** every device reports the notes it plays with PLAYED (keyboard, DAW, sequencer, arpeggiator and its
   own answers). Note offs are not sent. A device never answers its own packets.
2. **Key:** the leader sends its key with KEY. Followers use the leader's key; without a leader every device uses its
   own setting. Answers are always snapped to this scale. With *automatic key* (default) the leader estimates the key
   from the played notes of all devices (generation 0 only): a pitch-class histogram, weighted by velocity and decaying
   by 25 % every 2 s, is correlated with the Krumhansl-Kessler profiles for all 24 major and minor keys. A new key
   applies once it wins twice in a row with a correlation of at least 0.5.
3. **Density:** a device answers at most *max per bar* notes per bar (1–8 or unlimited) and, if set, only notes on the
   beats or at the start of a bar (within ±3 ticks of the shared clock; without a clock, a minimum gap of a quarter
   note or a bar).
4. **Answering:** a device with answering switched on rolls against its probability (0–100 %) for every PLAYED it
   hears. If it answers, it schedules notes according to its character:

   | Character | Answer |
   | --- | --- |
   | Echo | the same note after *delay* sixteenths |
   | Harmony | a third, fifth, sixth or octave above (2, 4, 5 or 7 scale steps), after *delay* |
   | Counter | two notes moving downwards (2–4 scale steps below, then one more), on the offbeat after *delay* |
   | Rhythm | a short motif of root, fifth and root on varying sixteenths, starting after *delay* |

   An octave shift of −2 to +2 applies on top. *Delay* is 1–16 sixteenths.
5. **Timing:** while the swarm clock runs, answers land on the sixteenth grid of the leader (position from the clock
   model). Without a running clock the device counts sixteenths from the moment it heard the note, at its own tempo.
6. **Generations:** an answer is reported with PLAYED and generation + 1, so other devices can answer it in turn. A
   device only answers notes whose generation is below its depth (1–3). Each generation is quieter (85 %, 70 %, 55 %
   of the velocity, at least 20), so chains fade out and cannot grow without limit.

## Security

- ESP-NOW broadcasts are not encrypted. The group is only a filter, not a protection.
- A follower accepts remote control (PARAM, PRESET, PATTERN) only if this is allowed on the device (default: on).
- Possible later: pairs with encrypted unicast (ESP-NOW keys) once the group consists of fixed devices.

## Bridge over MIDI

For members without radio (MES Bridge in VCV Rack over USB), a swarm packet is wrapped in SysEx, see
[sysex-protocol.md](sysex-protocol.md):

`F0 7D 4D 45 53 01 40 <packet in 7-bit groups> F7`

Every 7 bytes of the packet become 8 MIDI bytes: first one byte with the top bits of the following 7, then the 7
bytes with their top bit cleared. The MES device on USB forwards such packets into the swarm and back.

## Example

Leader with ID `A1 B2 C3 D4` sends BEAT at 120 BPM, tick 96 (bar 2, first quarter), sequencer running, pattern 5:

```
4D 57 01 10 00 01 D4 C3 B2 A1 2A 00     header: BEAT, group 0, from leader, number 42
40 42 0F 00 00 00 00 00                 leader time 1,000,000 µs
00 00 F0 42                             tempo 120.0
60 00 00 00                             tick 96
01                                      running
05 00                                   pattern 5
```

## Open points

- How much delay does the MES pro add over SDIO and the router? Measure with an MES mini and an MES pro.
- Swing currently only applies on the leader; followers play straight sixteenths while they follow the clock.
- How stable is the clock while Wi-Fi also serves the web interface? Measure with two devices, either with an
  oscilloscope on a gate output each or by recording both USB outputs.
- Should patterns themselves (not just the index) be transferred? A pattern is larger than one packet and would need
  fragments.
- Does the swarm need its own channel scan when no router is present?
