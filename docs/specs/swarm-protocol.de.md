# MES-Swarm: Protokoll für den Geräteverbund

> Kopie zur Orientierung. Die maßgebliche Fassung liegt im Repo [doeklong-common](https://github.com/fdodu47-beep/doeklong-common/tree/main/specs).

Entwurf 0.4 · [English](swarm-protocol.md)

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
| Router nötig | nein (ESP-NOW); für den MES pro ein gemeinsames WLAN (UDP) |

## Transport

- **ESP-NOW** ist der Standard: Rundsendung an `FF:FF:FF:FF:FF:FF`, kein Router, keine Anmeldung. Ein Paket hat
  höchstens **250 Byte** (ESP-NOW v1). Die längere Paketgröße von ESP-NOW v2 wird nicht genutzt, damit alle Geräte
  zueinander passen.
- **UDP** im gemeinsamen WLAN, Port `47460`, für Geräte ohne ESP-NOW. Beim MES pro läuft das WLAN über den ESP32-C6
  mit esp_hosted, das kein ESP-NOW durchreicht (geprüft im Dezember 2026: esp_hosted reicht nur die Init-Einstellung
  für ESP-NOW weiter, Senden und Empfangen gibt es nicht). Der Paketinhalt ist derselbe.
  - HELLO, BYE und PANIC gehen als Rundsendung an `255.255.255.255`, damit sich die Geräte finden.
  - Alle anderen Pakete gehen direkt (Unicast) an jedes Mitglied, das in den letzten 4 s über UDP, aber in den letzten
    3 s nicht über ESP-NOW zu hören war. Ein Router hält Rund- und Multicast-Sendungen bis zum nächsten Beacon zurück
    (oft 100–300 ms), direkte Pakete leitet er sofort weiter. Multicast (`239.77.69.83` in Entwurf 0.1) wird deshalb
    nicht genutzt.
  - Die Absenderadresse eines empfangenen UDP-Pakets ist die Adresse des Mitglieds für direkte Pakete.
- Ein Gerät mit ESP-NOW (MES mini) sendet auf **beiden** Wegen, wenn es ein Netz hat. Ein Paket kann dann doppelt
  ankommen; die zweite Kopie fällt über Absender und Paketnummer heraus. So kann ein MES pro in einem Schwarm aus
  MES mini mitspielen.
- ESP-NOW funkt auf dem Kanal, den das WLAN gerade nutzt. Alle ESP-NOW-Geräte einer Gruppe müssen **denselben
  WLAN-Kanal** nutzen: Ist ein Gerät mit einem Router verbunden, gibt der Router den Kanal vor. UDP-Geräte müssen im
  **selben Netz** sein wie die anderen: mit demselben Router verbunden oder als Teilnehmer im Access Point eines
  Geräts.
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
| `22` | PLAYED | alle | Note (u8), Velocity (u8, 1–127), Generation (u8: 0 = von Hand oder Sequencer gespielt, 1–3 = Antwort) | für jedes Note-On, das das Gerät selbst spielt, spätestens nach 5 ms gesendet |
| `23` | KEY | Leiter | Grundton (u8, 0 = C … 11 = H), Skala (u8: 0 Dur, 1 Moll, 2 Dorisch, 3 Dur-Pentatonik, 4 Moll-Pentatonik, 5 chromatisch) | direkt nach VOICEMAP |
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

## Schwarm-Musik: Geräte antworten einander

Neben dem Verteilen von Noten kann jedes Gerät auf das antworten, was die anderen spielen. Jedes Gerät spielt seine
eigene Stimme; der Schwarm wird zu einem kleinen Ensemble.

1. **Zuhören:** Jedes Gerät meldet die Noten, die es spielt, mit PLAYED (Tastatur, DAW, Sequencer, Arpeggiator und
   eigene Antworten). Note-Offs werden nicht gesendet. Auf eigene Pakete antwortet ein Gerät nie.
2. **Tonart:** Der Leiter sendet seine Tonart mit KEY. Folger übernehmen die Tonart des Leiters; ohne Leiter gilt die
   eigene Einstellung. Antworten werden immer auf diese Skala gerundet. Mit *Tonart automatisch* (Standard) schätzt der
   Leiter die Tonart aus den gespielten Noten aller Geräte (nur Generation 0): Ein Tonklassen-Histogramm, gewichtet mit
   der Velocity und alle 2 s um 25 % abklingend, wird mit den Krumhansl-Kessler-Profilen aller 24 Dur- und Molltonarten
   verglichen. Eine neue Tonart gilt, wenn sie zweimal hintereinander mit einer Korrelation von mindestens 0,5 gewinnt.
3. **Dichte:** Ein Gerät beantwortet höchstens *Antworten pro Takt* Noten je Takt (1–8 oder unbegrenzt) und auf Wunsch
   nur Noten auf den Zählzeiten oder am Taktanfang (±3 Ticks im gemeinsamen Takt; ohne Takt mit Mindestabstand von
   einem Viertel oder einem Takt).
4. **Antworten:** Ein Gerät mit eingeschalteter Antwort würfelt für jedes gehörte PLAYED gegen seine
   Wahrscheinlichkeit (0–100 %). Antwortet es, plant es Noten nach seinem Charakter:

   | Charakter | Antwort |
   | --- | --- |
   | Echo | derselbe Ton nach *Verzögerung* Sechzehnteln |
   | Harmonie | Terz, Quinte, Sexte oder Oktave darüber (2, 4, 5 oder 7 Skalenstufen), nach *Verzögerung* |
   | Gegenstimme | zwei Töne in Gegenbewegung nach unten (2–4 Skalenstufen tiefer, dann eine weitere), auf dem „und“ nach *Verzögerung* |
   | Rhythmus | ein kurzes Motiv aus Grundton, Quinte und Grundton auf wechselnden Sechzehnteln, ab *Verzögerung* |

   Dazu kommt eine Oktavlage von −2 bis +2. Die *Verzögerung* beträgt 1–16 Sechzehntel.
5. **Timing:** Läuft der Schwarm-Takt, fallen Antworten auf das Sechzehntelraster des Leiters (Position aus dem
   Taktmodell). Ohne laufenden Takt zählt das Gerät die Sechzehntel ab dem Moment, in dem es die Note gehört hat, mit
   seinem eigenen Tempo.
6. **Generationen:** Eine Antwort wird mit PLAYED und Generation + 1 gemeldet, sodass andere Geräte wiederum darauf
   antworten können. Ein Gerät antwortet nur auf Noten, deren Generation unter seiner Tiefe (1–3) liegt. Jede
   Generation ist leiser (85 %, 70 %, 55 % der Velocity, mindestens 20), damit Ketten ausklingen und nicht endlos
   wachsen.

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

- Wie viel Verzögerung bringt der MES pro über SDIO und Router? Messen mit einem MES mini und einem MES pro.
- Swing wirkt bisher nur beim Leiter; Folger spielen gerade Sechzehntel, solange sie dem Takt folgen.
- Wie stabil ist der Takt, wenn das WLAN gleichzeitig die Weboberfläche bedient? Messung mit zwei Geräten und einem
  Oszilloskop an je einem Gate-Ausgang oder per Aufnahme beider USB-Ausgänge.
- Sollen Patterns selbst (nicht nur der Index) übertragen werden? Ein Pattern ist größer als ein Paket und bräuchte
  Teilpakete.
- Braucht der Verbund einen eigenen Funkkanal-Scan, wenn kein Router da ist?
