# Audio extension MES pro: line out and line in

Draft · [Deutsch](AUDIO-EXTENSION.de.md)

MES pro (Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3) gets line out through a PCM5102A module and line in through a PCM1808 module, both on one I2S controller of the P4 in full duplex. Together the modules cost about €10–15 and need no I2C driver. The ES8311 on the board stays in use for the speaker and microphones.

## Parts

| Module | Function | Specs | Approx. price |
| --- | --- | --- | --- |
| GY-PCM5102 (purple) | line out (DAC) | 32 bit, up to 384 kHz, 112 dB SNR | €3–10 |
| PCM1808 module (purple) | line in (ADC) | 24 bit, up to 96 kHz, 99 dB SNR, inputs with 10 µF coupling capacitors | €3–10 |

## PCM5102A module settings

- Power VIN with **5 V**: the module has its own 3.3 V regulators (ME6211) for the analog and digital parts.
- SCK solder bridge on the top **closed** (SCK to GND): the chip derives its clock from BCK with its PLL.
- Solder bridges on the back: H1L FLT = low, H2L DEMP = low, **H3L XSMT = high**, H4L FMT = low (I2S). Open XSMT = muted output.
- Output through the pin row (LOUT, ROUT, AGND) to jacks in the front panel. Line level, no headphone amplifier.

## PCM1808 module settings

- Power **+5V** (analog) and **3.3** (digital), both required.
- FMY to GND = I2S format; MD1 and MD0 to GND = slave mode.
- SCK gets the master clock of the P4: 256 × sample rate, 12.288 MHz at 48 kHz.
- Full scale at about 1 V RMS: consumer line level fits, studio gear at +4 dBu needs a voltage divider.

## Wiring

| Signal | P4 board | PCM5102 (DAC) | PCM1808 (ADC) |
| --- | --- | --- | --- |
| MCLK | free GPIO | – (SCK bridge to GND) | SCK |
| BCLK | free GPIO | BCK | BCK |
| WS | free GPIO | LRCK | LRC |
| data out | free GPIO | DIN | – |
| data in | free GPIO | – | OUT |
| 5 V | 5 V of the pin header | VIN | +5V |
| 3.3 V | 3.3 V of the pin header | – | 3.3 |
| GND | GND | GND | GND, FMY, MD0, MD1 |

GPIO7 and GPIO8 stay free for I2C (8Encoder and touch).

## Open points

- [ ] Choose free GPIOs for the five I2S signals from the schematic of the Waveshare board
- [ ] Check solder bridges H1L–H4L and SCK on the delivered PCM5102 module
- [ ] Check whether the PCM1808 module has pull-down resistors on FMY, MD0, MD1; otherwise tie them to GND
