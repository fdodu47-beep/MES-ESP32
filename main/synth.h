/*
 * MES - Multi-Engine Synth: Klangerzeugung mit umschaltbaren Engines
 *
 *   0  Poly VA     8 Stimmen, 2 Oszillatoren, Multimode-Filter, LFO
 *   1  Mono 3-OSC  3 Oszillatoren, 24-dB-Kaskadenfilter, Glide (im Stil der
 *                  klassischen Mono-Synths der 70er)
 *   2  Acid Bass   1 Oszillator, 18-dB-Filter, Accent und Slide (im Stil der
 *                  Bass-Maschinen der 80er)
 *   3  Poly DCO    6 Stimmen, Saw+Puls+Sub, PWM, Hochpass, 24-dB-Filter
 *                  (im Stil der Poly-Synths der frühen 80er)
 *   4  FM 4-OP     8 Stimmen, 4 Operatoren, 8 Algorithmen (im Stil der
 *                  FM-Synths der 80er)
 *   5  Drums       synthetisches Drumkit (im Stil der Drumcomputer der 80er)
 *   6  String Machine  16 Stimmen, Register 16'/8'/4', Ensemble, Phaser
 *                  (im Stil der String-Ensembles der 70er)
 *   7  Wavetable   8 Stimmen, 4 Tabellen mit je 16 Wellen, Filter, Mod-Hüllkurve
 *   8  Macro Osc   6 Stimmen, 8 Klangmodelle mit Harmonics/Timbre/Morph und
 *                  Lowpass-Gate (angelehnt an moderne Makro-Oszillator-Module)
 *   9  Saiten & Mallets  8 Stimmen, Physical Modeling (Karplus-Strong, modal)
 *  10  Orgel       12 Stimmen, 9 Zugriegel, Percussion, Klick, Rotor-Effekt
 *  11  Chiptune    4 Stimmen, Puls/Dreieck/Säge/Rauschen, Arpeggio, Bitcrusher
 *                  (im Stil der 8-Bit-Soundchips)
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

enum { ENG_VA = 0, ENG_MONO, ENG_ACID, ENG_DCO, ENG_FM, ENG_DRUM, ENG_STR,
       ENG_WT, ENG_MACRO, ENG_PLUCK, ENG_ORGAN, ENG_CHIP, ENG_AMB, ENG_MOD, NUM_ENGINES };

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

/* ---- FM 4-OP: globale Parameter, dann 4 Operatoren mit je OP_N Parametern ---- */
enum { OP_RATIO, OP_FINE, OP_LVL, OP_WAVE, OP_A, OP_D, OP_S, OP_R, OP_N };
enum {
    FM_ALG = P_ENGINE_BASE, FM_FB, FM_VELMOD, FM_LFO_RATE, FM_LFO_PITCH, FM_LFO_AMP,
    FM_OP1,
    FM_END = FM_OP1 + 4 * OP_N
};
#define FM_OP(op, k) (FM_OP1 + (op) * OP_N + (k))   /* op 0..3 = Operator 1..4 */

/* ---- Drums (Note → Instrument wie General MIDI: 36 Bassdrum, 38 Snare, ...) ---- */
enum {
    D_KICK_TUNE = P_ENGINE_BASE, D_KICK_DECAY, D_KICK_PUNCH, D_KICK_CLICK, D_KICK_LVL,
    D_SN_TUNE, D_SN_DECAY, D_SN_SNAPPY, D_SN_NDECAY, D_SN_LVL,
    D_CP_TONE, D_CP_DECAY, D_CP_LVL,
    D_TOM_TUNE, D_TOM_DECAY, D_TOM_LVL,
    D_HH_TUNE, D_HH_TONE, D_CH_DECAY, D_OH_DECAY, D_HH_LVL,
    D_CY_DECAY, D_CY_LVL,
    D_RIM_LVL, D_CB_TUNE, D_CB_LVL,
    DRUM_END
};

/* ---- String Machine ---- */
enum {
    ST_16 = P_ENGINE_BASE, ST_8, ST_4, ST_WAVE, ST_TONE, ST_ATTACK, ST_RELEASE, ST_VIBRATO,
    ST_ENSEMBLE, ST_PHASER, ST_PH_RATE, ST_PH_FB,
    STR_END
};

/* ---- Wavetable ---- */
enum {
    WT_TABLE = P_ENGINE_BASE, WT_POS, WT_ENV_POS, WT_LFO_POS, WT_LFO_RATE, WT_DETUNE, WT_SUB,
    WT_CUTOFF, WT_RESO, WT_FLT_ENV, WT_KEYTRACK,
    WT_MA, WT_MD, WT_MS, WT_MR, WT_AA, WT_AD, WT_AS, WT_AR,
    WT_END
};

/* ---- Macro Osc ---- */
enum {
    MC_MODEL = P_ENGINE_BASE, MC_HARM, MC_TIMBRE, MC_MORPH, MC_ENV_TIMBRE, MC_ENV_MORPH,
    MC_DECAY, MC_SUSTAIN, MC_LPG_COLOR, MC_LFO_RATE, MC_LFO_TIMBRE,
    MACRO_END
};

/* ---- Saiten & Mallets ---- */
enum {
    PL_MODEL = P_ENGINE_BASE, PL_DECAY, PL_BRIGHT, PL_POSITION, PL_HARD, PL_STRUCT, PL_DAMP, PL_TREMOLO,
    PLUCK_END
};

/* ---- Orgel ---- */
enum {
    OR_D1 = P_ENGINE_BASE,   /* 9 Zugriegel: 16' 5 1/3' 8' 4' 2 2/3' 2' 1 3/5' 1 1/3' 1' */
    OR_PERC = OR_D1 + 9, OR_PERC_FAST, OR_PERC_LVL, OR_CLICK, OR_LESLIE, OR_LESLIE_MIX,
    ORGAN_END
};

/* ---- Chiptune ---- */
enum {
    CH_WAVE = P_ENGINE_BASE, CH_PW, CH_PWM_RATE, CH_PWM_DEPTH,
    CH_A, CH_D, CH_S, CH_R,
    CH_FLT, CH_CUTOFF, CH_RESO,
    CH_ARP, CH_ARP_RATE, CH_VIB, CH_VIB_DELAY, CH_BITS, CH_DOWNSAMPLE,
    CHIP_END
};

/* ---- Ambient & Drone ---- */
enum {
    AM_WAVE = P_ENGINE_BASE, AM_DENSITY, AM_DETUNE, AM_STACK, AM_DRIFT, AM_MOTION,
    AM_CUTOFF, AM_RESO, AM_FLT_MOD, AM_NOISE, AM_COMB,
    AM_ATTACK, AM_RELEASE, AM_HOLD, AM_SHIMMER, AM_DRONE_LVL,
    AM_GEN, AM_SCALE, AM_GEN_RANGE, AM_GEN_LEN, AM_GEN_BRIGHT, AM_GEN_LVL,
    AMB_END
};

/* Engine 13: Modular – 8 Modulplätze mit je Typ, Eingang A, Eingang B und drei Reglern (0..1) */
#define MOD_SLOTS     8
#define MOD_PER_SLOT  6
enum { MOD_TYPE = 0, MOD_INA, MOD_INB, MOD_K1, MOD_K2, MOD_K3 };
#define MOD_P(slot, k) (P_ENGINE_BASE + (slot) * MOD_PER_SLOT + (k))
enum { MOD_OUT = P_ENGINE_BASE + MOD_SLOTS * MOD_PER_SLOT, MOD_REL, MOD_LEVEL, MOD_END };
/* Modultypen und Quellen (Reihenfolge = Werte der Auswahl-Parameter) */
enum { MT_OFF, MT_VCO, MT_NOISE, MT_LPF, MT_HPF, MT_BPF, MT_VCA, MT_ADSR, MT_LFO, MT_MIX, MT_SH, MT_SLEW, MT_QUANT,
       MT_FOLD, MT_COMB, MT_RING, MT_CLKDIV, MT_ATTEN, MT_COUNT };
enum { MS_NONE, MS_M1, MS_M8 = MS_M1 + 7, MS_NOTE, MS_GATE, MS_VEL, MS_MODW, MS_RAND, MS_CLOCK, MS_COUNT };

_Static_assert((int)WT_END <= (int)NUM_PARAMS && (int)MACRO_END <= (int)NUM_PARAMS && (int)PLUCK_END <= (int)NUM_PARAMS &&
               (int)ORGAN_END <= (int)NUM_PARAMS && (int)CHIP_END <= (int)NUM_PARAMS && (int)AMB_END <= (int)NUM_PARAMS &&
               (int)MOD_END <= (int)NUM_PARAMS, "zu viele Engine-Parameter");
_Static_assert((int)FM_END <= (int)NUM_PARAMS && (int)DRUM_END <= (int)NUM_PARAMS && (int)STR_END <= (int)NUM_PARAMS,
               "zu viele Engine-Parameter");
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
/* Dasselbe in zwei Stufen, damit die Effekte auf dem zweiten Kern laufen können:
 * synth_render_dry() rechnet Ereignisse und Engines (Audio-Task), synth_render_fx() Effekte und Ausgang. */
#ifdef SYNTH_HOST
#define SYNTH_DRY_MAX 512    /* PC-Tests und Vorschau rechnen größere Blöcke */
#else
#define SYNTH_DRY_MAX 48     /* Gerät: AUDIO_BLOCK, spart internen RAM */
#endif
typedef struct { int frames; float p[NUM_PARAMS]; float mono[SYNTH_DRY_MAX]; } synth_dry_t;
void synth_render_dry(synth_dry_t *d, int frames);
void synth_render_fx(const synth_dry_t *d, int16_t *out);
/* Rechenzeit seit dem letzten Aufruf in CPU-Takten, aufgeteilt nach Engine und Effekten
 * (der Rest der Gesamtlast sind Ausgang, Sequencer, MIDI und Unterbrechungen) */
enum { SYNTH_LOAD_ENGINE, SYNTH_LOAD_CHORUS, SYNTH_LOAD_DELAY, SYNTH_LOAD_REVERB, SYNTH_LOAD_N };
void synth_take_load(uint32_t *cyc);   /* SYNTH_LOAD_N Werte */

/* Statistik */
int synth_active_voices(void);

/* ------------------------------------------------------------------------ */
/* Spielhilfen: Arpeggiator, Layer/Split, MIDI-Learn (global, nicht im Preset) */
/* ------------------------------------------------------------------------ */
enum { ARP_UP, ARP_DOWN, ARP_UPDOWN, ARP_RANDOM, ARP_ORDER, ARP_CHORD, ARP_MODES };
enum { ARP_R4, ARP_R8, ARP_R8T, ARP_R16, ARP_R16T, ARP_R32, ARP_RATES };
enum { LAYER_OFF, LAYER_LAYER, LAYER_SPLIT };

typedef struct {
    uint8_t arp_on, arp_mode, arp_rate, arp_oct, arp_latch;   /* arp_oct 1..4 */
    float   arp_gate;                                         /* 0.05..1 */
    uint8_t layer_mode, split;                                /* split: erste Note von Sound A */
    int8_t  layer_oct;                                        /* Transponierung von Sound B in Oktaven */
    float   layer_level;                                      /* 0..1.5 */
} synth_perf_t;

void synth_perf_defaults(synth_perf_t *p);
void synth_set_perf(const synth_perf_t *p);         /* Thread-sicher, wirkt ab dem nächsten Block */
void synth_get_perf(synth_perf_t *p);
/* Sound B für Layer/Split: komplette Parameter eines Presets (Index 0 = Engine). NULL = kein Sound B. */
void synth_set_layer_params(const float *values);
/* Dasselbe ohne Warten (auch aus dem Audio-Task): false = die vorige Übergabe läuft noch, später nochmal */
bool synth_try_set_layer_params(const float *values);
/* -1 = Sound B aus (keiner gewählt oder gleiche Engine wie Sound A), sonst Engine von B */
int  synth_layer_engine(void);
/* Tempo für den Arpeggiator (BPM), z. B. vom Sequencer oder der MIDI-Clock */
void synth_set_tempo(float bpm);
/* Interne Effekte (Chorus, Delay, Hall) global aus, unabhängig vom Preset (für externe Effektgeräte).
 * Beim Wiedereinschalten werden die Effektpuffer geleert. Nicht aus dem Audio-Task aufrufen. */
void synth_set_fx_off(bool off);
bool synth_fx_off(void);
/* Hall „Sparsam“: mit halber Abtastrate (halbe Rechenzeit, Höhen über ca. 12 kHz etwas dunkler) */
void synth_set_reverb_lite(bool lite);
bool synth_reverb_lite(void);
/* Stimmenzahl begrenzen (0 = alle der Engine, sonst 1..8). Bei 1 oder 2 Stimmen rechnen Poly VA und FM 4-OP
 * mit doppelter Abtastrate und Poly DCO mit nichtlinearem Filter (höhere Klangqualität). */
void synth_set_voice_limit(int n);
int  synth_voice_limit(void);
/* Vom Arpeggiator erzeugte Noten zusätzlich melden (z. B. als MIDI an den Rechner). Läuft im Audio-Task. */
void synth_set_note_out(void (*fn)(uint8_t status, uint8_t note, uint8_t vel));

/* MIDI-Learn: CC → Parameter (gilt für Sound A). -1 = keine Zuordnung. */
void synth_learn_arm(int param);                    /* nächster eingehender CC wird diesem Parameter zugeordnet; -1 = abbrechen */
int  synth_learn_armed(void);
void synth_learn_set(uint8_t cc, int param);
int  synth_learn_get(uint8_t cc);
/* Liefert eine neue Zuordnung (cc | param << 8) aus dem Audio-Task, sonst -1 */
int  synth_learn_take_event(void);

#ifdef __cplusplus
}
#endif
