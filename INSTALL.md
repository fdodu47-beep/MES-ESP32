# MES – Installation (ESP32-S3 DevKitC-1 N16R8)

[Deutsch](INSTALL.de.md) · **English**

For a first test you only need the board and a USB-C **data cable** (charge-only cables do not work). The rotary encoders and the display can be added later; the firmware detects them at start-up.

## What is where

| File | Purpose |
|---|---|
| `esp32-usb-synth-komplett.bin` | The complete firmware (bootloader, partition table, program) in one file, flashed at address **0x0**. Download: on GitHub under **[Releases](https://github.com/fdodu47-beep/MES-ESP32/releases/latest)** (latest version) or on branch **`firmware`**. |
| `esp32_usb_synth.bin` | The program only, for the **update over Wi-Fi** (see below); also under Releases |
| `VERSION.txt` (branch `firmware`) | Which version the firmware is |
| `docs/webinterface-vorschau.html` | The web interface to try out in the browser, without a board |
| `README.md` | Everything in detail: engines, presets, sequencer, panel, enclosure, troubleshooting |

## 1. Flashing (once, about 2 minutes)

1. Put the board into **download mode**: hold **BOOT**, press **RST** briefly, release **BOOT**.
2. Connect the **"USB"** port to your computer. This way no driver is needed.
   *(Alternatively the "COM" port works without BOOT/RST; Windows usually installs a driver for it automatically.)*
3. Open the Espressif flasher in **Chrome or Edge**: <https://espressif.github.io/esptool-js/>
4. Baud rate **921600**, click **Connect** and choose the port "USB JTAG/serial debug unit" (or "USB-Enhanced-SERIAL" on the COM port).
5. Enter `0x0` as **Flash Address**, choose `esp32-usb-synth-komplett.bin` and click **Program**.
6. When "Leaving…" appears, press **RST** once.

If the board had other firmware before, click **Erase Flash** once first.

## 2. First start

- Keep (or move) the cable on the **"USB"** port. The computer detects **"MES"** as a sound card (48 kHz) and as a MIDI device.
- Choose "MES" as the input in your audio program or DAW to hear the synth.

## 3. Web interface

1. Connect to the Wi-Fi network **"MES-XXXX"**, password **`synth1234`**. `XXXX` are the last 4 hex digits of the MAC address, e.g. "MES-129C", so several devices can be told apart during first setup. The name is also shown in the boot log on the COM port.
2. Open **http://192.168.4.1** in the browser.
3. Play on the on-screen keyboard or start a sequencer pattern. The sound arrives at the computer over USB. For a first impression: **⚙ Settings → Demo** plays four songs live (also recordable as WAV).
4. Use the **gear (⚙ Settings)** to connect the board to your home network. After that it is reachable at **http://mes-xxxx.local** (e.g. http://mes-129c.local, same ID as the access point, lower case). With only one device on the network **http://mes.local** works too; with several devices this short name is not unique.

## 4. MIDI

- **Program Change** 0–127 selects the sound in the current bank.
- **CC 0 (Bank Select)** 0–12 selects the engine/bank, **CC 3** switches the engine directly.
- Without a computer: the **BOOT** button jumps to the next sound.
- **MIDI sockets** (with the [MIDI module](docs/MIDI.md)): IN works right away. Notes on OUT and thru are switched on in the web interface under "Arpeggiator & play aids".

## Later updates over Wi-Fi

From version 0.10.0 on you no longer need a cable for updates: **⚙ Settings → Firmware update**.
- **Check for updates** asks GitHub for a newer version and installs it directly if you want (the computer needs internet access for this).
- Or **Choose file**, select `esp32_usb_synth.bin` or `esp32-usb-synth-komplett.bin`, then **Install**.
- Presets, patterns and Wi-Fi settings are kept. If something goes wrong, the previous firmware keeps running.
- The firmware is checked with SHA-256 and a full backup is downloaded beforehand. From 0.11 on, new firmware first runs on trial and the synth returns to the previous one by itself if it does not start stably (flash 0.11 once by cable for this).

Flashing by cable (step 1), however, always erases the entire memory. Back up first with **Banks → Download full backup**.

## Language

The interface is in English by default. Under **⚙ Settings → Language / Sprache** switch it to **Deutsch**; the browser remembers the choice.

## Checking performance

The header shows **"CPU x % · reserve y ms"**, i.e. how busy the synth is. Normal values are a reserve of about 8 ms and a CPU load below 85 %. For a detailed analysis, switch on **⚙ Settings → Performance log → Record**, play the sounds and then click **Download (CSV)**. The file opens in Excel and can be shared for analysis.

## If something goes wrong

| Problem | Solution |
|---|---|
| The browser finds no port | Use a data cable, repeat download mode (hold BOOT, press RST), try another USB port on the computer |
| The computer does not detect "MES" | The cable is on "COM" instead of "USB", or RST was not pressed after flashing |
| The Wi-Fi network "MES-XXXX" does not appear | Press RST once and wait 10 seconds |
| Clicks | Increase the buffer in the DAW, set the delay mix to 0 for a test |

If you run into problems, a photo of the board or the message from the flasher window helps, e.g. in an issue on GitHub.
