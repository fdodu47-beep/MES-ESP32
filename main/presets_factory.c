/*
 * Werksklänge: Engine + Abweichungen von deren Standardwerten.
 * Reihenfolge = Preset-Platz = MIDI Program Change (0-basiert).
 *   1-16 Poly VA, 17-24 Mono 3-OSC, 25-32 Acid Bass, 33-40 Poly DCO
 */
#include "synth.h"
#include "presets_factory.h"

typedef struct { int id; float v; } pv_t;
typedef struct { const char *name; int engine; pv_t v[24]; } factory_t;

#define END {-1, 0}

static const factory_t s_factory[] = {
    /* 1 */ {"Init", ENG_VA, {END}},
    /* 2 */ {"Warm Pad", ENG_VA, {{P_AENV_A, 0.6f}, {P_AENV_R, 1.2f}, {P_AENV_S, 0.8f}, {P_CUTOFF, 900}, {P_FLT_ENV, 1.0f},
                        {P_OSC2_FINE, 12}, {P_LFO_RATE, 0.3f}, {P_LFO_FILTER, 0.5f}, {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.5f}, {P_VOLUME, 0.6f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.7f}, {P_REV_MIX, 0.35f}, {P_REV_SIZE, 0.75f}, END}},
    /* 3 */ {"Acid Bass", ENG_VA, {{P_OSC2_SEMI, -12}, {P_AENV_D, 0.25f}, {P_AENV_S, 0}, {P_CUTOFF, 220}, {P_RESO, 0.8f},
                         {P_FLT_ENV, 4}, {P_FENV_D, 0.18f}, {P_FENV_S, 0}, {P_DLY_MIX, 0.1f}, {P_VOLUME, 0.95f}, {P_DRIVE, 0.45f}, END}},
    /* 4 */ {"Square Lead", ENG_VA, {{P_OSC1_WAVE, 1}, {P_PW, 0.3f}, {P_CUTOFF, 2500}, {P_FLT_ENV, 1.5f}, {P_LFO_RATE, 5.5f},
                           {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.45f}, {P_DLY_TIME, 0.33f}, {P_VOLUME, 0.75f}, {P_REV_MIX, 0.2f}, END}},
    /* 5 */ {"Pluck", ENG_VA, {{P_OSC2_WAVE, 1}, {P_OSC2_SEMI, 12}, {P_OSC_MIX, 0.3f}, {P_AENV_D, 0.35f}, {P_AENV_S, 0},
                     {P_AENV_R, 0.3f}, {P_CUTOFF, 500}, {P_FLT_ENV, 3.5f}, {P_FENV_D, 0.2f}, {P_FENV_S, 0},
                     {P_DLY_MIX, 0.3f}, {P_VOLUME, 0.9f}, {P_REV_MIX, 0.25f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.4f}, END}},
    /* 6 */ {"Soft Keys", ENG_VA, {{P_OSC1_WAVE, 2}, {P_OSC2_WAVE, 3}, {P_OSC2_SEMI, 12}, {P_OSC2_FINE, 3}, {P_AENV_D, 1.5f},
                         {P_AENV_S, 0.3f}, {P_AENV_R, 0.6f}, {P_CUTOFF, 3000}, {P_FLT_ENV, 0.5f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.6f}, {P_REV_MIX, 0.2f}, END}},
    /* 7 */ {"Sub Bass", ENG_VA, {{P_OSC1_WAVE, 3}, {P_OSC2_WAVE, 2}, {P_OSC2_SEMI, 12}, {P_OSC2_FINE, 0}, {P_OSC_MIX, 0.25f},
                        {P_CUTOFF, 400}, {P_RESO, 0.1f}, {P_FLT_ENV, 1.0f}, {P_FENV_D, 0.15f}, {P_FENV_S, 0},
                        {P_AENV_D, 0.5f}, {P_AENV_S, 0.9f}, {P_AENV_R, 0.12f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.95f}, END}},
    /* 8 */ {"Brass", ENG_VA, {{P_OSC2_FINE, 9}, {P_CUTOFF, 600}, {P_RESO, 0.2f}, {P_FLT_ENV, 3.5f}, {P_FENV_A, 0.08f},
                     {P_FENV_D, 0.4f}, {P_FENV_S, 0.5f}, {P_FENV_R, 0.3f}, {P_AENV_A, 0.05f}, {P_AENV_S, 0.85f},
                     {P_AENV_R, 0.25f}, {P_DLY_MIX, 0.15f}, {P_VOLUME, 0.8f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.4f}, {P_REV_MIX, 0.2f}, END}},
    /* 9 */ {"Strings", ENG_VA, {{P_OSC2_FINE, 15}, {P_CUTOFF, 2500}, {P_RESO, 0.05f}, {P_FLT_ENV, 0.5f}, {P_AENV_A, 0.4f},
                       {P_AENV_D, 0.5f}, {P_AENV_S, 0.9f}, {P_AENV_R, 0.9f}, {P_LFO_RATE, 5}, {P_LFO_PITCH, 0.08f},
                       {P_DLY_MIX, 0.25f}, {P_DLY_FB, 0.4f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.8f}, {P_REV_MIX, 0.3f}, {P_REV_SIZE, 0.7f}, END}},
    /* 10 */ {"Reso Sweep", ENG_VA, {{P_OSC2_WAVE, 1}, {P_CUTOFF, 300}, {P_RESO, 0.75f}, {P_FLT_ENV, 0}, {P_LFO_RATE, 0.1f},
                           {P_LFO_FILTER, 2.5f}, {P_AENV_A, 0.8f}, {P_AENV_S, 1}, {P_AENV_R, 1.5f},
                           {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.55f}, {P_REV_MIX, 0.45f}, {P_REV_SIZE, 0.85f}, END}},
    /* 11 */ {"Glocke", ENG_VA, {{P_OSC1_WAVE, 3}, {P_OSC2_WAVE, 3}, {P_OSC2_SEMI, 19}, {P_OSC2_FINE, 0}, {P_OSC_MIX, 0.35f},
                       {P_CUTOFF, 8000}, {P_FLT_ENV, 0}, {P_AENV_A, 0.001f}, {P_AENV_D, 1.8f}, {P_AENV_S, 0},
                       {P_AENV_R, 1.5f}, {P_VEL_SENS, 0.8f}, {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.4f}, {P_REV_MIX, 0.4f}, {P_REV_SIZE, 0.8f}, {P_REV_DAMP, 0.25f}, END}},
    /* 12 */ {"Chord Stab", ENG_VA, {{P_OSC2_FINE, 10}, {P_CUTOFF, 700}, {P_RESO, 0.4f}, {P_FLT_ENV, 3}, {P_FENV_D, 0.15f},
                           {P_FENV_S, 0}, {P_AENV_D, 0.25f}, {P_AENV_S, 0}, {P_AENV_R, 0.2f}, {P_DLY_MIX, 0.3f},
                           {P_DLY_FB, 0.35f}, {P_DLY_TIME, 0.36f}, {P_VOLUME, 0.9f}, {P_REV_MIX, 0.25f}, {P_DRIVE, 0.15f}, END}},
    /* 13 */ {"Trance Saw", ENG_VA, {{P_OSC2_FINE, 25}, {P_CUTOFF, 3500}, {P_RESO, 0.2f}, {P_FLT_ENV, 1}, {P_AENV_D, 0.3f},
                           {P_AENV_S, 0.8f}, {P_AENV_R, 0.4f}, {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.5f},
                           {P_DLY_TIME, 0.33f}, {P_VOLUME, 0.6f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.3f}, END}},
    /* 14 */ {"Wobble Bass", ENG_VA, {{P_OSC2_WAVE, 1}, {P_OSC2_SEMI, -12}, {P_CUTOFF, 150}, {P_RESO, 0.6f}, {P_FLT_ENV, 0},
                            {P_LFO_WAVE, 1}, {P_LFO_RATE, 4}, {P_LFO_FILTER, 3}, {P_AENV_S, 1}, {P_AENV_R, 0.1f},
                            {P_DLY_MIX, 0}, {P_VOLUME, 0.85f}, {P_DRIVE, 0.4f}, END}},
    /* 15 */ {"Saw Bass", ENG_VA, {{P_OSC2_SEMI, -12}, {P_OSC2_FINE, 5}, {P_CUTOFF, 500}, {P_RESO, 0.25f}, {P_FLT_ENV, 2},
                         {P_FENV_D, 0.25f}, {P_FENV_S, 0.1f}, {P_AENV_D, 0.3f}, {P_AENV_S, 0.6f}, {P_AENV_R, 0.1f},
                         {P_DLY_MIX, 0}, {P_VOLUME, 0.9f}, {P_DRIVE, 0.25f}, END}},
    /* 16 */ {"Orgel", ENG_VA, {{P_OSC1_WAVE, 3}, {P_OSC2_WAVE, 1}, {P_OSC2_SEMI, 12}, {P_OSC2_FINE, 0}, {P_OSC_MIX, 0.3f},
                      {P_CUTOFF, 3000}, {P_FLT_ENV, 0}, {P_AENV_A, 0.005f}, {P_AENV_D, 0.1f}, {P_AENV_S, 1},
                      {P_AENV_R, 0.08f}, {P_LFO_RATE, 6}, {P_LFO_PITCH, 0.05f}, {P_DLY_MIX, 0.15f}, {P_CHORUS_MODE, 3}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.15f}, END}},
    /* ---- Mono 3-OSC ---- */
    /* 17 */ {"Fat Bass", ENG_MONO, {{M_O1_RANGE, 1}, {M_O2_RANGE, 1}, {M_O2_FREQ, 0.12f}, {M_O3_RANGE, 1}, {M_O3_WAVE, 3},
                         {M_MIX3, 0.55f}, {M_CUTOFF, 350}, {M_EMPH, 0.35f}, {M_CONTOUR, 2.5f}, {M_FD, 0.3f}, {M_FS, 0.2f},
                         {M_AA, 0.003f}, {M_AD, 0.4f}, {M_AS, 0.9f}, {P_DRIVE, 0.35f}, {P_VOLUME, 0.85f}, END}},
    /* 18 */ {"Classic Lead", ENG_MONO, {{M_O2_WAVE, 3}, {M_O2_FREQ, 0.1f}, {M_O3_RANGE, 0}, {M_O3_WAVE, 0}, {M_O3_FREQ, 2.7f},
                             {M_CUTOFF, 1500}, {M_EMPH, 0.5f}, {M_CONTOUR, 2}, {M_FD, 0.6f}, {M_FS, 0.5f},
                             {M_GLIDE_MODE, 2}, {M_GLIDE, 0.08f}, {M_MOD_OSC, 1}, {P_DLY_MIX, 0.25f}, {P_REV_MIX, 0.2f}, END}},
    /* 19 */ {"Mono Brass", ENG_MONO, {{M_O3_RANGE, 2}, {M_MIX3, 0.6f}, {M_O3_FREQ, -0.08f}, {M_CUTOFF, 500}, {M_EMPH, 0.15f},
                           {M_CONTOUR, 3.2f}, {M_FA, 0.08f}, {M_FD, 0.5f}, {M_FS, 0.55f}, {M_AA, 0.04f}, {M_AS, 0.9f},
                           {M_DECAY_SW, 1}, {M_AD, 0.3f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.3f}, {P_REV_MIX, 0.2f}, END}},
    /* 20 */ {"Funk Bass", ENG_MONO, {{M_O1_RANGE, 1}, {M_O1_WAVE, 4}, {M_O2_RANGE, 1}, {M_CUTOFF, 250}, {M_EMPH, 0.55f},
                          {M_CONTOUR, 3.5f}, {M_FD, 0.18f}, {M_FS, 0}, {M_KEYTRACK, 2}, {M_AA, 0.002f}, {M_AD, 0.35f},
                          {M_AS, 0.6f}, {P_DRIVE, 0.2f}, {P_VOLUME, 0.85f}, END}},
    /* 21 */ {"Filter Sweep", ENG_MONO, {{M_O2_FREQ, 0.15f}, {M_O3_RANGE, 4}, {M_O3_FREQ, -0.12f}, {M_MIX3, 0.7f},
                             {M_CUTOFF, 200}, {M_EMPH, 0.75f}, {M_CONTOUR, 4.5f}, {M_FA, 2}, {M_FD, 3}, {M_FS, 0.1f},
                             {M_AA, 0.5f}, {M_AS, 1}, {M_DECAY_SW, 1}, {M_AD, 2}, {P_REV_MIX, 0.45f}, {P_DLY_MIX, 0.35f}, END}},
    /* 22 */ {"Soft Flute", ENG_MONO, {{M_O1_RANGE, 3}, {M_O1_WAVE, 0}, {M_MIX2, 0}, {M_NOISE, 0.15f}, {M_O3_RANGE, 0},
                           {M_O3_WAVE, 0}, {M_O3_FREQ, 2.5f}, {M_MODAMT, 0.12f}, {M_MOD_OSC, 1}, {M_CUTOFF, 1400},
                           {M_EMPH, 0.1f}, {M_CONTOUR, 1}, {M_FA, 0.08f}, {M_FD, 0.3f}, {M_FS, 0.7f}, {M_AA, 0.08f},
                           {M_AS, 0.9f}, {P_REV_MIX, 0.35f}, END}},
    /* 23 */ {"Vibrato Lead", ENG_MONO, {{M_O1_WAVE, 3}, {M_O2_RANGE, 3}, {M_O2_WAVE, 5}, {M_O2_FREQ, 0.05f}, {M_MIX2, 0.6f},
                             {M_O3_RANGE, 0}, {M_O3_WAVE, 0}, {M_O3_FREQ, 2.9f}, {M_MODAMT, 0.2f}, {M_MOD_OSC, 1},
                             {M_CUTOFF, 1100}, {M_EMPH, 0.6f}, {M_GLIDE_MODE, 1}, {M_GLIDE, 0.06f}, {P_DLY_MIX, 0.3f}, END}},
    /* 24 */ {"Noise Perc", ENG_MONO, {{M_O1_RANGE, 0}, {M_O1_WAVE, 0}, {M_MIX1, 0.7f}, {M_MIX2, 0}, {M_NOISE, 1},
                           {M_CUTOFF, 2500}, {M_EMPH, 0.7f}, {M_CONTOUR, 2.5f}, {M_FD, 0.12f}, {M_FS, 0}, {M_KEYTRACK, 3},
                           {M_AA, 0.001f}, {M_AD, 0.15f}, {M_AS, 0}, {M_DECAY_SW, 1}, {M_DRIFT, 0}, {P_REV_MIX, 0.15f}, END}},

    /* ---- Acid Bass ---- */
    /* 25 */ {"Acid Classic", ENG_ACID, {{A_CUTOFF, 300}, {A_RESO, 0.82f}, {A_ENVMOD, 0.6f}, {A_DECAY, 0.5f}, {A_ACCENT, 0.7f},
                             {P_DRIVE, 0.25f}, {P_DLY_MIX, 0.15f}, END}},
    /* 26 */ {"Acid Square", ENG_ACID, {{A_WAVE, 1}, {A_CUTOFF, 380}, {A_RESO, 0.75f}, {A_ENVMOD, 0.5f}, {A_DECAY, 0.35f},
                            {A_ACCENT, 0.6f}, {P_DRIVE, 0.15f}, {P_DLY_MIX, 0.15f}, END}},
    /* 27 */ {"Squelch", ENG_ACID, {{A_CUTOFF, 180}, {A_RESO, 0.92f}, {A_ENVMOD, 0.8f}, {A_DECAY, 0.9f}, {A_ACCENT, 0.9f},
                        {P_DRIVE, 0.5f}, {P_DLY_MIX, 0.25f}, {P_DLY_FB, 0.45f}, {P_VOLUME, 0.65f}, END}},
    /* 28 */ {"Deep Acid", ENG_ACID, {{A_TUNE, -12}, {A_CUTOFF, 140}, {A_RESO, 0.6f}, {A_ENVMOD, 0.35f}, {A_DECAY, 0.3f},
                          {A_ACCENT, 0.4f}, {P_DRIVE, 0.1f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.85f}, END}},
    /* 29 */ {"Rubber", ENG_ACID, {{A_WAVE, 1}, {A_CUTOFF, 220}, {A_RESO, 0.85f}, {A_ENVMOD, 0.65f}, {A_DECAY, 0.25f},
                       {A_ACCENT, 0.8f}, {A_SLIDE, 0.1f}, {P_DLY_MIX, 0.1f}, END}},
    /* 30 */ {"Screamer", ENG_ACID, {{A_CUTOFF, 600}, {A_RESO, 0.95f}, {A_ENVMOD, 0.7f}, {A_DECAY, 1.2f}, {A_ACCENT, 1},
                         {P_DRIVE, 0.8f}, {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.5f}, {P_REV_MIX, 0.15f}, {P_VOLUME, 0.6f}, END}},
    /* 31 */ {"Acid Pluck", ENG_ACID, {{A_TUNE, 12}, {A_CUTOFF, 500}, {A_RESO, 0.5f}, {A_ENVMOD, 0.45f}, {A_DECAY, 0.18f},
                           {A_ACCENT, 0.5f}, {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.4f}, {P_REV_MIX, 0.2f}, END}},
    /* 32 */ {"Dub Acid", ENG_ACID, {{A_CUTOFF, 250}, {A_RESO, 0.8f}, {A_ENVMOD, 0.5f}, {A_DECAY, 0.6f}, {A_ACCENT, 0.6f},
                         {P_DLY_MIX, 0.45f}, {P_DLY_FB, 0.6f}, {P_DLY_TIME, 0.375f}, {P_REV_MIX, 0.3f}, END}},

    /* ---- Poly DCO ---- */
    /* 33 */ {"DCO Strings", ENG_DCO, {{J_CUTOFF, 3000}, {J_RESO, 0.05f}, {J_ENV, 0.05f}, {J_A, 0.35f}, {J_D, 1}, {J_S, 0.9f},
                            {J_R, 0.9f}, {J_LFO_RATE, 5}, {J_LFO_DELAY, 0.8f}, {J_LFO_PITCH, 0.15f}, {J_HPF, 1},
                            {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.7f}, {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0}, END}},
    /* 34 */ {"PWM Pad", ENG_DCO, {{J_SAW, 0}, {J_PULSE, 1}, {J_PWM_SRC, 1}, {J_PW, 0.75f}, {J_LFO_RATE, 0.5f}, {J_SUB, 0.3f},
                        {J_CUTOFF, 1800}, {J_ENV, 0.1f}, {J_A, 0.5f}, {J_S, 0.9f}, {J_R, 1.2f},
                        {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.7f}, {P_REV_MIX, 0.35f}, {P_DLY_MIX, 0}, END}},
    /* 35 */ {"Poly Brass", ENG_DCO, {{J_CUTOFF, 450}, {J_ENV, 0.6f}, {J_RESO, 0.15f}, {J_A, 0.05f}, {J_D, 0.6f}, {J_S, 0.6f},
                           {J_R, 0.25f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.4f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, END}},
    /* 36 */ {"DCO Bass", ENG_DCO, {{J_RANGE, 0}, {J_SUB, 0.8f}, {J_CUTOFF, 350}, {J_ENV, 0.45f}, {J_RESO, 0.25f}, {J_D, 0.3f},
                         {J_S, 0.3f}, {J_R, 0.1f}, {J_KEYTRACK, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.9f}, END}},
    /* 37 */ {"Pulse Keys", ENG_DCO, {{J_SAW, 0}, {J_PULSE, 1}, {J_PWM_SRC, 0}, {J_PW, 0.25f}, {J_HPF, 1}, {J_CUTOFF, 1500},
                           {J_ENV, 0.4f}, {J_RESO, 0.2f}, {J_D, 1}, {J_S, 0.2f}, {J_R, 0.5f},
                           {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, END}},
    /* 38 */ {"Chorus Lead", ENG_DCO, {{J_PULSE, 1}, {J_PWM_SRC, 2}, {J_PW, 0.6f}, {J_CUTOFF, 2500}, {J_RESO, 0.3f}, {J_ENV, 0.2f},
                            {J_A, 0.01f}, {J_S, 0.8f}, {J_R, 0.3f}, {J_LFO_RATE, 5.5f}, {J_LFO_DELAY, 0.5f},
                            {J_LFO_PITCH, 0.2f}, {P_DLY_MIX, 0.3f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.5f}, END}},
    /* 39 */ {"Glass Pad", ENG_DCO, {{J_SAW, 0}, {J_PULSE, 1}, {J_PWM_SRC, 0}, {J_PW, 0.9f}, {J_HPF, 2}, {J_CUTOFF, 6000},
                          {J_RESO, 0.3f}, {J_ENV, 0.15f}, {J_A, 1}, {J_D, 2}, {J_S, 0.7f}, {J_R, 2},
                          {P_CHORUS_MODE, 3}, {P_CHORUS_MIX, 0.6f}, {P_REV_MIX, 0.5f}, {P_REV_SIZE, 0.85f}, {P_DLY_MIX, 0}, END}},
    /* 40 */ {"Gate Organ", ENG_DCO, {{J_PULSE, 1}, {J_SUB, 0.6f}, {J_VCA, 1}, {J_CUTOFF, 4000}, {J_ENV, 0},
                           {P_CHORUS_MODE, 3}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.15f}, {P_DLY_MIX, 0}, END}},
};

#define COUNT ((int)(sizeof(s_factory) / sizeof(s_factory[0])))

int preset_factory_count(void) { return COUNT; }

const char *preset_factory_name(int i) { return (i >= 0 && i < COUNT) ? s_factory[i].name : 0; }

bool preset_factory_apply(int i)
{
    if (i < 0 || i >= COUNT) return false;
    synth_set_param(P_ENGINE, s_factory[i].engine);
    synth_reset_defaults();
    for (const pv_t *pv = s_factory[i].v; pv->id >= 0; pv++) synth_set_param(pv->id, pv->v);
    return true;
}
