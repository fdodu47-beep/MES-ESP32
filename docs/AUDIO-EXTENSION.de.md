# Audio-Erweiterung MES pro: Line-Out und Line-In

Entwurf · [English](AUDIO-EXTENSION.md)

MES pro (Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3) bekommt Line-Out über ein PCM5102A-Modul und Line-In über ein PCM1808-Modul, beide zusammen an einem I2S-Controller des P4 im Vollduplex-Betrieb. Die Module kosten zusammen rund 10–15 € und brauchen keinen I2C-Treiber. Der ES8311 auf dem Board bleibt für Lautsprecher und Mikrofone.

## Bauteile

| Modul | Funktion | Kennwerte | Preis ca. |
| --- | --- | --- | --- |
| GY-PCM5102 (lila) | Line-Out (DAC) | 32 Bit, bis 384 kHz, 112 dB SNR | 3–10 € |
| PCM1808-Modul (lila) | Line-In (ADC) | 24 Bit, bis 96 kHz, 99 dB SNR, Eingänge mit 10-µF-Koppelkondensatoren | 3–10 € |

## Einstellungen PCM5102A-Modul

- VIN mit **5 V** versorgen: Das Modul hat eigene 3,3-V-Regler (ME6211) für Analog- und Digitalteil.
- SCK-Lötbrücke auf der Oberseite **geschlossen** (SCK auf GND): Der Chip leitet seinen Takt per PLL aus BCK ab.
- Lötbrücken auf der Rückseite: H1L FLT = Low, H2L DEMP = Low, **H3L XSMT = High**, H4L FMT = Low (I2S). Offenes XSMT = stummer Ausgang.
- Ausgang über die Lötleiste (LOUT, ROUT, AGND) zu Buchsen in der Frontplatte. Line-Pegel, kein Kopfhörerverstärker.

## Einstellungen PCM1808-Modul

- Versorgung **+5V** (Analogteil) und **3.3** (Digitalteil), beide nötig.
- FMY auf GND = I2S-Format; MD1 und MD0 auf GND = Slave-Modus.
- SCK bekommt den Master-Clock des P4: 256 × Abtastrate, bei 48 kHz 12,288 MHz.
- Vollaussteuerung bei etwa 1 V effektiv: Consumer-Line-Pegel passt, Studiogeräte mit +4 dBu brauchen einen Spannungsteiler.

## Verdrahtung

| Signal | P4-Board | PCM5102 (DAC) | PCM1808 (ADC) |
| --- | --- | --- | --- |
| MCLK | freier GPIO | – (SCK-Brücke auf GND) | SCK |
| BCLK | freier GPIO | BCK | BCK |
| WS | freier GPIO | LRCK | LRC |
| Daten raus | freier GPIO | DIN | – |
| Daten rein | freier GPIO | – | OUT |
| 5 V | 5 V der Stiftleiste | VIN | +5V |
| 3,3 V | 3,3 V der Stiftleiste | – | 3.3 |
| GND | GND | GND | GND, FMY, MD0, MD1 |

GPIO7 und GPIO8 bleiben für I2C (8Encoder und Touch) frei.

## Offen

- [ ] Freie GPIOs für die fünf I2S-Signale aus dem Schaltplan des Waveshare-Boards wählen
- [ ] Lötbrücken H1L–H4L und SCK am gelieferten PCM5102-Modul prüfen
- [ ] Prüfen, ob das PCM1808-Modul Pull-down-Widerstände an FMY, MD0, MD1 hat; sonst fest auf GND legen
