/*
 * Demo-Songs (plattformunabhängig): vier Stücke in verschiedenen Genres, die der Synth live spielt.
 *
 * Ein Song besteht aus Szenen (Sound A, optional Sound B per Split, Effekte), Spuren (Ziel A oder B,
 * Lautstärke, Tonlänge) und Abschnitten (Länge in Takten, Pattern je Spur, Transponierung,
 * Parameterfahrten). demo_start() übersetzt den Song in eine sortierte Ereignisliste, demo_process()
 * spielt sie im Audio-Task sampelgenau ab (Noten über synth_midi(), Parameter über synth_set_param()).
 *
 * Pattern-Schreibweise (eine Sechzehntel je Zeichen bzw. Token):
 *   Noten:  "A2 . A3 - C4+E4+G4:4 ~B2 D5! E5? C5/E5/G5"
 *           Token durch Leerzeichen getrennt, '|' wird ignoriert. Notenname mit Oktave (C4 = 60),
 *           '+' Akkord, '/' Arpeggio innerhalb des Tokens, ':n' Dauer in Sechzehnteln,
 *           '-' verlängert das vorige Token, '.' Pause, '~' vorn = legato/Slide (Ton überlappt),
 *           '!' betont, '?' leise.
 *   Drums:  "#K X...x...;S ....X...;H x.x.x.x." (beginnt mit '#'): je Zeile ein Instrument
 *           (K Bassdrum, S Snare, C Clap, R Rimshot, H Hi-Hat, O offene Hi-Hat, Y Becken,
 *           L/T/U Toms tief/mittel/hoch, B Cowbell), je Zeichen ein Schritt:
 *           X laut, x normal, o leise, g ganz leise, r Wirbel (zwei Zweiunddreißigstel), . nichts.
 *
 * Thread-Modell: demo_start(), demo_stop() und demo_poll() aus einer normalen Task (nicht aus dem
 * Audio-Task), demo_process() nur im Audio-Task vor synth_render(_dry)().
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

int         demo_count(void);
const char *demo_name(int i);       /* Titel */
const char *demo_genre(int i);      /* Genre (Englisch, die Oberfläche übersetzt) */
const char *demo_sounds(int i);     /* verwendete Engines, z. B. "Poly DCO + Drums" */
float       demo_bpm(int i);
float       demo_length(int i);     /* Sekunden, mit Ausklang */

/* Startet Song i (stoppt den Sequencer, merkt sich Klang und Spielhilfen). false = unbekannt/kein Speicher. */
bool  demo_start(int i);
/* Stoppt sofort (Noten aus); demo_poll() stellt danach den vorigen Klang wieder her. */
void  demo_stop(void);
int   demo_current(void);           /* laufender Song oder -1 (auch während des Wiederherstellens) */
float demo_position(void);          /* Sekunden seit dem Start */
/* true, solange der Song klingt (vom ersten Ton bis zum Ende des Ausklangs): Aufnahmefenster */
bool  demo_audible(void);
/* Zähler, der sich bei jedem Start und jedem Ende ändert (für Meldungen an die Oberfläche) */
uint32_t demo_serial(void);

/* Audio-Task: vor jedem Block aufrufen */
void  demo_process(int frames);
/* Regelmäßig aus einer Task aufrufen: nach dem Ende den vorigen Klang (Sound A, Spielhilfen,
 * Effekte, Stimmenlimit) wiederherstellen. true = gerade wiederhergestellt; die Firmware stellt
 * dann Sound B wieder ein (perf_reapply). */
bool  demo_poll(void);

/* PC-Test: Anzahl der Noten, die nicht zu Split/Oktave der Szene passen (müssen 0 sein),
 * und Anzahl der Ereignisse des zuletzt gestarteten Songs */
int   demo_bad_notes(void);
int   demo_event_count(void);

#ifdef __cplusplus
}
#endif
