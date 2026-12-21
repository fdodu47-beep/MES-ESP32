# MES on the Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 (phase 1, work in progress)

[Deutsch](ESP32-P4.de.md) · **English**

This guide applies to the branch `p4-port`. The ESP32-S3 stays supported; both firmware files are built from the same
code base.

## What works in phase 1

| Area | Status |
|---|---|
| Sound generation, sequencer, presets, patterns | taken over unchanged from the S3 |
| USB audio (48 kHz stereo) + USB MIDI | via the **"USB OTG"** port (high speed, one packet per millisecond as on the S3) – **test on the board** |
| Wi-Fi, web interface, mes.local, update over Wi-Fi | via the ESP32-C6 on the board (esp_hosted, SDIO) – **test** |
| Display | existing panel graphics at double size (480 × 640) in portrait, can be rotated by 180° in the web interface (touch rotates with it) |
| Touch | bar at the bottom: 8 fields = 8 encoders (swipe = turn, tap = press), bar "FINE" = fine adjustment |
| 8Encoder (optional) | on the pin header GPIO7 (SDA) / GPIO8 (SCL), shares the bus with the touch controller |
| BOOT button | GPIO35 (test): short = next preset, 1–4 s = panic, > 5 s = reset Wi-Fi |
| RGB LED | not present on this board |
| Speaker/codec ES8311 | not used yet |

A new touch interface with LVGL (engine panel, rack, sequencer grid) follows in phase 2.

## Getting the firmware

Every push to the branch `p4-port` also runs the job **"Firmware bauen (ESP32-P4, Waveshare 4,3")"** in GitHub
Actions (tab **Actions → Build**). At the bottom of the run's page you find the package **`firmware-esp32p4`** with

- `esp32p4-usb-synth-komplett.bin` – complete firmware, flashed at address **0x0**
- `esp32p4_usb_synth.bin` – the program only, for later updates over Wi-Fi

After the merge into `main`, both firmwares (S3 and P4) go to the branch `firmware` and into the GitHub release.
Then **Settings → Firmware update → Check for update** on the P4 finds `esp32p4_usb_synth.bin` automatically.
Until then, load `esp32p4_usb_synth.bin` or `esp32p4-usb-synth-komplett.bin` with **Choose file …**
(the P4 rejects the S3 files and vice versa).

## Flashing

1. Connect the board to the computer via the **"USB TO UART"** port.
2. Open <https://espressif.github.io/esptool-js/> in Chrome/Edge, baud rate 921600, **Connect**.
   If it hangs at "Waiting for power-on sync": hold **BOOT** and briefly cut the board's power.
3. The first time, **Erase Flash**, then flash `esp32p4-usb-synth-komplett.bin` at **0x0**, then press **RST**.

## Testing (please report the results)

1. Do the **boot screen and panel** appear on the display? Is the image the right way up?
2. **Touch bar**: tapping field 1 selects page 1, swiping up on field 3 turns encoder 3 up.
   If the bar reacts in the wrong place (mirrored/swapped), please describe where.
3. **USB audio/MIDI**: second cable to **"USB OTG"**. Does the computer detect "MES" as a sound card and MIDI device?
   Does it sound clean? The header of the web interface shows CPU load and headroom.
4. **Wi-Fi**: does the access point "MES-XXXX" (password `synth1234`) appear? Open http://192.168.4.1, then switch to
   your home network and try http://mes.local.
5. **Console** (if something does not work): read the boot messages on "USB TO UART", e.g. with the flasher window or
   PuTTY (115200 baud). Lines with `display`, `usb`, `wifi`, `esp_hosted` and the chip revision are of interest.

## Known risks

- **Chip revision**: the firmware is built for ESP32-P4 revision v3.0 and later (like the Waveshare examples). Older
  pre-series chips (v1.x) do not start with it.
- **Wi-Fi co-processor**: host side esp_hosted 1.4 as in the Waveshare examples. If the firmware on the C6 does not
  match, Wi-Fi does not start; the C6 then has to be updated once.
- **Touch orientation** and **USB high-speed audio** are untested.

## Building it yourself

Install ESP-IDF **5.5.5** or newer (5.x), then in the project folder:

```
idf.py set-target esp32p4
idf.py build
```

For the ESP32-S3 use `idf.py set-target esp32s3` accordingly (ESP-IDF 5.3 or newer).
