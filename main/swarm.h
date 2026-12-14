/*
 * MES-Swarm: mehrere MES-Geräte im Verbund über ESP-NOW (siehe docs/specs/swarm-protocol.de.md)
 *
 *   - gemeinsamer Takt: der Leiter gibt Tempo, Start/Stopp und Position vor, Folger ziehen ihren Sequencer nach
 *   - Noten verteilen: reihum, als Layer oder Split auf alle Geräte
 *   - Fernsteuerung: Preset, Pattern und Parameter vom Leiter auf die Folger
 *   - Schwarm-Musik: jedes Gerät meldet seine Noten, die anderen antworten mit Intervallen und Rhythmen
 *
 * Funk, Task und Einstellungen; das Protokoll selbst steht in swarm_proto.c. Ohne CONFIG_MES_SWARM
 * (z. B. ESP32-P4, solange ESP-NOW über den ESP32-C6 nicht geprüft ist) sind alle Funktionen leer.
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Nach mes_wifi_start() aufrufen */
void swarm_start(void);

/* Audio-Task: vor seq_process() (Folger: Takt an den Sequencer) und danach (Leiter: Position merken) */
void swarm_audio_pre(int64_t now_us);
void swarm_audio_post(int64_t now_us, int64_t block_us);

/* Live-Noten (USB-MIDI, Weboberfläche) beim Leiter verteilen. Rückgabe: true = auch hier spielen. */
bool swarm_route_note(uint8_t status, uint8_t note, uint8_t vel);

/* Schwarm-Musik: hier gespielte Note (Sequencer, Arpeggiator) an die anderen melden. Aus jedem Task erlaubt. */
void swarm_note_played(uint8_t status, uint8_t note, uint8_t vel);

/* true, solange der Takt vom Schwarm kommt (MIDI-Clock vom Rechner wird dann ignoriert) */
bool swarm_following(void);

/* Weboberfläche: "swarm <key> <value>" und Status als JSON */
bool   swarm_command(const char *key, int value);
size_t swarm_status_json(char *buf, size_t cap);
/* Kurzstatus für die Kopfzeile: true, wenn sich etwas geändert hat */
bool   swarm_poll_changed(void);

#ifdef __cplusplus
}
#endif
