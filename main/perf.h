#pragma once
/*
 * Spielhilfen-Einstellungen (global, unabhängig vom Preset): Arpeggiator, Layer/Split,
 * MIDI-Ausgang und MIDI-Learn. Werden im NVS (Namensraum "perf") gespeichert.
 */
#include <stddef.h>
#include <stdbool.h>

void   perf_init(void);                               /* laden und anwenden (nach synth_init/presets) */
bool   perf_set(const char *key, float value);        /* z. B. "arp" 1, "arprate" 3, "layerb" 517 */
size_t perf_json(char *buf, size_t cap);              /* {"arp":..,"learn":[[cc,param],..]} */
bool   perf_midi_out(void);                           /* Sequencer-/Arp-Noten per USB an den Rechner */
bool   perf_din_out(void);                            /* dieselben Noten an die MIDI-Buchse */
void   perf_reapply(void);                            /* gespeicherte Einstellungen erneut anwenden (nach dem Demo) */
/* Regelmäßig aus einer Task aufrufen: speichert verzögert, meldet gelernte CCs.
 * Liefert eine Meldung für die Weboberfläche (oder NULL). */
const char *perf_poll(void);
void   perf_learn_clear(int param);
/* Display meldet sich an; wird sofort und bei Änderung von "lcdflip" oder "lcdrot" aufgerufen.
 * flip = Farben umgekehrt invertieren, rot180 = Bild und Touch um 180° drehen */
void   perf_set_lcd_hook(void (*fn)(bool flip, bool rot180));                   /* Zuordnung(en) eines Parameters löschen, -1 = alle */
