/*
 * ESP32 USB Synth - virtuell-analoge Klangerzeugung
 *
 * 8 Stimmen, je 2 Oszillatoren (Saw/Square/Tri/Sine, bandbegrenzt via PolyBLEP)
 * + Rauschen, Drive, resonantes State-Variable-Filter (LP/BP/HP), Filter- und
 * Amp-Hüllkurve (ADSR), globaler LFO.
 * Effekt-Kette: Chorus (Juno-Stil I/II/I+II) → Stereo-Ping-Pong-Delay → Hall.
 *
 * Thread-Modell:
 *  - synth_render() läuft ausschließlich im Audio-Task.
 *  - synth_midi() und synth_set_param() dürfen aus beliebigen Tasks
 *    aufgerufen werden (MIDI über Queue, Parameter als atomare float-Writes).
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SYNTH_SAMPLE_RATE 48000
#define SYNTH_MAX_VOICES  8

typedef enum { CURVE_LIN = 0, CURVE_LOG = 1, CURVE_ENUM = 2 } param_curve_t;

typedef struct {
    const char   *name;     /* interner Name (JSON)            */
    const char   *label;    /* Anzeige-Name                    */
    const char   *group;    /* Gruppe/Karte in der Oberfläche  */
    const char   *unit;     /* Einheit: "", "Hz", "s", "st"... */
    float         min, max, def;
    float         step;     /* 0 = stufenlos                   */
    param_curve_t curve;
    const char   *options;  /* bei CURVE_ENUM: "A|B|C"         */
    int8_t        cc;       /* MIDI-CC-Nummer, -1 = keine      */
} param_def_t;

typedef enum {
    P_OSC1_WAVE, P_OSC2_WAVE, P_OSC2_SEMI, P_OSC2_FINE, P_OSC_MIX, P_PW, P_NOISE,
    P_FLT_TYPE, P_CUTOFF, P_RESO, P_FLT_ENV, P_KEYTRACK,
    P_FENV_A, P_FENV_D, P_FENV_S, P_FENV_R,
    P_AENV_A, P_AENV_D, P_AENV_S, P_AENV_R,
    P_LFO_RATE, P_LFO_WAVE, P_LFO_PITCH, P_LFO_FILTER,
    P_DRIVE, P_CHORUS_MODE, P_CHORUS_MIX,
    P_DLY_TIME, P_DLY_FB, P_DLY_MIX,
    P_REV_SIZE, P_REV_DAMP, P_REV_MIX,
    P_VEL_SENS, P_BEND_RANGE, P_VOLUME,
    NUM_PARAMS
} param_id_t;

_Static_assert(NUM_PARAMS <= 64, "Dirty-Bitmaske ist 64 Bit breit");

extern const param_def_t g_param_defs[NUM_PARAMS];

/* Initialisierung (Tabellen, Queue, Delay-Puffer). Einmal beim Start. */
void synth_init(void);

/* Parameter (Thread-sicher). Werte werden auf min/max/step begrenzt. */
void     synth_set_param(int id, float value);
float    synth_get_param(int id);
void     synth_set_param_cc(int id, uint8_t cc_value);   /* 0..127 → Wertebereich */
void     synth_get_all(float *dst);                      /* NUM_PARAMS Werte */
void     synth_set_all(const float *src);
void     synth_reset_defaults(void);
uint64_t synth_take_dirty(void);  /* Bitmaske geänderter Parameter seit letztem Aufruf */

/* MIDI-Eingang (Thread-sicher, Omni). Program Change wird hier ignoriert. */
void synth_midi(uint8_t status, uint8_t d1, uint8_t d2);
void synth_panic(void);

/* Rendert `frames` Stereo-Frames (interleaved int16). frames muss Vielfaches von 16 sein. */
void synth_render(int16_t *out, int frames);

/* Statistik */
int synth_active_voices(void);

#ifdef __cplusplus
}
#endif
