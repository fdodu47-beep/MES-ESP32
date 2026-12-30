#pragma once
/*
 * MIDI über die Buchsen (DIN-5 oder 3,5-mm-TRS) an UART1, 31 250 Baud. Schaltung: docs/MIDI.de.md.
 *
 * Eingang: Noten, CC, Program Change, Pitchbend und Takt wie über USB-MIDI. SysEx wird überlesen.
 * Ausgang: Noten von Sequencer und Arpeggiator, dazu auf Wunsch alles vom Eingang (Thru, ohne SysEx).
 *
 * Alles außer midi_din_note() läuft in der MIDI-Task (usb_audio_midi.c), die beide Eingänge bedient.
 */
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*midi_din_handler_t)(uint8_t status, uint8_t d1, uint8_t d2);

/* UART einrichten. Ohne Pins (menuconfig: -1) passiert nichts, dann ist midi_din_available() false. */
void midi_din_init(midi_din_handler_t handler);
bool midi_din_available(void);

/* Empfangen und Senden, jede Millisekunde aus der MIDI-Task. Blockiert nicht. */
void midi_din_poll(void);

/* Note an die Buchse, nur aus dem Audio-Task. enabled = Ausgang eingeschaltet; ein Note-Off geht auch danach
 * noch hinaus, wenn die Note vorher gesendet wurde (sonst hinge sie am angeschlossenen Gerät). */
enum { MIDI_DIN_SEQ = 0, MIDI_DIN_ARP, MIDI_DIN_SRC_N };
void midi_din_note(int src, uint8_t status, uint8_t note, uint8_t vel, bool enabled);

/* Eingang an den Ausgang durchreichen (aus beliebiger Task) */
void midi_din_set_thru(bool on);

/* Vollständige Nachrichten seit dem Start (für das Protokoll) */
void midi_din_stats(uint32_t *received, uint32_t *sent);

/* Zwei Takteingänge, ein Sequencer: Wer Clock sendet, behält den Takt, bis er 0,5 s schweigt.
 * Liefert false, wenn Clock/Start/Continue/Stop dieser Quelle gerade nicht gilt. */
enum { MIDI_SRC_USB = 0, MIDI_SRC_DIN };
bool midi_clock_accept(int src, uint8_t status, uint32_t now_ms);

#ifdef __cplusplus
}
#endif
