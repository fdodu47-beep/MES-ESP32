/*
 * USB-Teil: Composite-Gerät aus UAC2-Audioquelle und USB-MIDI.
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    ITF_NUM_AUDIO_CONTROL = 0,
    ITF_NUM_AUDIO_STREAMING,
    ITF_NUM_MIDI,
    ITF_NUM_MIDI_STREAMING,
    ITF_NUM_TOTAL
};

#define EPNUM_AUDIO_IN  0x81
#define EPNUM_MIDI_OUT  0x02
#define EPNUM_MIDI_IN   0x82

/* UAC2-Entitäten */
#define UAC2_ENTITY_INPUT_TERMINAL   0x01
#define UAC2_ENTITY_OUTPUT_TERMINAL  0x03
#define UAC2_ENTITY_CLOCK            0x04

typedef void (*usb_midi_handler_t)(uint8_t status, uint8_t d1, uint8_t d2);

/* Startet USB (PHY, TinyUSB-Task auf Kern 1, MIDI-Task). audio_task wird
 * aus dem USB-Interrupt benachrichtigt, sobald ein Audiopaket raus ist. */
void usb_audio_midi_init(usb_midi_handler_t midi_handler, TaskHandle_t audio_task);

bool     usb_is_mounted(void);
bool     usb_audio_is_streaming(void);

/* Freier Platz / Füllstand des Audio-FIFOs in Stereo-Frames */
uint32_t usb_audio_fifo_frames(void);
uint32_t usb_audio_target_frames(void);
/* Schreibt Stereo-Frames (interleaved int16) in den USB-FIFO, liefert geschriebene Frames */
uint32_t usb_audio_write(const int16_t *frames, uint32_t n);

/* Audio-Last (in main.c): CPU-Anteil der Klangerzeugung im Mittel der letzten
 * Sekunde und längster Block (100 % = 1 ms), Aussetzer gesamt und in der letzten Sekunde,
 * kleinster FIFO-Füllstand der letzten Sekunde in Frames (= Reserve gegen Aussetzer) */
void audio_stats(int *cpu_pct, int *peak_pct, uint32_t *underruns_total, uint32_t *underruns_last_s, int *reserve_frames);
/* Anteil der Engine (ohne Effekte) an der Rechenzeit der letzten Sekunde in % */
/* Anteile an der CPU-Last der letzten Sekunde in % (Engine, Chorus, Delay, Hall) */
void audio_load_pct(int *engine, int *chorus, int *delay, int *reverb);
/* Last des Effekt-Kerns (Kern 0: Chorus, Delay, Hall, Ausgang) im Mittel der letzten Sekunde in %;
 * cpu_pct aus audio_stats() ist der Audio-Kern (Kern 1: Ereignisse, Sequencer, Engines) */
int  audio_fx_core_pct(void);

/* intern (usb_descriptors.c) */
void usb_desc_init_serial(void);

/* MIDI an den Rechner senden (Noten vom Sequencer/Arpeggiator). Nur aus EINER Task aufrufen
 * (Audio-Task); wird gepuffert und von der MIDI-Task verschickt. */
void usb_midi_send(uint8_t status, uint8_t d1, uint8_t d2);

#ifdef __cplusplus
}
#endif
