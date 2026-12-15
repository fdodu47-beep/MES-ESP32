#pragma once
/*
 * Aufnahme der Demo-Songs für den Download im Browser.
 *
 * Der Effekt-Task gibt jeden fertigen Ausgangsblock an rec_feed(). Ist ein Browser angemeldet
 * (rec_arm), sammelt ein Ringpuffer im PSRAM den Ausgang, solange demo_audible() gilt. Eine Task
 * mit niedriger Priorität schickt ihn in Blöcken zu 2041 Frames als binäre WebSocket-Nachrichten
 * an diesen Browser, entweder unkomprimiert (16 Bit Stereo, 192 KB/s) oder sparsam als IMA-ADPCM
 * (2048 Byte je Block wie im WAV-Format 0x0011, ein Viertel der Datenmenge):
 *   "MESP" bzw. "MESA" | u32 Nummer des ersten Blocks | u16 Anzahl Blöcke | u16 Flags (Bit 0 = letzte) | Daten
 * (unkomprimiert kann der letzte Block kürzer sein: Frames = Datenlänge / 4).
 * Am Ende folgt die Textzeile "demo recend <blöcke> <verlorene frames>". Der Browser setzt daraus
 * eine WAV-Datei zusammen.
 */
#include <stdint.h>
#include <stdbool.h>

void rec_init(void);
/* Effekt-Task: jeden Ausgangsblock (Stereo, interleaved) übergeben */
void rec_feed(const int16_t *lr, int frames);
/* Den nächsten Demo-Durchlauf an diesen WebSocket-Client senden (pcm: unkomprimiert). false = kein Speicher. */
bool rec_arm(int fd, bool pcm);
void rec_disarm(void);
bool rec_available(void);
