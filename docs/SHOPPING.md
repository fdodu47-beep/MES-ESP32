# MES – Shopping list

**English** | [Deutsch](SHOPPING.de.md)

As of 5 December 2026. Prices include VAT, excluding shipping, from German shops. Prices and availability change all
the time; the links are examples and the same parts are often sold elsewhere. "approx." = guide value without a
checked offer.

## 1. Synth (required)

| Part | Purpose | Source | Price |
|---|---|---|---|
| ESP32-S3-DevKitC-1 N16R8 | the heart of the synth | already on hand (diymore, 3 pieces) | – |
| USB-C data cable | audio and MIDI to the computer | – | – |

## 2. Control panel (supported by the firmware)

| Part | Purpose | Source | Price |
|---|---|---|---|
| M5Stack 8Encoder Unit (U153) | 8 push encoders, RGB LEDs, toggle switch (I²C on GPIO 1/2) | [Berrybase](https://www.berrybase.de/en/m5stack-8-encoder-unit-stm32f030) | €18.70 |
| Waveshare 1.54" LCD (18079), ST7789, 240×240, SPI | display (GPIO 9–14), with 8-pin cable | [welectron](https://welectron.com/Waveshare-18079-154inch-LCD-Module) | €9.90 |
| M5Stack Grove2Dupont (A096), 5 + 5 cables | 8Encoder to the board's pin headers | [openelab](https://openelab.io/products/m5stack-grove2dupont) | €5.45 |
| **Total** | | | **approx. €34** |

The Waveshare display measures 50 × 35 mm with a 27.72 × 27.72 mm active area – relevant for the case.

## 3. Buttons (optional, firmware support to follow)

| Part | Purpose | Source | Price |
|---|---|---|---|
| Panel push button Ø 12 mm, momentary, with nut (e.g. APEM 1212A2) | start/stop, page ±, preset ± (5 pcs) | [RS Components](https://de.rs-online.com/web/p/drucktaster-schalter/2675090) | €7.53 each |
| Alternative: simple 12×12 mm tactile switches with caps | budget option on perfboard | Berrybase, Reichelt | approx. €0.20–0.50 each |

## 4. Case and assembly

| Part | Purpose | Source | Price |
|---|---|---|---|
| Perfboard approx. 100 × 70 mm | carrier for the board and wiring | Berrybase, Reichelt | approx. €2–4 |
| Female headers 2.54 mm (2 × 22-pin or by the metre) | make the board pluggable | Berrybase, Reichelt | approx. €2 |
| M3 heat-set inserts (100 pcs) | threads in 3D-printed parts | [RS Components (RS PRO)](https://de.rs-online.com/web/p/gewindeeinsatze/2065491) | €9.38 |
| Screw assortment M2/M2.5/M3 with standoffs | display, perfboard, lid | hardware store, Amazon | approx. €10–15 |
| Self-adhesive rubber feet | non-slip | hardware store, Amazon | approx. €3–5 |

If you don't print yourself: have the case printed via [Craftcloud](https://craftcloud3d.com/de/p/3d-printing-services),
approx. €30–80 (FDM), see section 6.

## 5. 3D printer and accessories (optional)

| Part | Purpose | Source | Price |
|---|---|---|---|
| Bambu Lab A1 (256 × 256 × 256 mm) | print the case yourself | [price comparison billiger.de](https://www.billiger.de/baseproducts/116934-bambu-lab-a1) | from €265.00 |
| … or Bambu Lab A1 Combo (with AMS lite, 4 colours) | multi-colour labelling | [price comparison billiger.de](https://www.billiger.de/baseproducts/116934-bambu-lab-a1) | from €369.00 |
| **chosen:** Bambu Lab P1S Combo (enclosed, with AMS, 4 colours) | ASA/ABS for heat-resistant cases, faster | [price comparison heise](https://preisvergleich.heise.de/bambu-lab-p1s-combo-a3013788.html) | approx. €470–530 |
| … or Bambu Lab P2S Combo (P1S successor, with AMS 2 Pro) | like P1S, newer technology | [price comparison billiger.de](https://www.billiger.de/baseproducts/116935-bambu-lab-p2s) | from €699.00 |
| Bambu PETG HF, 1 kg | case material | [Bambu Lab EU store](https://eu.store.bambulab.com/de/products/petg-hf) | €22.99 (4+ rolls €16.99–19.99) |
| second roll in a contrast colour (e.g. white) | labelling via colour change | as above | €22.99 |
| Digital caliper 0–150 mm (e.g. KS Tools 300.0532) | measure the modules | [price comparison check24](https://preisvergleich.check24.de/ul/messschieber/FA5Q11W18WA17-ks-tools-3000532-digital-messschieber-0-150-mm.html) | approx. €21–25 |
| Isopropyl alcohol 99 % | degrease the build plate | drugstore, pharmacy | approx. €5–10 |
| Side cutters, deburring tool | finishing | hardware store | approx. €10 |
| Soldering iron (if you don't have one) | heat-set inserts, wiring | hardware store, Reichelt | approx. €20–40 |

Note: the A1 is an open-frame printer – ideal for PLA and PETG. In the Black Friday sale until 1 Dec 2026 it cost
€239; Bambu Lab runs such promotions regularly.

P1S/P2S are worth it if the case should be ASA (heat- and UV-resistant, e.g. for stage or car use) – that needs an
enclosed printer. With PLA and PETG the print quality is practically the same as on the A1.

## 6. Printing services (instead of your own printer)

| Provider | Notes | Link |
|---|---|---|
| Craftcloud | price comparison across many print services, based in Germany | [craftcloud3d.com](https://craftcloud3d.com/de/p/3d-printing-services) |
| JLC3DP | usually the cheapest, ships from China | [jlc3dp.com](https://jlc3dp.com/de) |
| Hubs (Protolabs) | fast, 2 days within Germany | [hubs.com](https://www.hubs.com/de/3d-druck/deutschland/) |

Guide value for the desktop case: FDM approx. €30–80, MJF (nylon, very clean surface) approx. €80–200.

## 7. New platform (planned)

| Part | Purpose | Source | Price |
|---|---|---|---|
| Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 (standard version, no camera) | faster CPU, 4.3" touch display 480 × 800, audio codec, Wi-Fi via ESP32-C6 | [Waveshare](https://www.waveshare.com/esp32-p4-wifi6-touch-lcd-4.3.htm?sku=33874) | $33.99 (plus shipping/import duties) |
| Pin header 2 × 20, 2.54 mm (male) | access to the 40-pin header (8Encoder, MIDI etc.) | Berrybase, Reichelt | approx. €1 |

With this board the 1.54" display from section 2 and the codec board from section 8 are probably no longer needed.
The 8Encoder stays useful (I²C on GPIO 7/8). Before buying: confirm that the "USB OTG" USB-C port works in device
mode (USB audio to the computer).

## 8. Extensions (later)

| Part | Purpose | Source | Price |
|---|---|---|---|
| PCM5102A I2S DAC module with 3.5 mm jack | analogue line/headphone output (GPIO 4/5/6) | e.g. eBay | approx. €5–10 |
| **MIDI, option A: DIN (classic)** | | | |
| 2 × panel DIN socket 5-pin (180°) | MIDI in and MIDI out on the rear panel | Reichelt, Berrybase | approx. €1–2 each |
| **MIDI, option B: 3.5 mm jack (TRS type A)** | | | |
| 2 × 3.5 mm stereo panel jack with nut | MIDI in and MIDI out, space-saving | Reichelt, Berrybase | approx. €0.50–1 each |
| 2 × adapter cable TRS type A to DIN (check for "type A") | connect classic DIN devices | music shop, Amazon | approx. €5–10 each |
| **MIDI, both options** | | | |
| Resistors 10 Ω and 33 Ω | MIDI out (UART1 TX, GPIO 17) | Reichelt, Berrybase | approx. €0.20 |
| Optocoupler H11L1 or PC900V (3.3 V capable), 220 Ω, diode 1N4148, pull-up 1–4.7 kΩ | MIDI in (UART1 RX, GPIO 18) | Reichelt, Berrybase | approx. €2–3 |
| Codec board WM8960 or ES8388 (instead of PCM5102A) | analogue input **and** output with headphone amp (planned) | e.g. eBay, AliExpress | approx. €6–10 |
| Waveshare ESP32-P4-WIFI6-DEV-KIT | more powerful platform | [Waveshare](https://www.waveshare.com/esp32-p4-wifi6-dev-kit.htm?sku=32054) | $18.99 (plus shipping/import duties) |

## Overview

| Package | approx. cost |
|---|---|
| Control panel (section 2) | €34 |
| Buttons, simple version | €3 |
| Case small parts (section 4) | €25–30 |
| Have the case printed | €30–80 |
| … or own A1 printer + 2 rolls of PETG + accessories | approx. €350–400 |
| … or own P1S Combo printer + 2 rolls of ASA + accessories | approx. €600–650 |
| Extensions DAC + MIDI | approx. €10–15 |
