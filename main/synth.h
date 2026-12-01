/*
 * ESP32 USB Synth - Klangerzeugung mit umschaltbaren Engines
 *
 *   0  Poly VA     8 Stimmen, 2 Oszillatoren, Multimode-Filter, LFO
 *   1  Mono 3-OSC  3 Oszillatoren, 24-dB-Kaskadenfilter, Glide (im Stil der
 *                  klassischen Mono-Synths der 70er)
 *   2  Acid Bass   1 Oszillator, 18-dB-Filter, Accent und Slide (im Stil der
 *                  Bass-Maschinen der 80er)
 *   3  Poly DCO    6 Stimmen, Saw+Puls+Sub, PWM, Hochpass, 24-dB-Filter
 *                  (im Stil der Poly-Synths der frühen 80er)
 *
 * Parameter: 64 Plätze. 0..P_ENGINE_BASE-1 gelten für alle Engines
 * (Engine-Wahl, Drive, Effekte, Master), die übrigen Plätze haben je
 * Engine eine eigene Bedeutung (synth_param_def() liefert die aktuelle).
 *
 * Effekt-Kette (für alle Engines): Chorus → Ping-Pong-Delay → Hall.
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
    const char   *name;     /* interner Name (JSON), "" = Platz unbenutzt */
    const char   *label;    /* Anzeige-Name                    */
    const char   *group;    /* Gruppe/Karte in der Oberfläche  */
    const char   *unit;     /* Einheit: "", "Hz", "s", "st"... */
    float         min, max, def;
    float         step;     /* 0 = stufenlos                   */
    param_curve_t curve;
    const char   *options;  /* bei CURVE_ENUM: "A|B|C"         */
    int8_t        cc;       /* MIDI-CC-Nummer, -1 = keine      */
} param_def_t;

enum { ENG_VA = 0, ENG_MONO, ENG_ACID, ENG_DCO, NUM_ENGINES };

/* ---- gemeinsame Parameter ---- */
enum {
    P_ENGINE = 0,
    P_DRIVE, P_CHORUS_MODE, P_CHORUS_MIX,
    P_DLY_TIME, P_DLY_FB, P_DLY_MIX,
    P_REV_SIZE, P_REV_DAMP, P_REV_MIX,
    P_VEL_SENS, P_BEND_RANGE, P_VOLUME,
    P_ENGINE_BASE,
    NUM_PARAMS = 64
};
#define ENGINE_SLOTS (NUM_PARAMS - P_ENGINE_BASE)

/* ---- Poly VA ---- */
enum {
    P_OSC1_WAVE = P_ENGINE_BASE, P_OSC2_WAVE, P_OSC2_SEMI, P_OSC2_FINE, P_OSC_MIX, P_PW, P_NOISE,
    P_FLT_TYPE, P_CUTOFF, P_RESO, P_FLT_ENV, P_KEYTRACK,
    P_FENV_A, P_FENV_D, P_FENV_S, P_FENV_R,
    P_AENV_A, P_AENV_D, P_AENV_S, P_AENV_R,
    P_LFO_RATE, P_LFO_WAVE, P_LFO_PITCH, P_LFO_FILTER,
    VA_END
};

/* ---- Mono 3-OSC ---- */
enum {
    M_O1_RANGE = P_ENGINE_BASE, M_O1_WAVE, M_O2_RANGE, M_O2_FREQ, M_O2_WAVE,
    M_O3_RANGE, M_O3_FREQ, M_O3_WAVE, M_DRIFT,
    M_MIX1, M_MIX2, M_MIX3, M_NOISE,
    M_CUTOFF, M_EMPH, M_CONTOUR, M_KEYTRACK,
    M_FA, M_FD, M_FS, M_AA, M_AD, M_AS, M_DECAY_SW,
    M_GLIDE, M_GLIDE_MODE, M_MODMIX, M_MODAMT, M_MOD_OSC, M_MOD_FLT,
    MONO_END
};

/* ---- Acid Bass ---- */
enum {
    A_WAVE = P_ENGINE_BASE, A_TUNE, A_CUTOFF, A_RESO, A_ENVMOD, A_DECAY, A_ACCENT, A_SLIDE,
    ACID_END
};

/* ---- Poly DCO ---- */
enum {
    J_RANGE = P_ENGINE_BASE, J_SAW, J_PULSE, J_PW, J_PWM_SRC, J_SUB, J_NOISE,
    J_HPF, J_CUTOFF, J_RESO, J_ENV, J_ENV_POL, J_LFO_FLT, J_KEYTRACK,
    J_VCA, J_A, J_D, J_S, J_R,
    J_LFO_RATE, J_LFO_DELAY, J_LFO_PITCH,
    DCO_END
};

_Static_assert((int)VA_END <= (int)NUM_PARAMS && (int)MONO_END <= (int)NUM_PARAMS &&
               (int)ACID_END <= (int)NUM_PARAMS && (int)DCO_END <= (int)NUM_PARAMS,
               "zu viele Engine-Parameter");

/* Definition eines Parameters für die aktuell gewählte Engine */
const param_def_t *synth_param_def(int id);
/* Definition für eine bestimmte Engine (Tests, Oberfläche) */
const param_def_t *synth_param_def_for(int engine, int id);
const char *synth_engine_name(int engine);

/* Initialisierung (Tabellen, Queue, Effektpuffer). Einmal beim Start. */
void synth_init(void);

/* Parameter (Thread-sicher). Werte werden auf min/max/step begrenzt.
 * Ein Wechsel von P_ENGINE setzt alle Engine-Parameter auf deren Standard. */
void     synth_set_param(int id, float value);
float    synth_get_param(int id);
void     synth_set_param_cc(int id, uint8_t cc_value);   /* 0..127 → Wertebereich */
void     synth_get_all(float *dst);                      /* NUM_PARAMS Werte */
void     synth_set_all(const float *src);
void     synth_reset_defaults(void);                     /* aktuelle Engine, Standardwerte */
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
