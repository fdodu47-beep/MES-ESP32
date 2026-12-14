# MES-Swarm: Protokoll für den Geräteverbund

> Kopie zur Orientierung. Die maßgebliche Fassung liegt im Repo [doeklong-common](https://github.com/fdodu47-beep/doeklong-common/tree/main/specs).

Entwurf 0.2 · [English](swarm-protocol.md)

MES-Swarm verbindet mehrere MES-Geräte (MES mini, MES pro, später auch die MES Bridge in VCV Rack) per Funk zu
einem Verbund. Die Geräte laufen im gleichen Takt, ein Gerät kann Noten auf alle verteilen und die anderen
fernsteuern. **Audio wird nicht übertragen:** Jedes Gerät gibt seinen Klang selbst aus (USB oder Line-Out).

## Ziele und Grenzen

| Ziel | Wert |
| --- | --- |
| Abweichung des Takts zwischen zwei Geräten | unter 1 ms (Ziel), unter 3 ms (Grenze) |
| Verzögerung einer Note vom Leiter zum Folger | unter 5 ms |
| Geräte pro Gruppe | bis 8 |
| Gruppen auf demselben Kanal | 16 |
| Router nötig | nein (ESP-NOW) |

## Transport

- **ESP-NOW** ist der Standard: Rundsendung an `FF:FF:FF:FF:FF:FF`, kein Router, keine Anmeldung. Ein Paket hat
  höchstens **250 Byte** (ESP-NOW v1). Die längere Paketgröße von ESP-NOW v2 wird nicht genutzt, damit alle Geräte
  zueinander passen.
- **UDP-Multicast** ist der Rückfall, wenn ESP-NOW nicht geht (z. B. auf dem MES pro, falls esp_hosted über den
  ESP32-C6 kein ESP-NOW durchreicht): Gruppe `239.77.69.83`, Port `47460`. Der Paketinhalt ist derselbe.
- Alle Geräte einer Gruppe nutzen **denselben Transport und denselben WLAN-Kanal**. ESP-NOW funkt auf dem Kanal, den
  das WLAN gerade nutzt. Ist ein Gerät mit einem Router verbunden, gibt der Router den Kanal vor; die anderen Geräte
  müssen diesen Kanal einstellen. Die Weboberfläche zeigt den Kanal an und warnt bei Abweichungen.
- Über USB-MIDI (für die MES Bridge) wird ein Paket als SysEx verpackt, siehe Abschnitt *Brücke über MIDI*.

## Rollen

- **Leiter:** gibt Takt und Transport vor, verteilt Noten, darf fernsteuern. Pro Gruppe genau einer.
- **Folger:** folgt dem Takt, spielt empfangene Noten, nimmt Fernsteuerung an.
- **Rollenwahl:** Standard ist die feste Einstellung am Gerät (*Leiter* oder *Folger*). In der Einstellung *Auto*
  wird Leiter, wer die höchste Priorität hat; bei Gleichstand die kleinere Geräte-ID. Ein neuer Leiter wird erst
  gewählt, wenn 3 s lang kein HELLO vom bisherigen kam.
- **Ausfall des Leiters:** Folger laufen mit dem letzten Tempo frei weiter, der Sequencer stoppt nicht. Nach 2 s ohne
  Leiter beenden sie alle Noten, die der Leiter angeschlagen hat (kein hängender Ton).

## Paketaufbau

Alle Zahlen im Little-Endian-Format. Kopf mit 12 Byte, danach die Nutzdaten.

| Byte | Feld | Inhalt |
| --- | --- | --- |
| 0–1 | magic | `4D 57` („MW“) |
| 2 | version | `01` |
| 3 | type | Pakettyp, siehe unten |
| 4 | group | Gruppe 0–15 |
| 5 | flags | Bit 0 = vom Leiter, Bit 1 = Wiederholung |
| 6–9 | src | Geräte-ID: die unteren 4 Byte der WLAN-MAC-Adresse |
| 10–11 | seq | laufende Nummer je Absender, zum Erkennen von Doppeln und Verlusten |

Danach folgen die Nutzdaten, höchstens 238 Byte. Ein Gerät verwirft Pakete mit fremder Gruppe, unbekannter Version
oder bereits gesehener Nummer. Unbekannte Typen werden ignoriert.

## Pakettypen

| Typ | Name | Sender | Nutzdaten | Wann |
| --- | --- | --- | --- | --- |
| `01` | HELLO | alle | Plattform (u8: 0 mini, 1 pro, 2 VCV), Firmware (3 × u8), Rolle (u8: 0 Folger, 1 Leiter, 2 Auto), Priorität (u8), freie Stimmen (u8), Engine (u8), Name (16 Zeichen, mit `00` aufgefüllt) | jede Sekunde |
| `02` | BYE | alle | – | beim Abschalten des Verbunds |
| `10` | BEAT | Leiter | Leiterzeit (u64, µs), Tempo (f32, BPM), Tick (u32, 24 pro Viertel), läuft (u8), Pattern (u16) | auf jedem Viertel, mindestens alle 250 ms |
| `11` | TRANSPORT | Leiter | Befehl (u8: 0 Stopp, 1 Start, 2 Weiter, 3 Springen), Ausführungszeit (u64, Leiterzeit in µs), Tick (u32) | bei jeder Änderung, zweimal im Abstand von 10 ms |
| `12` | SYNC_REQ | Folger | t1 (u64, eigene Zeit beim Senden) | alle 2 s, in den ersten 10 s alle 250 ms |
| `13` | SYNC_RESP | Leiter | Ziel (u32), t1 (u64), t2 (u64, Leiterzeit beim Empfang), t3 (u64, Leiterzeit beim Senden) | Antwort auf SYNC_REQ |
| `20` | NOTE | Leiter | Ziel (u32, 0 = alle), Status (u8, MIDI Note On/Off mit Kanal), Note (u8), Velocity (u8) | sofort |
| `21` | VOICEMAP | Leiter | Modus (u8: 0 aus, 1 reihum, 2 Layer, 3 Split), Anzahl (u8), je Mitglied: ID (u32), Stimmen (u8), unterste Note (u8), oberste Note (u8) | bei Änderung und alle 5 s |
| `30` | PARAM | Leiter | Ziel (u32), Parameter (u16, Index wie in `synth.h`), Wert (f32) | bei Änderung, höchstens 30-mal pro Sekunde je Parameter |
| `31` | PRESET | Leiter | Ziel (u32), Engine (u8), Bank (u8), Platz (u8) | bei Änderung |
| `32` | PATTERN | Leiter | Ziel (u32), Pattern-Index (u16) | bei Änderung |
| `7F` | PANIC | alle | – | alle Noten aus auf allen Geräten |

Ziel `0` heißt „alle Folger“. PARAM, PRESET und PATTERN werden nur angenommen, wenn Haupt- und Nebenversion der
Firmware im HELLO von Leiter und Folger gleich sind, denn der Parameter-Index kann sich zwischen Versionen ändern.

## Taktsynchronisation

1. **Zeitabgleich:** Der Folger misst den Versatz zur Leiterzeit wie bei NTP: Er sendet SYNC_REQ mit t1, der Leiter
   antwortet mit t2 und t3, der Folger notiert t4 beim Empfang.
   Versatz = ((t2 − t1) + (t3 − t4)) / 2, Laufzeit = (t4 − t1) − (t3 − t2).
   Von den letzten 8 Messungen zählt die mit der kürzesten Laufzeit.
2. **Taktfolge:** Aus BEAT kennt der Folger, welcher Tick zu welcher Leiterzeit gehört. Er rechnet das in seine eigene
   Zeit um und gibt in jedem Audioblock (1 ms) die fälligen Ticks an seinen Sequencer, wie eine MIDI-Clock. Liegt er
   zurück, holt er höchstens 3 Ticks je Block auf; liegt er vorn, wartet er. Ist die Abweichung größer als ein Viertel
   (24 Ticks), springt er direkt auf die richtige Position. BEAT-Pakete werden erst nach dem ersten Zeitabgleich
   ausgewertet.
3. **Start und Stopp:** TRANSPORT nennt den Startzeitpunkt beim Leiter. Ein Folger, bei dem das Paket einige
   Millisekunden später ankommt, holt diese Ticks sofort auf. Ein Start in der Zukunft ist ebenfalls erlaubt: Der Folger
   wartet dann bis zu diesem Zeitpunkt.
4. **Einstieg:** Kommt ein Folger in einen laufenden Schwarm, setzt er mit dem nächsten Sechzehntel ein, das zur
   Position des Leiters passt (Schritt = Tick / 6 modulo Pattern-Länge).
5. Swarm ist für den Sequencer eine Taktquelle wie MIDI-Clock. Kommt gleichzeitig MIDI-Clock von der DAW, hat sie
   beim Leiter Vorrang; der Leiter gibt den Takt der DAW an den Schwarm weiter.

## Noten verteilen

Der Leiter nimmt Noten an (Tastatur, DAW, Sequencer, Arpeggiator) und verteilt sie nach VOICEMAP:

- **Aus:** jedes Gerät spielt nur, was es selbst bekommt.
- **Reihum:** jede neue Note geht an das Mitglied mit den meisten freien Stimmen, der Leiter eingeschlossen.
- **Layer:** jede Note geht an alle Mitglieder (Klänge übereinander).
- **Split:** jedes Mitglied hat einen Notenbereich.

Ein Note-Off geht immer an das Gerät, das das Note-On bekommen hat. Note-Offs werden nach 20 ms einmal wiederholt
(Flag *Wiederholung*), weil eine Rundsendung über ESP-NOW nicht bestätigt wird. Ein doppeltes Note-Off schadet nicht.

## Sicherheit

- Rundsendungen über ESP-NOW sind nicht verschlüsselt. Die Gruppe ist nur ein Filter, kein Schutz.
- Ein Folger nimmt Fernsteuerung (PARAM, PRESET, PATTERN) nur an, wenn das am Gerät erlaubt ist (Standard: an).
- Später möglich: Paare mit verschlüsseltem Unicast (ESP-NOW-Schlüssel), sobald die Gruppe aus festen Geräten besteht.

## Brücke über MIDI

Für Teilnehmer ohne Funk (MES Bridge in VCV Rack über USB) wird ein Swarm-Paket in SysEx verpackt, siehe
[sysex-protocol.de.md](sysex-protocol.de.md):

`F0 7D 4D 45 53 01 40 <Paket in 7-Bit-Gruppen> F7`

Je 7 Byte des Pakets werden zu 8 MIDI-Bytes: zuerst ein Byte mit den obersten Bits der 7 folgenden, dann die 7 Bytes
mit gelöschtem oberstem Bit. Das MES-Gerät am USB leitet solche Pakete in den Schwarm weiter und umgekehrt.

## Beispiel

Leiter mit der ID `A1 B2 C3 D4` sendet BEAT bei 120 BPM, Tick 96 (Takt 2, erstes Viertel), Sequencer läuft,
Pattern 5:

```
4D 57 01 10 00 01 D4 C3 B2 A1 2A 00     Kopf: BEAT, Gruppe 0, vom Leiter, Nummer 42
40 42 0F 00 00 00 00 00                 Leiterzeit 1 000 000 µs
00 00 F0 42                             Tempo 120.0
60 00 00 00                             Tick 96
01                                      läuft
05 00                                   Pattern 5
```

## Offene Punkte

- Reicht esp_hosted auf dem MES pro (ESP32-P4 mit ESP32-C6) ESP-NOW durch, und wie viel Verzögerung kommt über SDIO
  dazu? Erst messen, dann zwischen ESP-NOW und UDP entscheiden.
- Swing wirkt bisher nur beim Leiter; Folger spielen gerade Sechzehntel, solange sie dem Takt folgen.
- Wie stabil ist der Takt, wenn das WLAN gleichzeitig die Weboberfläche bedient? Messung mit zwei Geräten und einem
  Oszilloskop an je einem Gate-Ausgang oder per Aufnahme beider USB-Ausgänge.
- Sollen Patterns selbst (nicht nur der Index) übertragen werden? Ein Pattern ist größer als ein Paket und bräuchte
  Teilpakete.
- Braucht der Verbund einen eigenen Funkkanal-Scan, wenn kein Router da ist?
