# MIDI/SysEx-Protokoll: Controller-Modus und MES Bridge

> Kopie zur Orientierung. Die maßgebliche Fassung liegt im Repo [doeklong-common](https://github.com/fdodu47-beep/doeklong-common/tree/main/specs).

Entwurf 0.1 · [English](sysex-protocol.md)

MES kennt zwei Controller-Betriebsarten:

- **CC absolut** (Stufe 1): funktioniert mit dem eingebauten VCV-Modul MIDI-Map, ohne eigenes Plugin.
- **Bridge** (Stufe 2): relative Encoder plus SysEx-Rückmeldung für das Display, zusammen mit dem VCV-Modul *MES Bridge*.

Alle Controller-Daten laufen auf **MIDI-Kanal 16**, damit sie sich nicht mit Noten für die Engines mischen.

## Controller-Nachrichten (MES → Rechner)

| Element | Nachricht | CC absolut | Bridge |
| --- | --- | --- | --- |
| Encoder 1–8 | CC 16–23 | Wert 0–127; MES merkt sich den Stand je Encoder und Seite | relativ: 64 = keine Änderung, 65–79 = +1…+15, 63–49 = −1…−15 |
| Encoder-Taster 1–8 | CC 24–31 | 127 = gedrückt, 0 = losgelassen | wie CC absolut |
| Fein-Modus | Shift-Taste gehalten | halbe Schrittweite | Bridge teilt die Deltas durch 8 |

MES fasst Encoderbewegungen alle 10 ms zu einer Nachricht zusammen, damit der USB-Bus bei schnellem Drehen nicht überläuft.

## SysEx-Rahmen (nur Bridge)

`F0 7D 4D 45 53 <Version> <Befehl> <Daten…> F7`

- `7D` ist die Hersteller-ID für nichtkommerzielle und Entwicklungszwecke. Für ein verkauftes Produkt bräuchte DoeKlong eine eigene ID.
- `4D 45 53` = „MES“ in ASCII, `Version` = `01`.
- Alle Datenbytes sind 0–127. Texte sind 7-Bit-ASCII und enden mit `00`. 14-Bit-Werte stehen als zwei Bytes, höheres zuerst.

## Befehle VCV → MES

| Befehl | Name | Daten | Zweck |
| --- | --- | --- | --- |
| `01` | HELLO_ACK | Protokollversion | Antwort auf HELLO, Bridge ist bereit |
| `10` | MODULE | Seite, Seitenzahl, Modulname (max. 24 Zeichen), Pluginname (max. 16) | Kopfzeile auf dem Display |
| `11` | PARAM | Slot 0–7, Name (max. 12), Typ (0 stufenlos, 1 Stufen, 2 Schalter), Stufenzahl (14 Bit) | Beschriftung eines Encoders |
| `12` | VALUE | Slot, Wert (14 Bit), Anzeigetext (max. 10, z. B. „1.2 kHz“) | aktueller Wert, auch wenn er in VCV per Maus geändert wurde |
| `13` | EMPTY | Slot | Slot ohne Parameter, Display zeigt „–“ |
| `20` | METER | 8 Pegel je 0–127 | Pegelanzeige (Stufe 3) |
| `21` | SCOPE | 64 Punkte je 0–127 | kleines Oszilloskop (Stufe 3) |

## Befehle MES → VCV

| Befehl | Name | Daten | Zweck |
| --- | --- | --- | --- |
| `00` | HELLO | Firmware-Version (3 Bytes), Fähigkeiten (Bitmaske: Display, Scope, Fein-Modus) | Anmeldung, alle 2 s bis HELLO_ACK kommt |
| `30` | PAGE | 0 = zurück, 1 = weiter, 2–127 = Seite direkt | Seitenwechsel bei mehr als 8 Reglern |
| `31` | REFRESH | – | alle MODULE-, PARAM- und VALUE-Daten neu anfordern |
| `32` | MODE | 0 = Bridge aktiv, 1 = Encoder steuern MES-Engine | Kombibetrieb: Bridge ignoriert Encoder, solange 1 gilt |
| `40` | SWARM | Swarm-Paket in 7-Bit-Gruppen, siehe [swarm-protocol.de.md](swarm-protocol.de.md) | MES-Swarm über USB-MIDI, in beide Richtungen |

## Regeln

- Die Bridge sendet VALUE nur bei Änderung und höchstens 30-mal pro Sekunde je Slot.
- Wechselt in VCV das ausgewählte Modul, sendet die Bridge MODULE und danach PARAM und VALUE für alle 8 Slots.
- Unbekannte Befehle werden ignoriert, damit ältere Firmware mit neuerer Bridge funktioniert und umgekehrt.
- Die Bridge spricht nur mit einem MIDI-Gerät, dessen Name „MES“ enthält.

## Beispiel

Encoder 3 zeigt den Cutoff des Fundamental-VCF mit 1,2 kHz (Wert 9 000 von 16 383):

```
F0 7D 4D 45 53 01 11 02 43 75 74 6F 66 66 00 00 00 00 F7   PARAM: Slot 2, "Cutoff", stufenlos
F0 7D 4D 45 53 01 12 02 46 28 31 2E 32 20 6B 48 7A 00 F7   VALUE: Slot 2, 9000, "1.2 kHz"
```

## Offene Punkte

- MES empfängt MIDI derzeit im Omni-Modus und ordnet CCs Engine-Parametern zu (MIDI-Learn und Standard-CCs). Der Controller-Modus muss sicherstellen, dass CC 16–31 auf Kanal 16 nicht zusätzlich Engine-Parameter verstellt.
- Haben die Encoder des M5Stack 8Encoder Taster, und wie viele Rastungen pro Umdrehung?
- Displaylayout für 240 × 240 Pixel: 8 Slots in 2 Spalten à 4 Zeilen plus Kopfzeile.
