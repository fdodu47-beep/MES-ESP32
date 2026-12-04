/*
 * Werksklänge: Engine + Abweichungen von deren Standardwerten.
 * Reihenfolge = Preset-Platz = MIDI Program Change (0-basiert).
 *   1-16 Poly VA, 17-24 Mono 3-OSC, 25-32 Acid Bass, 33-40 Poly DCO,
 *   41-48 FM 4-OP, 49-52 Drums, 53-56 String Machine
 * Platz 1-16 je Engine stehen hier, 17-128 erzeugt tools/gen_presets.py in
 * presets_factory_more.inc (wird unten in die Tabelle eingebunden).
 */
#include "synth.h"
#include "presets_factory.h"

typedef struct { int id; float v; } pv_t;
typedef struct { const char *name; int engine; pv_t v[64]; } factory_t;   /* 64 > größte Klangdefinition (Modular: 8 Module × 6 + Ausgang + Effekte) */

#define END {-1, 0}

static const factory_t s_factory[] = {
    /* 1 */ {"Init", ENG_VA, {{P_VOLUME, 0.84f}, END}},
    /* 2 */ {"Warm Pad", ENG_VA, {{P_AENV_A, 0.6f}, {P_AENV_R, 1.2f}, {P_AENV_S, 0.8f}, {P_CUTOFF, 900}, {P_FLT_ENV, 1.0f},
                        {P_OSC2_FINE, 12}, {P_LFO_RATE, 0.3f}, {P_LFO_FILTER, 0.5f}, {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.5f}, {P_VOLUME, 0.81f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.7f}, {P_REV_MIX, 0.35f}, {P_REV_SIZE, 0.75f}, END}},
    /* 3 */ {"Acid Bass", ENG_VA, {{P_OSC2_SEMI, -12}, {P_AENV_D, 0.25f}, {P_AENV_S, 0}, {P_CUTOFF, 220}, {P_RESO, 0.8f},
                         {P_FLT_ENV, 4}, {P_FENV_D, 0.18f}, {P_FENV_S, 0}, {P_DLY_MIX, 0.1f}, {P_VOLUME, 0.96f}, {P_DRIVE, 0.45f}, END}},
    /* 4 */ {"Square Lead", ENG_VA, {{P_OSC1_WAVE, 1}, {P_PW, 0.3f}, {P_CUTOFF, 2500}, {P_FLT_ENV, 1.5f}, {P_LFO_RATE, 5.5f},
                           {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.45f}, {P_DLY_TIME, 0.33f}, {P_VOLUME, 0.54f}, {P_REV_MIX, 0.2f}, END}},
    /* 5 */ {"Pluck", ENG_VA, {{P_OSC2_WAVE, 1}, {P_OSC2_SEMI, 12}, {P_OSC_MIX, 0.3f}, {P_AENV_D, 0.35f}, {P_AENV_S, 0},
                     {P_AENV_R, 0.3f}, {P_CUTOFF, 500}, {P_FLT_ENV, 3.5f}, {P_FENV_D, 0.2f}, {P_FENV_S, 0},
                     {P_DLY_MIX, 0.3f}, {P_VOLUME, 0.81f}, {P_REV_MIX, 0.25f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.4f}, END}},
    /* 6 */ {"Soft Keys", ENG_VA, {{P_OSC1_WAVE, 2}, {P_OSC2_WAVE, 3}, {P_OSC2_SEMI, 12}, {P_OSC2_FINE, 3}, {P_AENV_D, 1.5f},
                         {P_AENV_S, 0.3f}, {P_AENV_R, 0.6f}, {P_CUTOFF, 3000}, {P_FLT_ENV, 0.5f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.6f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 0.76f}, END}},
    /* 7 */ {"Sub Bass", ENG_VA, {{P_OSC1_WAVE, 3}, {P_OSC2_WAVE, 2}, {P_OSC2_SEMI, 12}, {P_OSC2_FINE, 0}, {P_OSC_MIX, 0.25f},
                        {P_CUTOFF, 400}, {P_RESO, 0.1f}, {P_FLT_ENV, 1.0f}, {P_FENV_D, 0.15f}, {P_FENV_S, 0},
                        {P_AENV_D, 0.5f}, {P_AENV_S, 0.9f}, {P_AENV_R, 0.12f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.72f}, END}},
    /* 8 */ {"Brass", ENG_VA, {{P_OSC2_FINE, 9}, {P_CUTOFF, 600}, {P_RESO, 0.2f}, {P_FLT_ENV, 3.5f}, {P_FENV_A, 0.08f},
                     {P_FENV_D, 0.4f}, {P_FENV_S, 0.5f}, {P_FENV_R, 0.3f}, {P_AENV_A, 0.05f}, {P_AENV_S, 0.85f},
                     {P_AENV_R, 0.25f}, {P_DLY_MIX, 0.15f}, {P_VOLUME, 0.83f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.4f}, {P_REV_MIX, 0.2f}, END}},
    /* 9 */ {"Strings", ENG_VA, {{P_OSC2_FINE, 15}, {P_CUTOFF, 2500}, {P_RESO, 0.05f}, {P_FLT_ENV, 0.5f}, {P_AENV_A, 0.4f},
                       {P_AENV_D, 0.5f}, {P_AENV_S, 0.9f}, {P_AENV_R, 0.9f}, {P_LFO_RATE, 5}, {P_LFO_PITCH, 0.08f},
                       {P_DLY_MIX, 0.25f}, {P_DLY_FB, 0.4f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.8f}, {P_REV_MIX, 0.3f}, {P_REV_SIZE, 0.7f}, {P_VOLUME, 0.78f}, END}},
    /* 10 */ {"Reso Sweep", ENG_VA, {{P_OSC2_WAVE, 1}, {P_CUTOFF, 300}, {P_RESO, 0.75f}, {P_FLT_ENV, 0}, {P_LFO_RATE, 0.1f},
                           {P_LFO_FILTER, 2.5f}, {P_AENV_A, 0.8f}, {P_AENV_S, 1}, {P_AENV_R, 1.5f},
                           {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.55f}, {P_REV_MIX, 0.45f}, {P_REV_SIZE, 0.85f}, {P_VOLUME, 0.49f}, END}},
    /* 11 */ {"Bell", ENG_VA, {{P_OSC1_WAVE, 3}, {P_OSC2_WAVE, 3}, {P_OSC2_SEMI, 19}, {P_OSC2_FINE, 0}, {P_OSC_MIX, 0.35f},
                       {P_CUTOFF, 8000}, {P_FLT_ENV, 0}, {P_AENV_A, 0.001f}, {P_AENV_D, 1.8f}, {P_AENV_S, 0},
                       {P_AENV_R, 1.5f}, {P_VEL_SENS, 0.8f}, {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.4f}, {P_REV_MIX, 0.4f}, {P_REV_SIZE, 0.8f}, {P_REV_DAMP, 0.25f}, {P_VOLUME, 0.76f}, END}},
    /* 12 */ {"Chord Stab", ENG_VA, {{P_OSC2_FINE, 10}, {P_CUTOFF, 700}, {P_RESO, 0.4f}, {P_FLT_ENV, 3}, {P_FENV_D, 0.15f},
                           {P_FENV_S, 0}, {P_AENV_D, 0.25f}, {P_AENV_S, 0}, {P_AENV_R, 0.2f}, {P_DLY_MIX, 0.3f},
                           {P_DLY_FB, 0.35f}, {P_DLY_TIME, 0.36f}, {P_VOLUME, 0.89f}, {P_REV_MIX, 0.25f}, {P_DRIVE, 0.15f}, END}},
    /* 13 */ {"Trance Saw", ENG_VA, {{P_OSC2_FINE, 25}, {P_CUTOFF, 3500}, {P_RESO, 0.2f}, {P_FLT_ENV, 1}, {P_AENV_D, 0.3f},
                           {P_AENV_S, 0.8f}, {P_AENV_R, 0.4f}, {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.5f},
                           {P_DLY_TIME, 0.33f}, {P_VOLUME, 0.81f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.3f}, END}},
    /* 14 */ {"Wobble Bass", ENG_VA, {{P_OSC2_WAVE, 1}, {P_OSC2_SEMI, -12}, {P_CUTOFF, 150}, {P_RESO, 0.6f}, {P_FLT_ENV, 0},
                            {P_LFO_WAVE, 1}, {P_LFO_RATE, 4}, {P_LFO_FILTER, 3}, {P_AENV_S, 1}, {P_AENV_R, 0.1f},
                            {P_DLY_MIX, 0}, {P_VOLUME, 0.76f}, {P_DRIVE, 0.4f}, END}},
    /* 15 */ {"Saw Bass", ENG_VA, {{P_OSC2_SEMI, -12}, {P_OSC2_FINE, 5}, {P_CUTOFF, 500}, {P_RESO, 0.25f}, {P_FLT_ENV, 2},
                         {P_FENV_D, 0.25f}, {P_FENV_S, 0.1f}, {P_AENV_D, 0.3f}, {P_AENV_S, 0.6f}, {P_AENV_R, 0.1f},
                         {P_DLY_MIX, 0}, {P_VOLUME, 0.88f}, {P_DRIVE, 0.25f}, END}},
    /* 16 */ {"Organ", ENG_VA, {{P_OSC1_WAVE, 3}, {P_OSC2_WAVE, 1}, {P_OSC2_SEMI, 12}, {P_OSC2_FINE, 0}, {P_OSC_MIX, 0.3f},
                      {P_CUTOFF, 3000}, {P_FLT_ENV, 0}, {P_AENV_A, 0.005f}, {P_AENV_D, 0.1f}, {P_AENV_S, 1},
                      {P_AENV_R, 0.08f}, {P_LFO_RATE, 6}, {P_LFO_PITCH, 0.05f}, {P_DLY_MIX, 0.15f}, {P_CHORUS_MODE, 3}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.15f}, {P_VOLUME, 0.61f}, END}},
    /* ---- Mono 3-OSC ---- */
    /* 17 */ {"Fat Bass", ENG_MONO, {{M_O1_RANGE, 1}, {M_O2_RANGE, 1}, {M_O2_FREQ, 0.12f}, {M_O3_RANGE, 1}, {M_O3_WAVE, 3},
                         {M_MIX3, 0.55f}, {M_CUTOFF, 350}, {M_EMPH, 0.35f}, {M_CONTOUR, 2.5f}, {M_FD, 0.3f}, {M_FS, 0.2f},
                         {M_AA, 0.003f}, {M_AD, 0.4f}, {M_AS, 0.9f}, {P_DRIVE, 0.35f}, {P_VOLUME, 0.82f}, END}},
    /* 18 */ {"Classic Lead", ENG_MONO, {{M_O2_WAVE, 3}, {M_O2_FREQ, 0.1f}, {M_O3_RANGE, 0}, {M_O3_WAVE, 0}, {M_O3_FREQ, 2.7f},
                             {M_CUTOFF, 1500}, {M_EMPH, 0.5f}, {M_CONTOUR, 2}, {M_FD, 0.6f}, {M_FS, 0.5f},
                             {M_GLIDE_MODE, 2}, {M_GLIDE, 0.08f}, {M_MOD_OSC, 1}, {P_DLY_MIX, 0.25f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 1.00f}, END}},
    /* 19 */ {"Mono Brass", ENG_MONO, {{M_O3_RANGE, 2}, {M_MIX3, 0.6f}, {M_O3_FREQ, -0.08f}, {M_CUTOFF, 500}, {M_EMPH, 0.15f},
                           {M_CONTOUR, 3.2f}, {M_FA, 0.08f}, {M_FD, 0.5f}, {M_FS, 0.55f}, {M_AA, 0.04f}, {M_AS, 0.9f},
                           {M_DECAY_SW, 1}, {M_AD, 0.3f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.3f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 1.00f}, END}},
    /* 20 */ {"Funk Bass", ENG_MONO, {{M_O1_RANGE, 1}, {M_O1_WAVE, 4}, {M_O2_RANGE, 1}, {M_CUTOFF, 250}, {M_EMPH, 0.55f},
                          {M_CONTOUR, 3.5f}, {M_FD, 0.18f}, {M_FS, 0}, {M_KEYTRACK, 2}, {M_AA, 0.002f}, {M_AD, 0.35f},
                          {M_AS, 0.6f}, {P_DRIVE, 0.2f}, {P_VOLUME, 0.92f}, END}},
    /* 21 */ {"Filter Sweep", ENG_MONO, {{M_O2_FREQ, 0.15f}, {M_O3_RANGE, 4}, {M_O3_FREQ, -0.12f}, {M_MIX3, 0.7f},
                             {M_CUTOFF, 200}, {M_EMPH, 0.75f}, {M_CONTOUR, 4.5f}, {M_FA, 2}, {M_FD, 3}, {M_FS, 0.1f},
                             {M_AA, 0.5f}, {M_AS, 1}, {M_DECAY_SW, 1}, {M_AD, 2}, {P_REV_MIX, 0.45f}, {P_DLY_MIX, 0.35f}, {P_VOLUME, 0.96f}, END}},
    /* 22 */ {"Soft Flute", ENG_MONO, {{M_O1_RANGE, 3}, {M_O1_WAVE, 0}, {M_MIX2, 0}, {M_NOISE, 0.15f}, {M_O3_RANGE, 0},
                           {M_O3_WAVE, 0}, {M_O3_FREQ, 2.5f}, {M_MODAMT, 0.12f}, {M_MOD_OSC, 1}, {M_CUTOFF, 1400},
                           {M_EMPH, 0.1f}, {M_CONTOUR, 1}, {M_FA, 0.08f}, {M_FD, 0.3f}, {M_FS, 0.7f}, {M_AA, 0.08f},
                           {M_AS, 0.9f}, {P_REV_MIX, 0.35f}, {P_VOLUME, 1.00f}, END}},
    /* 23 */ {"Vibrato Lead", ENG_MONO, {{M_O1_WAVE, 3}, {M_O2_RANGE, 3}, {M_O2_WAVE, 5}, {M_O2_FREQ, 0.05f}, {M_MIX2, 0.6f},
                             {M_O3_RANGE, 0}, {M_O3_WAVE, 0}, {M_O3_FREQ, 2.9f}, {M_MODAMT, 0.2f}, {M_MOD_OSC, 1},
                             {M_CUTOFF, 1100}, {M_EMPH, 0.6f}, {M_GLIDE_MODE, 1}, {M_GLIDE, 0.06f}, {P_DLY_MIX, 0.3f}, {P_VOLUME, 1.00f}, END}},
    /* 24 */ {"Noise Perc", ENG_MONO, {{M_O1_RANGE, 0}, {M_O1_WAVE, 0}, {M_MIX1, 0.7f}, {M_MIX2, 0}, {M_NOISE, 1},
                           {M_CUTOFF, 2500}, {M_EMPH, 0.7f}, {M_CONTOUR, 2.5f}, {M_FD, 0.12f}, {M_FS, 0}, {M_KEYTRACK, 3},
                           {M_AA, 0.001f}, {M_AD, 0.15f}, {M_AS, 0}, {M_DECAY_SW, 1}, {M_DRIFT, 0}, {P_REV_MIX, 0.15f}, {P_VOLUME, 1.00f}, END}},

    /* ---- Acid Bass ---- */
    /* 25 */ {"Acid Classic", ENG_ACID, {{A_CUTOFF, 300}, {A_RESO, 0.82f}, {A_ENVMOD, 0.6f}, {A_DECAY, 0.5f}, {A_ACCENT, 0.7f},
                             {P_DRIVE, 0.25f}, {P_DLY_MIX, 0.15f}, {P_VOLUME, 0.87f}, END}},
    /* 26 */ {"Acid Square", ENG_ACID, {{A_WAVE, 1}, {A_CUTOFF, 380}, {A_RESO, 0.75f}, {A_ENVMOD, 0.5f}, {A_DECAY, 0.35f},
                            {A_ACCENT, 0.6f}, {P_DRIVE, 0.15f}, {P_DLY_MIX, 0.15f}, {P_VOLUME, 0.81f}, END}},
    /* 27 */ {"Squelch", ENG_ACID, {{A_CUTOFF, 180}, {A_RESO, 0.92f}, {A_ENVMOD, 0.8f}, {A_DECAY, 0.9f}, {A_ACCENT, 0.9f},
                        {P_DRIVE, 0.5f}, {P_DLY_MIX, 0.25f}, {P_DLY_FB, 0.45f}, {P_VOLUME, 0.79f}, END}},
    /* 28 */ {"Deep Acid", ENG_ACID, {{A_TUNE, -12}, {A_CUTOFF, 140}, {A_RESO, 0.6f}, {A_ENVMOD, 0.35f}, {A_DECAY, 0.3f},
                          {A_ACCENT, 0.4f}, {P_DRIVE, 0.1f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.99f}, END}},
    /* 29 */ {"Rubber", ENG_ACID, {{A_WAVE, 1}, {A_CUTOFF, 220}, {A_RESO, 0.85f}, {A_ENVMOD, 0.65f}, {A_DECAY, 0.25f},
                       {A_ACCENT, 0.8f}, {A_SLIDE, 0.1f}, {P_DLY_MIX, 0.1f}, {P_VOLUME, 1.00f}, END}},
    /* 30 */ {"Screamer", ENG_ACID, {{A_CUTOFF, 600}, {A_RESO, 0.95f}, {A_ENVMOD, 0.7f}, {A_DECAY, 1.2f}, {A_ACCENT, 1},
                         {P_DRIVE, 0.8f}, {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.5f}, {P_REV_MIX, 0.15f}, {P_VOLUME, 0.80f}, END}},
    /* 31 */ {"Acid Pluck", ENG_ACID, {{A_TUNE, 12}, {A_CUTOFF, 500}, {A_RESO, 0.5f}, {A_ENVMOD, 0.45f}, {A_DECAY, 0.18f},
                           {A_ACCENT, 0.5f}, {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.4f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 1.00f}, END}},
    /* 32 */ {"Dub Acid", ENG_ACID, {{A_CUTOFF, 250}, {A_RESO, 0.8f}, {A_ENVMOD, 0.5f}, {A_DECAY, 0.6f}, {A_ACCENT, 0.6f},
                         {P_DLY_MIX, 0.45f}, {P_DLY_FB, 0.6f}, {P_DLY_TIME, 0.375f}, {P_REV_MIX, 0.3f}, {P_VOLUME, 1.00f}, END}},

    /* ---- Poly DCO ---- */
    /* 33 */ {"DCO Strings", ENG_DCO, {{J_CUTOFF, 3000}, {J_RESO, 0.05f}, {J_ENV, 0.05f}, {J_A, 0.35f}, {J_D, 1}, {J_S, 0.9f},
                            {J_R, 0.9f}, {J_LFO_RATE, 5}, {J_LFO_DELAY, 0.8f}, {J_LFO_PITCH, 0.15f}, {J_HPF, 1},
                            {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.7f}, {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.78f}, END}},
    /* 34 */ {"PWM Pad", ENG_DCO, {{J_SAW, 0}, {J_PULSE, 1}, {J_PWM_SRC, 1}, {J_PW, 0.75f}, {J_LFO_RATE, 0.5f}, {J_SUB, 0.3f},
                        {J_CUTOFF, 1800}, {J_ENV, 0.1f}, {J_A, 0.5f}, {J_S, 0.9f}, {J_R, 1.2f},
                        {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.7f}, {P_REV_MIX, 0.35f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.36f}, END}},
    /* 35 */ {"Poly Brass", ENG_DCO, {{J_CUTOFF, 450}, {J_ENV, 0.6f}, {J_RESO, 0.15f}, {J_A, 0.05f}, {J_D, 0.6f}, {J_S, 0.6f},
                           {J_R, 0.25f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.4f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.94f}, END}},
    /* 36 */ {"DCO Bass", ENG_DCO, {{J_RANGE, 0}, {J_SUB, 0.8f}, {J_CUTOFF, 350}, {J_ENV, 0.45f}, {J_RESO, 0.25f}, {J_D, 0.3f},
                         {J_S, 0.3f}, {J_R, 0.1f}, {J_KEYTRACK, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.82f}, END}},
    /* 37 */ {"Pulse Keys", ENG_DCO, {{J_SAW, 0}, {J_PULSE, 1}, {J_PWM_SRC, 0}, {J_PW, 0.25f}, {J_HPF, 1}, {J_CUTOFF, 1500},
                           {J_ENV, 0.4f}, {J_RESO, 0.2f}, {J_D, 1}, {J_S, 0.2f}, {J_R, 0.5f},
                           {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.76f}, END}},
    /* 38 */ {"Chorus Lead", ENG_DCO, {{J_PULSE, 1}, {J_PWM_SRC, 2}, {J_PW, 0.6f}, {J_CUTOFF, 2500}, {J_RESO, 0.3f}, {J_ENV, 0.2f},
                            {J_A, 0.01f}, {J_S, 0.8f}, {J_R, 0.3f}, {J_LFO_RATE, 5.5f}, {J_LFO_DELAY, 0.5f},
                            {J_LFO_PITCH, 0.2f}, {P_DLY_MIX, 0.3f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.5f}, {P_VOLUME, 0.64f}, END}},
    /* 39 */ {"Glass Pad", ENG_DCO, {{J_SAW, 0}, {J_PULSE, 1}, {J_PWM_SRC, 0}, {J_PW, 0.9f}, {J_HPF, 2}, {J_CUTOFF, 6000},
                          {J_RESO, 0.3f}, {J_ENV, 0.15f}, {J_A, 1}, {J_D, 2}, {J_S, 0.7f}, {J_R, 2},
                          {P_CHORUS_MODE, 3}, {P_CHORUS_MIX, 0.6f}, {P_REV_MIX, 0.5f}, {P_REV_SIZE, 0.85f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.71f}, END}},
    /* 40 */ {"Gate Organ", ENG_DCO, {{J_PULSE, 1}, {J_SUB, 0.6f}, {J_VCA, 1}, {J_CUTOFF, 4000}, {J_ENV, 0},
                           {P_CHORUS_MODE, 3}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.15f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.61f}, END}},
    /* ---- FM 4-OP ---- */
#define OP(o, k, v) {FM_OP((o) - 1, OP_##k), v}
    /* 41 */ {"E-Piano", ENG_FM, {{FM_ALG, 4}, {FM_VELMOD, 0.7f},
                        OP(1, LVL, 0.85f), OP(1, D, 2.5f), OP(1, S, 0), OP(1, R, 0.5f),
                        OP(2, LVL, 0.45f), OP(2, D, 1.2f), OP(2, S, 0.1f),
                        OP(3, LVL, 0.6f), OP(3, D, 2.0f), OP(3, S, 0), OP(3, R, 0.5f),
                        OP(4, RATIO, 14), OP(4, LVL, 0.3f), OP(4, D, 0.25f), OP(4, S, 0),
                        {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.82f}, END}},
    /* 42 */ {"FM Bass", ENG_FM, {{FM_ALG, 0}, {FM_FB, 0.5f}, {FM_VELMOD, 0.6f},
                        OP(1, RATIO, 0.5f), OP(1, D, 0.4f), OP(1, S, 0.5f), OP(1, R, 0.08f),
                        OP(2, LVL, 0.5f), OP(2, D, 0.2f), OP(2, S, 0.15f), OP(2, R, 0.08f),
                        OP(3, LVL, 0.3f), OP(3, D, 0.3f), OP(3, S, 0.2f),
                        OP(4, LVL, 0.25f), OP(4, D, 0.15f), OP(4, S, 0.1f),
                        {P_DLY_MIX, 0}, {P_VOLUME, 0.79f}, END}},
    /* 43 */ {"Tubular Bell", ENG_FM, {{FM_ALG, 4},
                        OP(1, LVL, 0.75f), OP(1, D, 5), OP(1, S, 0), OP(1, R, 3),
                        OP(2, RATIO, 3.5f), OP(2, LVL, 0.45f), OP(2, D, 4), OP(2, S, 0), OP(2, R, 3),
                        OP(3, RATIO, 2), OP(3, LVL, 0.5f), OP(3, D, 3), OP(3, S, 0), OP(3, R, 2.5f),
                        OP(4, RATIO, 1), OP(4, FINE, 0.41f), OP(4, LVL, 0.35f), OP(4, D, 2.5f), OP(4, S, 0),
                        {P_REV_MIX, 0.35f}, {P_REV_SIZE, 0.8f}, {P_DLY_MIX, 0}, END}},
    /* 44 */ {"Marimba", ENG_FM, {{FM_ALG, 4}, {FM_VELMOD, 0.8f},
                        OP(1, LVL, 0.85f), OP(1, D, 0.6f), OP(1, S, 0), OP(1, R, 0.3f),
                        OP(2, RATIO, 4), OP(2, LVL, 0.35f), OP(2, D, 0.08f), OP(2, S, 0),
                        OP(3, RATIO, 3), OP(3, LVL, 0.3f), OP(3, D, 0.35f), OP(3, S, 0), OP(3, R, 0.2f),
                        OP(4, RATIO, 10), OP(4, LVL, 0.2f), OP(4, D, 0.05f), OP(4, S, 0),
                        {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.77f}, END}},
    /* 45 */ {"FM Brass", ENG_FM, {{FM_ALG, 4}, {FM_FB, 0.2f}, {FM_LFO_PITCH, 0.15f},
                        OP(1, A, 0.05f), OP(1, S, 0.9f), OP(1, R, 0.25f),
                        OP(2, LVL, 0.5f), OP(2, A, 0.09f), OP(2, D, 0.5f), OP(2, S, 0.6f), OP(2, R, 0.25f),
                        OP(3, LVL, 0.7f), OP(3, FINE, 0.01f), OP(3, A, 0.05f), OP(3, S, 0.9f), OP(3, R, 0.25f),
                        OP(4, LVL, 0.45f), OP(4, FINE, 0.01f), OP(4, A, 0.1f), OP(4, D, 0.6f), OP(4, S, 0.55f), OP(4, R, 0.25f),
                        {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.4f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.80f}, END}},
    /* 46 */ {"Glass Pad", ENG_FM, {{FM_ALG, 5}, {FM_LFO_PITCH, 0.1f}, {FM_LFO_RATE, 4.5f},
                        OP(1, A, 0.8f), OP(1, S, 0.9f), OP(1, R, 2), OP(1, LVL, 0.7f),
                        OP(2, RATIO, 2), OP(2, FINE, 0.01f), OP(2, LVL, 0.45f), OP(2, A, 1), OP(2, S, 0.8f), OP(2, R, 2),
                        OP(3, RATIO, 3), OP(3, LVL, 0.3f), OP(3, A, 1.2f), OP(3, S, 0.7f), OP(3, R, 2),
                        OP(4, RATIO, 7), OP(4, LVL, 0.22f), OP(4, A, 1.5f), OP(4, D, 3), OP(4, S, 0.4f), OP(4, R, 2),
                        {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.6f}, {P_REV_MIX, 0.4f}, {P_REV_SIZE, 0.8f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.78f}, END}},
    /* 47 */ {"Clavi", ENG_FM, {{FM_ALG, 0}, {FM_FB, 0.35f}, {FM_VELMOD, 0.8f},
                        OP(1, D, 0.7f), OP(1, S, 0.1f), OP(1, R, 0.06f),
                        OP(2, RATIO, 3), OP(2, LVL, 0.5f), OP(2, D, 0.2f), OP(2, S, 0.1f), OP(2, R, 0.06f),
                        OP(3, RATIO, 1), OP(3, LVL, 0.35f), OP(3, D, 0.3f), OP(3, S, 0.2f),
                        OP(4, RATIO, 5), OP(4, LVL, 0.2f), OP(4, D, 0.1f), OP(4, S, 0),
                        {P_DLY_MIX, 0}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.3f}, {P_VOLUME, 0.76f}, END}},
    /* 48 */ {"Metal Lead", ENG_FM, {{FM_ALG, 0}, {FM_FB, 0.6f}, {FM_LFO_PITCH, 0.2f},
                        OP(1, S, 0.9f), OP(1, R, 0.2f),
                        OP(2, RATIO, 2), OP(2, LVL, 0.45f), OP(2, S, 0.7f),
                        OP(3, LVL, 0.35f), OP(3, S, 0.6f),
                        OP(4, LVL, 0.3f), OP(4, S, 0.6f),
                        {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.4f}, {P_REV_MIX, 0.15f}, {P_VOLUME, 0.60f}, END}},
#undef OP

    /* ---- Drums ---- */
    /* 49 */ {"Kit 909", ENG_DRUM, {{D_KICK_TUNE, 55}, {D_KICK_PUNCH, 0.65f}, {D_KICK_CLICK, 0.45f}, {D_KICK_DECAY, 0.4f},
                        {D_SN_TUNE, 1}, {D_SN_SNAPPY, 0.7f}, {D_HH_TONE, 8500}, {P_DLY_MIX, 0}, {P_REV_MIX, 0.08f}, {P_VOLUME, 1.00f}, END}},
    /* 50 */ {"Kit 808", ENG_DRUM, {{D_KICK_TUNE, 46}, {D_KICK_PUNCH, 0.3f}, {D_KICK_CLICK, 0.1f}, {D_KICK_DECAY, 1.1f},
                        {D_SN_TUNE, -2}, {D_SN_SNAPPY, 0.45f}, {D_SN_NDECAY, 0.18f}, {D_HH_TONE, 6000}, {D_CH_DECAY, 0.04f},
                        {D_OH_DECAY, 0.6f}, {D_CB_LVL, 0.7f}, {P_DLY_MIX, 0}, {P_REV_MIX, 0.1f}, {P_VOLUME, 0.96f}, END}},
    /* 51 */ {"Tight Kit", ENG_DRUM, {{D_KICK_TUNE, 60}, {D_KICK_DECAY, 0.22f}, {D_KICK_PUNCH, 0.7f}, {D_KICK_CLICK, 0.6f},
                        {D_SN_DECAY, 0.1f}, {D_SN_NDECAY, 0.12f}, {D_SN_SNAPPY, 0.8f}, {D_CP_DECAY, 0.18f},
                        {D_CH_DECAY, 0.03f}, {D_OH_DECAY, 0.25f}, {D_HH_TONE, 9500}, {P_DLY_MIX, 0}, {P_REV_MIX, 0}, {P_VOLUME, 1.00f}, END}},
    /* 52 */ {"Lo-Fi Kit", ENG_DRUM, {{D_KICK_TUNE, 50}, {D_KICK_DECAY, 0.5f}, {D_SN_TUNE, -4}, {D_SN_SNAPPY, 0.5f},
                        {D_HH_TUNE, -5}, {D_HH_TONE, 4200}, {D_TOM_TUNE, -3}, {D_CB_TUNE, -3}, {P_DRIVE, 0.45f},
                        {P_DLY_MIX, 0.12f}, {P_DLY_TIME, 0.36f}, {P_REV_MIX, 0.18f}, {P_REV_DAMP, 0.8f}, {P_VOLUME, 1.00f}, END}},

    /* ---- String Machine ---- */
    /* 53 */ {"Ensemble Strings", ENG_STR, {{P_REV_MIX, 0.25f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.95f}, END}},
    /* 54 */ {"Phaser Strings", ENG_STR, {{ST_PHASER, 1}, {ST_PH_RATE, 0.18f}, {ST_PH_FB, 0.6f}, {ST_ATTACK, 0.4f},
                        {ST_RELEASE, 1.6f}, {ST_TONE, 4500}, {P_REV_MIX, 0.35f}, {P_REV_SIZE, 0.8f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 1.00f}, END}},
    /* 55 */ {"Cello Ensemble", ENG_STR, {{ST_16, 1}, {ST_8, 0.5f}, {ST_4, 0}, {ST_TONE, 1800}, {ST_ATTACK, 0.35f},
                        {ST_VIBRATO, 0.25f}, {P_REV_MIX, 0.25f}, {P_DLY_MIX, 0}, {P_VOLUME, 1.00f}, END}},
    /* 56 */ {"Brass Ensemble", ENG_STR, {{ST_WAVE, 1}, {ST_16, 0.4f}, {ST_8, 0.9f}, {ST_4, 0.2f}, {ST_TONE, 2600},
                        {ST_ATTACK, 0.08f}, {ST_RELEASE, 0.5f}, {ST_ENSEMBLE, 0.5f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.90f}, END}},
    /* ================= Ergänzungen: je Engine 16 Werksklänge ================= */
    /* ---- Mono 3-OSC 9-16 ---- */
    {"Deep Sub Mono", ENG_MONO, {{M_O1_RANGE, 0}, {M_O1_WAVE, 0}, {M_O2_RANGE, 1}, {M_O2_WAVE, 3}, {M_MIX2, 0.5f}, {M_CUTOFF, 180},
                     {M_EMPH, 0.2f}, {M_CONTOUR, 1.5f}, {M_FS, 0.1f}, {M_FD, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 1.00f}, END}},
    {"Squelch Lead", ENG_MONO, {{M_O2_WAVE, 4}, {M_O2_FREQ, 7}, {M_CUTOFF, 600}, {M_EMPH, 0.8f}, {M_CONTOUR, 3.5f}, {M_FD, 0.35f},
                     {M_FS, 0.25f}, {M_GLIDE_MODE, 2}, {M_GLIDE, 0.05f}, {P_DRIVE, 0.3f}, {P_DLY_MIX, 0.3f}, {P_VOLUME, 0.89f}, END}},
    {"Hollow Square", ENG_MONO, {{M_O1_WAVE, 3}, {M_O2_WAVE, 3}, {M_O2_RANGE, 3}, {M_MIX2, 0.4f}, {M_CUTOFF, 2200}, {M_EMPH, 0.3f},
                     {M_CONTOUR, 0.5f}, {M_AA, 0.02f}, {P_REV_MIX, 0.25f}, {P_VOLUME, 1.00f}, END}},
    {"Glide Lead", ENG_MONO, {{M_O2_FREQ, 0.15f}, {M_O3_RANGE, 2}, {M_O3_FREQ, -0.12f}, {M_MIX3, 0.6f}, {M_CUTOFF, 1300},
                     {M_EMPH, 0.45f}, {M_GLIDE_MODE, 1}, {M_GLIDE, 0.2f}, {M_MOD_OSC, 1}, {M_O3_WAVE, 0}, {P_DLY_MIX, 0.3f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 1.00f}, END}},
    {"Wah Bass", ENG_MONO, {{M_O1_RANGE, 1}, {M_O2_RANGE, 1}, {M_O2_WAVE, 3}, {M_CUTOFF, 150}, {M_EMPH, 0.7f}, {M_CONTOUR, 4},
                     {M_FA, 0.04f}, {M_FD, 0.25f}, {M_FS, 0}, {M_AS, 0.7f}, {P_DLY_MIX, 0}, {P_VOLUME, 1.00f}, END}},
    {"Bell Mono", ENG_MONO, {{M_O1_WAVE, 0}, {M_O2_WAVE, 0}, {M_O2_RANGE, 4}, {M_O2_FREQ, 3.9f}, {M_MIX2, 0.7f}, {M_CUTOFF, 4000},
                     {M_CONTOUR, 0}, {M_AD, 1.6f}, {M_AS, 0}, {M_DECAY_SW, 1}, {P_REV_MIX, 0.35f}, {P_DLY_MIX, 0.25f}, {P_VOLUME, 1.00f}, END}},
    {"Sweep FX", ENG_MONO, {{M_O3_RANGE, 0}, {M_O3_FREQ, -4}, {M_O3_WAVE, 0}, {M_MODAMT, 0.8f}, {M_MOD_FLT, 1}, {M_CUTOFF, 500},
                     {M_EMPH, 0.85f}, {M_AS, 1}, {M_DECAY_SW, 1}, {M_AD, 1.5f}, {P_DLY_MIX, 0.4f}, {P_REV_MIX, 0.3f}, {P_VOLUME, 0.97f}, END}},
    {"Brass Swell", ENG_MONO, {{M_O2_FREQ, 0.12f}, {M_CUTOFF, 300}, {M_CONTOUR, 3}, {M_FA, 0.6f}, {M_FD, 1}, {M_FS, 0.7f},
                     {M_AA, 0.3f}, {M_AS, 1}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.4f}, {P_REV_MIX, 0.25f}, {P_VOLUME, 1.00f}, END}},

    /* ---- Acid Bass 9-16 ---- */
    {"Acid Lead", ENG_ACID, {{A_WAVE, 1}, {A_TUNE, 12}, {A_CUTOFF, 700}, {A_RESO, 0.8f}, {A_ENVMOD, 0.5f}, {A_DECAY, 0.6f},
                     {P_DRIVE, 0.5f}, {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.45f}, {P_VOLUME, 0.75f}, END}},
    {"Liquid", ENG_ACID, {{A_CUTOFF, 350}, {A_RESO, 0.65f}, {A_ENVMOD, 0.35f}, {A_DECAY, 1.4f}, {A_SLIDE, 0.15f},
                     {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.5f}, {P_DLY_MIX, 0.3f}, {P_VOLUME, 1.00f}, END}},
    {"Hard Acid", ENG_ACID, {{A_CUTOFF, 220}, {A_RESO, 0.93f}, {A_ENVMOD, 0.9f}, {A_DECAY, 0.3f}, {A_ACCENT, 1},
                     {P_DRIVE, 0.9f}, {P_VOLUME, 0.82f}, {P_DLY_MIX, 0.1f}, END}},
    {"Soft Acid", ENG_ACID, {{A_WAVE, 1}, {A_CUTOFF, 260}, {A_RESO, 0.55f}, {A_ENVMOD, 0.4f}, {A_DECAY, 0.5f}, {A_ACCENT, 0.4f},
                     {P_DLY_MIX, 0.2f}, {P_REV_MIX, 0.15f}, {P_VOLUME, 1.00f}, END}},
    {"Acid Sub", ENG_ACID, {{A_TUNE, -12}, {A_WAVE, 1}, {A_CUTOFF, 120}, {A_RESO, 0.5f}, {A_ENVMOD, 0.3f}, {A_DECAY, 0.4f},
                     {P_DLY_MIX, 0}, {P_VOLUME, 1.00f}, END}},
    {"Acid Wobble", ENG_ACID, {{A_CUTOFF, 300}, {A_RESO, 0.88f}, {A_ENVMOD, 0.7f}, {A_DECAY, 2.2f}, {A_SLIDE, 0.25f},
                     {P_DRIVE, 0.35f}, {P_DLY_MIX, 0.25f}, {P_VOLUME, 0.83f}, END}},
    {"Acid Pad", ENG_ACID, {{A_CUTOFF, 900}, {A_RESO, 0.6f}, {A_ENVMOD, 0.2f}, {A_DECAY, 2.5f}, {P_CHORUS_MODE, 3},
                     {P_CHORUS_MIX, 0.6f}, {P_REV_MIX, 0.45f}, {P_DLY_MIX, 0.3f}, {P_VOLUME, 1.00f}, END}},
    {"Vintage Acid", ENG_ACID, {{A_CUTOFF, 280}, {A_RESO, 0.78f}, {A_ENVMOD, 0.55f}, {A_DECAY, 0.45f}, {A_ACCENT, 0.75f},
                     {P_DRIVE, 0.15f}, {P_DLY_MIX, 0.15f}, {P_REV_MIX, 0.1f}, {P_REV_DAMP, 0.8f}, {P_VOLUME, 0.94f}, END}},

    /* ---- Poly DCO 9-16 ---- */
    {"Soft Pad", ENG_DCO, {{J_PULSE, 1}, {J_PWM_SRC, 1}, {J_PW, 0.5f}, {J_LFO_RATE, 0.4f}, {J_CUTOFF, 1200}, {J_ENV, 0.05f},
                     {J_A, 1.2f}, {J_S, 1}, {J_R, 2}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.8f}, {P_REV_MIX, 0.4f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.67f}, END}},
    {"Bright Saw", ENG_DCO, {{J_CUTOFF, 6000}, {J_RESO, 0.1f}, {J_ENV, 0.1f}, {J_S, 0.9f}, {J_R, 0.4f}, {J_HPF, 1},
                     {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.6f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.71f}, END}},
    {"Pulse Bass", ENG_DCO, {{J_SAW, 0}, {J_PULSE, 1}, {J_PWM_SRC, 0}, {J_PW, 0.3f}, {J_RANGE, 0}, {J_SUB, 0.6f}, {J_CUTOFF, 400},
                     {J_ENV, 0.5f}, {J_D, 0.25f}, {J_S, 0.4f}, {J_R, 0.1f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.69f}, END}},
    {"Arp Pluck", ENG_DCO, {{J_PULSE, 1}, {J_CUTOFF, 600}, {J_RESO, 0.3f}, {J_ENV, 0.6f}, {J_D, 0.3f}, {J_S, 0}, {J_R, 0.3f},
                     {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.5f}, {P_DLY_MIX, 0.35f}, {P_DLY_TIME, 0.375f}, {P_VOLUME, 0.94f}, END}},
    {"Choir Pad", ENG_DCO, {{J_SAW, 0}, {J_PULSE, 1}, {J_PWM_SRC, 1}, {J_PW, 0.85f}, {J_LFO_RATE, 0.25f}, {J_HPF, 2},
                     {J_CUTOFF, 2200}, {J_RESO, 0.35f}, {J_A, 0.8f}, {J_S, 1}, {J_R, 1.8f}, {P_CHORUS_MODE, 3},
                     {P_CHORUS_MIX, 0.7f}, {P_REV_MIX, 0.5f}, {P_REV_SIZE, 0.85f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.72f}, END}},
    {"Inverse Sweep", ENG_DCO, {{J_CUTOFF, 5000}, {J_ENV, 0.6f}, {J_ENV_POL, 1}, {J_A, 0.01f}, {J_D, 2.5f}, {J_S, 0.2f},
                     {J_R, 1}, {J_RESO, 0.4f}, {P_CHORUS_MODE, 1}, {P_REV_MIX, 0.3f}, {P_VOLUME, 1.00f}, END}},
    {"DCO Bell", ENG_DCO, {{J_SAW, 0}, {J_PULSE, 1}, {J_PW, 0.8f}, {J_PWM_SRC, 0}, {J_HPF, 3}, {J_CUTOFF, 3000}, {J_RESO, 0.6f},
                     {J_ENV, 0.3f}, {J_D, 1.5f}, {J_S, 0}, {J_R, 1.2f}, {P_CHORUS_MODE, 2}, {P_REV_MIX, 0.35f}, {P_VOLUME, 0.95f}, END}},
    {"DCO Stab", ENG_DCO, {{J_SUB, 0.4f}, {J_CUTOFF, 900}, {J_ENV, 0.5f}, {J_RESO, 0.2f}, {J_D, 0.2f}, {J_S, 0}, {J_R, 0.15f},
                     {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.5f}, {P_DLY_MIX, 0.2f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 1.00f}, END}},

    /* ---- FM 4-OP 9-16 ---- */
#define OP(o, k, v) {FM_OP((o) - 1, OP_##k), v}
    {"Steel Drum", ENG_FM, {{FM_ALG, 4}, OP(1, D, 0.9f), OP(1, S, 0), OP(1, R, 0.5f), OP(2, RATIO, 2), OP(2, FINE, 0.3f),
                     OP(2, LVL, 0.4f), OP(2, D, 0.5f), OP(2, S, 0), OP(3, RATIO, 1), OP(3, LVL, 0.5f), OP(3, D, 0.6f), OP(3, S, 0),
                     OP(4, RATIO, 3), OP(4, FINE, 0.5f), OP(4, LVL, 0.25f), OP(4, D, 0.3f), OP(4, S, 0), {P_REV_MIX, 0.25f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.78f}, END}},
    {"FM Harp", ENG_FM, {{FM_ALG, 4}, OP(1, D, 2.5f), OP(1, S, 0), OP(1, R, 1.5f), OP(2, RATIO, 2), OP(2, LVL, 0.3f),
                     OP(2, D, 0.6f), OP(2, S, 0), OP(3, RATIO, 1), OP(3, LVL, 0.4f), OP(3, D, 2), OP(3, S, 0), OP(4, RATIO, 5),
                     OP(4, LVL, 0.15f), OP(4, D, 0.2f), OP(4, S, 0), {P_REV_MIX, 0.35f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.71f}, END}},
    {"FM Organ", ENG_FM, {{FM_ALG, 7}, OP(1, S, 1), OP(1, R, 0.05f), OP(1, LVL, 0.7f), OP(2, RATIO, 2), OP(2, LVL, 0.6f), OP(2, S, 1),
                     OP(2, R, 0.05f), OP(3, RATIO, 3), OP(3, LVL, 0.45f), OP(3, S, 1), OP(3, R, 0.05f), OP(4, RATIO, 4), OP(4, LVL, 0.35f),
                     OP(4, S, 1), OP(4, R, 0.05f), {FM_LFO_PITCH, 0.12f}, {P_CHORUS_MODE, 3}, {P_DLY_MIX, 0}, {P_VOLUME, 0.68f}, END}},
    {"Flute FM", ENG_FM, {{FM_ALG, 0}, {FM_FB, 0.15f}, {FM_LFO_PITCH, 0.15f}, {FM_LFO_RATE, 5}, OP(1, A, 0.06f), OP(1, S, 0.9f),
                     OP(1, R, 0.15f), OP(2, LVL, 0.2f), OP(2, A, 0.05f), OP(2, S, 0.6f), OP(3, LVL, 0.1f), OP(4, LVL, 0.15f),
                     {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0}, END}},
    {"Kalimba", ENG_FM, {{FM_ALG, 4}, OP(1, D, 0.8f), OP(1, S, 0), OP(1, R, 0.4f), OP(2, RATIO, 6), OP(2, LVL, 0.3f), OP(2, D, 0.06f),
                     OP(2, S, 0), OP(3, RATIO, 2), OP(3, LVL, 0.3f), OP(3, D, 0.3f), OP(3, S, 0), OP(4, RATIO, 8), OP(4, LVL, 0.2f),
                     OP(4, D, 0.04f), OP(4, S, 0), {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.76f}, END}},
    {"Slap Bass", ENG_FM, {{FM_ALG, 2}, {FM_FB, 0.3f}, {FM_VELMOD, 0.9f}, OP(1, D, 0.6f), OP(1, S, 0.2f), OP(1, R, 0.08f),
                     OP(2, RATIO, 1), OP(2, LVL, 0.45f), OP(2, D, 0.15f), OP(2, S, 0), OP(3, RATIO, 3), OP(3, LVL, 0.3f), OP(3, D, 0.1f),
                     OP(3, S, 0), OP(4, RATIO, 7), OP(4, LVL, 0.25f), OP(4, D, 0.04f), OP(4, S, 0), {P_DLY_MIX, 0}, {P_VOLUME, 0.77f}, END}},
    {"Bell Pad", ENG_FM, {{FM_ALG, 4}, OP(1, A, 0.5f), OP(1, S, 0.8f), OP(1, R, 2.5f), OP(2, RATIO, 3.5f), OP(2, LVL, 0.3f), OP(2, A, 0.4f),
                     OP(2, D, 3), OP(2, S, 0.2f), OP(2, R, 2.5f), OP(3, RATIO, 2), OP(3, LVL, 0.5f), OP(3, A, 0.8f), OP(3, S, 0.8f), OP(3, R, 2.5f),
                     OP(4, RATIO, 1), OP(4, FINE, 0.41f), OP(4, LVL, 0.25f), OP(4, A, 1), OP(4, S, 0.5f), OP(4, R, 2.5f),
                     {P_CHORUS_MODE, 2}, {P_REV_MIX, 0.45f}, {P_REV_SIZE, 0.85f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.62f}, END}},
    {"Sitar FM", ENG_FM, {{FM_ALG, 0}, {FM_FB, 0.85f}, OP(1, D, 2), OP(1, S, 0.1f), OP(1, R, 0.8f), OP(2, RATIO, 1), OP(2, LVL, 0.4f),
                     OP(2, D, 1.5f), OP(2, S, 0.2f), OP(3, RATIO, 2), OP(3, LVL, 0.3f), OP(3, D, 1), OP(3, S, 0.2f), OP(4, LVL, 0.35f),
                     OP(4, D, 1.2f), OP(4, S, 0.3f), {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0.25f}, {P_VOLUME, 0.72f}, END}},
#undef OP

    /* ---- Drums 5-16 ---- */
    {"Big Room", ENG_DRUM, {{D_KICK_TUNE, 48}, {D_KICK_DECAY, 0.7f}, {D_KICK_PUNCH, 0.8f}, {D_KICK_CLICK, 0.5f}, {D_CP_DECAY, 0.5f},
                     {D_CP_TONE, 1500}, {P_REV_MIX, 0.3f}, {P_REV_SIZE, 0.9f}, {P_DLY_MIX, 0}, {P_DRIVE, 0.2f}, {P_VOLUME, 0.81f}, END}},
    {"Minimal", ENG_DRUM, {{D_KICK_TUNE, 58}, {D_KICK_DECAY, 0.3f}, {D_KICK_CLICK, 0.2f}, {D_SN_SNAPPY, 0.3f}, {D_SN_TUNE, 3},
                     {D_CH_DECAY, 0.025f}, {D_HH_TONE, 10000}, {D_RIM_LVL, 0.8f}, {P_DLY_MIX, 0.15f}, {P_DLY_TIME, 0.375f}, {P_REV_MIX, 0.05f}, {P_VOLUME, 1.00f}, END}},
    {"Industrial", ENG_DRUM, {{D_KICK_TUNE, 45}, {D_KICK_PUNCH, 0.9f}, {D_KICK_CLICK, 0.8f}, {D_SN_SNAPPY, 0.9f}, {D_SN_NDECAY, 0.35f},
                     {D_HH_TUNE, 6}, {D_CB_TUNE, 5}, {P_DRIVE, 0.75f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.92f}, END}},
    {"Deep House", ENG_DRUM, {{D_KICK_TUNE, 50}, {D_KICK_DECAY, 0.55f}, {D_KICK_PUNCH, 0.4f}, {D_CP_TONE, 1000}, {D_CP_DECAY, 0.4f},
                     {D_HH_TONE, 6500}, {D_OH_DECAY, 0.35f}, {P_REV_MIX, 0.18f}, {P_DLY_MIX, 0.08f}, {P_VOLUME, 1.00f}, END}},
    {"Electro Punch", ENG_DRUM, {{D_KICK_TUNE, 60}, {D_KICK_DECAY, 0.35f}, {D_KICK_PUNCH, 0.95f}, {D_KICK_CLICK, 0.7f}, {D_SN_TUNE, 4},
                     {D_SN_SNAPPY, 0.75f}, {D_SN_DECAY, 0.08f}, {D_CB_LVL, 0.75f}, {P_DLY_MIX, 0}, {P_REV_MIX, 0.05f}, {P_VOLUME, 0.99f}, END}},
    {"Trap", ENG_DRUM, {{D_KICK_TUNE, 42}, {D_KICK_DECAY, 1.5f}, {D_KICK_PUNCH, 0.25f}, {D_KICK_CLICK, 0.15f}, {D_SN_TUNE, -1},
                     {D_CP_DECAY, 0.25f}, {D_HH_TONE, 9000}, {D_CH_DECAY, 0.03f}, {D_HH_TUNE, 3}, {P_REV_MIX, 0.12f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.80f}, END}},
    {"Disco", ENG_DRUM, {{D_KICK_TUNE, 56}, {D_KICK_DECAY, 0.3f}, {D_SN_TUNE, 2}, {D_SN_DECAY, 0.2f}, {D_OH_DECAY, 0.3f},
                     {D_TOM_TUNE, 4}, {D_TOM_DECAY, 0.6f}, {P_REV_MIX, 0.15f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.94f}, END}},
    {"Breakbeat", ENG_DRUM, {{D_KICK_TUNE, 62}, {D_KICK_DECAY, 0.25f}, {D_KICK_CLICK, 0.6f}, {D_SN_TUNE, 5}, {D_SN_SNAPPY, 0.8f},
                     {D_SN_NDECAY, 0.15f}, {D_HH_TONE, 8000}, {P_DRIVE, 0.3f}, {P_REV_MIX, 0.1f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.91f}, END}},
    {"Dub Kit", ENG_DRUM, {{D_KICK_TUNE, 47}, {D_KICK_DECAY, 0.6f}, {D_SN_TUNE, -3}, {D_RIM_LVL, 0.8f}, {D_HH_TONE, 5000},
                     {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.6f}, {P_DLY_TIME, 0.375f}, {P_REV_MIX, 0.3f}, {P_REV_DAMP, 0.7f}, {P_VOLUME, 0.97f}, END}},
    {"Metallic", ENG_DRUM, {{D_HH_TUNE, 9}, {D_HH_TONE, 11000}, {D_CY_DECAY, 2.5f}, {D_CB_TUNE, 7}, {D_SN_TUNE, 7}, {D_TOM_TUNE, 9},
                     {D_KICK_TUNE, 70}, {D_KICK_DECAY, 0.2f}, {P_CHORUS_MODE, 3}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 1.00f}, END}},
    {"Soft Kit", ENG_DRUM, {{D_KICK_PUNCH, 0.2f}, {D_KICK_CLICK, 0}, {D_KICK_DECAY, 0.35f}, {D_SN_SNAPPY, 0.35f}, {D_SN_LVL, 0.6f},
                     {D_HH_TONE, 5000}, {D_HH_LVL, 0.4f}, {D_CY_LVL, 0.3f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.91f}, END}},
    {"Hall Kit", ENG_DRUM, {{D_KICK_TUNE, 52}, {D_SN_DECAY, 0.25f}, {D_SN_NDECAY, 0.4f}, {D_TOM_DECAY, 0.9f}, {D_CY_DECAY, 3.5f},
                     {P_REV_MIX, 0.55f}, {P_REV_SIZE, 0.92f}, {P_REV_DAMP, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.69f}, END}},

    /* ---- String Machine 5-16 ---- */
    {"Orchestra", ENG_STR, {{ST_16, 0.8f}, {ST_8, 0.9f}, {ST_4, 0.5f}, {ST_TONE, 5000}, {ST_ATTACK, 0.3f}, {ST_RELEASE, 1.5f},
                     {P_REV_MIX, 0.35f}, {P_REV_SIZE, 0.85f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.81f}, END}},
    {"Violins", ENG_STR, {{ST_16, 0}, {ST_8, 0.9f}, {ST_4, 0.5f}, {ST_TONE, 6000}, {ST_VIBRATO, 0.3f}, {ST_ATTACK, 0.2f},
                     {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.93f}, END}},
    {"Dark Strings", ENG_STR, {{ST_16, 1}, {ST_8, 0.6f}, {ST_4, 0}, {ST_TONE, 1100}, {ST_ATTACK, 0.6f}, {ST_RELEASE, 2.5f},
                     {P_REV_MIX, 0.4f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.90f}, END}},
    {"Slow Strings", ENG_STR, {{ST_ATTACK, 2.2f}, {ST_RELEASE, 3.5f}, {ST_TONE, 3000}, {P_REV_MIX, 0.45f}, {P_REV_SIZE, 0.9f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.97f}, END}},
    {"Fast Strings", ENG_STR, {{ST_ATTACK, 0.02f}, {ST_RELEASE, 0.3f}, {ST_TONE, 5500}, {ST_ENSEMBLE, 1}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0.15f}, {P_VOLUME, 1.00f}, END}},
    {"Brass Section", ENG_STR, {{ST_WAVE, 1}, {ST_16, 0.6f}, {ST_8, 1}, {ST_4, 0.4f}, {ST_TONE, 3500}, {ST_ATTACK, 0.05f},
                     {ST_RELEASE, 0.35f}, {ST_ENSEMBLE, 0.35f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.80f}, END}},
    {"Phaser Brass", ENG_STR, {{ST_WAVE, 1}, {ST_8, 1}, {ST_4, 0.3f}, {ST_TONE, 3000}, {ST_ATTACK, 0.1f}, {ST_PHASER, 1},
                     {ST_PH_RATE, 0.3f}, {ST_PH_FB, 0.7f}, {P_REV_MIX, 0.25f}, {P_DLY_MIX, 0}, {P_VOLUME, 1.00f}, END}},
    {"Vibrato Strings", ENG_STR, {{ST_VIBRATO, 0.6f}, {ST_ENSEMBLE, 0.5f}, {ST_TONE, 4000}, {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.92f}, END}},
    {"Lo-Fi Strings", ENG_STR, {{ST_TONE, 1800}, {ST_ENSEMBLE, 1}, {P_DRIVE, 0.4f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.6f},
                     {P_REV_MIX, 0.25f}, {P_REV_DAMP, 0.85f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.99f}, END}},
    {"Ensemble Pad", ENG_STR, {{ST_16, 0.7f}, {ST_8, 0.7f}, {ST_4, 0.7f}, {ST_TONE, 2600}, {ST_ATTACK, 1.2f}, {ST_RELEASE, 2.5f},
                     {ST_ENSEMBLE, 1}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.45f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.88f}, END}},
    {"Space Strings", ENG_STR, {{ST_PHASER, 0.7f}, {ST_PH_RATE, 0.1f}, {ST_ATTACK, 0.8f}, {ST_RELEASE, 3}, {P_DLY_MIX, 0.4f},
                     {P_DLY_FB, 0.6f}, {P_DLY_TIME, 0.5f}, {P_REV_MIX, 0.55f}, {P_REV_SIZE, 0.95f}, {P_VOLUME, 0.85f}, END}},
    {"Octave Strings", ENG_STR, {{ST_16, 0.9f}, {ST_8, 0}, {ST_4, 0.9f}, {ST_TONE, 4500}, {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.95f}, END}},

    /* ---- Wavetable 1-16 ---- */
    {"WT Init", ENG_WT, {{P_VOLUME, 0.56f}, END}},
    {"Analog Sweep", ENG_WT, {{WT_POS, 0}, {WT_ENV_POS, 1}, {WT_MA, 0.8f}, {WT_MD, 2.5f}, {WT_MS, 0.5f}, {WT_CUTOFF, 3000},
                     {WT_AA, 0.2f}, {WT_AR, 1}, {P_CHORUS_MODE, 1}, {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.66f}, END}},
    {"Formant Pad", ENG_WT, {{WT_TABLE, 1}, {WT_POS, 0.3f}, {WT_ENV_POS, 0}, {WT_LFO_POS, 0.6f}, {WT_LFO_RATE, 0.2f}, {WT_AA, 0.8f},
                     {WT_AR, 2}, {WT_AS, 1}, {P_CHORUS_MODE, 2}, {P_REV_MIX, 0.45f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.64f}, END}},
    {"Vocal Lead", ENG_WT, {{WT_TABLE, 1}, {WT_POS, 0.2f}, {WT_ENV_POS, 0.6f}, {WT_MA, 0.3f}, {WT_MD, 0.8f}, {WT_MS, 0.4f},
                     {WT_DETUNE, 6}, {P_DLY_MIX, 0.3f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 0.76f}, END}},
    {"Glass Bells", ENG_WT, {{WT_TABLE, 2}, {WT_POS, 0.7f}, {WT_ENV_POS, -0.5f}, {WT_MA, 0.001f}, {WT_MD, 1.5f}, {WT_MS, 0},
                     {WT_AD, 2.5f}, {WT_AS, 0}, {WT_AR, 2}, {WT_DETUNE, 0}, {P_REV_MIX, 0.4f}, {P_DLY_MIX, 0.25f}, {P_VOLUME, 0.52f}, END}},
    {"Digital Pluck", ENG_WT, {{WT_TABLE, 3}, {WT_POS, 0.1f}, {WT_ENV_POS, 0.7f}, {WT_MA, 0.001f}, {WT_MD, 0.25f}, {WT_MS, 0},
                     {WT_AD, 0.5f}, {WT_AS, 0}, {WT_AR, 0.3f}, {WT_DETUNE, 0}, {P_DLY_MIX, 0.3f}, {P_VOLUME, 0.83f}, END}},
    {"Digital Pad", ENG_WT, {{WT_TABLE, 3}, {WT_POS, 0.5f}, {WT_LFO_POS, 0.4f}, {WT_LFO_RATE, 0.15f}, {WT_CUTOFF, 4000},
                     {WT_AA, 1}, {WT_AS, 1}, {WT_AR, 2.5f}, {P_CHORUS_MODE, 1}, {P_REV_MIX, 0.45f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.75f}, END}},
    {"Formant Bass", ENG_WT, {{WT_TABLE, 1}, {WT_POS, 0}, {WT_ENV_POS, 0.5f}, {WT_MD, 0.3f}, {WT_MS, 0}, {WT_SUB, 0.6f},
                     {WT_CUTOFF, 1200}, {WT_FLT_ENV, 2}, {WT_DETUNE, 0}, {P_DLY_MIX, 0}, {P_VOLUME, 0.60f}, END}},
    {"Glass Pad", ENG_WT, {{WT_TABLE, 2}, {WT_POS, 0.4f}, {WT_LFO_POS, 0.5f}, {WT_LFO_RATE, 0.3f}, {WT_AA, 1.5f}, {WT_AS, 1},
                     {WT_AR, 3}, {P_CHORUS_MODE, 2}, {P_REV_MIX, 0.5f}, {P_REV_SIZE, 0.9f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.51f}, END}},
    {"Analog Bass", ENG_WT, {{WT_POS, 0.05f}, {WT_ENV_POS, 0.3f}, {WT_MD, 0.25f}, {WT_MS, 0}, {WT_SUB, 0.5f}, {WT_CUTOFF, 500},
                     {WT_RESO, 0.4f}, {WT_FLT_ENV, 2.5f}, {WT_DETUNE, 4}, {P_DLY_MIX, 0}, {P_VOLUME, 0.58f}, END}},
    {"Wavesweep Lead", ENG_WT, {{WT_TABLE, 0}, {WT_LFO_POS, 0.8f}, {WT_LFO_RATE, 3}, {WT_POS, 0.5f}, {WT_ENV_POS, 0},
                     {P_DLY_MIX, 0.3f}, {P_REV_MIX, 0.15f}, {P_VOLUME, 0.58f}, END}},
    {"Digital Arp", ENG_WT, {{WT_TABLE, 3}, {WT_POS, 0.8f}, {WT_ENV_POS, -0.6f}, {WT_MD, 0.15f}, {WT_MS, 0}, {WT_AD, 0.3f},
                     {WT_AS, 0}, {WT_DETUNE, 0}, {P_DLY_MIX, 0.4f}, {P_DLY_TIME, 0.375f}, {P_VOLUME, 0.94f}, END}},
    {"Choir WT", ENG_WT, {{WT_TABLE, 1}, {WT_POS, 0.55f}, {WT_LFO_POS, 0.15f}, {WT_LFO_RATE, 0.5f}, {WT_DETUNE, 14}, {WT_CUTOFF, 3500},
                     {WT_AA, 0.6f}, {WT_AS, 1}, {WT_AR, 1.8f}, {P_CHORUS_MODE, 3}, {P_REV_MIX, 0.5f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.77f}, END}},
    {"Metallic Keys", ENG_WT, {{WT_TABLE, 2}, {WT_POS, 0.9f}, {WT_ENV_POS, -0.7f}, {WT_MD, 0.6f}, {WT_MS, 0.1f}, {WT_AD, 1.2f},
                     {WT_AS, 0.2f}, {WT_DETUNE, 3}, {P_CHORUS_MODE, 2}, {P_REV_MIX, 0.3f}, {P_VOLUME, 0.77f}, END}},
    {"Unison Saw", ENG_WT, {{WT_POS, 0}, {WT_ENV_POS, 0}, {WT_DETUNE, 25}, {WT_CUTOFF, 7000}, {WT_AS, 0.9f}, {P_CHORUS_MODE, 1},
                     {P_REV_MIX, 0.25f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.59f}, END}},
    {"Sub Pluck", ENG_WT, {{WT_POS, 0.6f}, {WT_ENV_POS, -0.6f}, {WT_MD, 0.2f}, {WT_MS, 0}, {WT_SUB, 0.8f}, {WT_AD, 0.35f},
                     {WT_AS, 0}, {WT_CUTOFF, 2500}, {WT_DETUNE, 0}, {P_DLY_MIX, 0.25f}, {P_VOLUME, 0.61f}, END}},

    /* ---- Macro Osc 1-16 (zwei Klänge je Modell) ---- */
    {"VA Lead", ENG_MACRO, {{MC_MODEL, 0}, {MC_HARM, 0.2f}, {MC_TIMBRE, 0.3f}, {MC_MORPH, 0.2f}, {MC_LPG_COLOR, 0.3f}, {P_DLY_MIX, 0.3f}, {P_VOLUME, 0.58f}, END}},
    {"VA Pad", ENG_MACRO, {{MC_MODEL, 0}, {MC_HARM, 0.6f}, {MC_TIMBRE, 0.5f}, {MC_MORPH, 0.5f}, {MC_LFO_TIMBRE, 0.5f}, {MC_LFO_RATE, 0.3f},
                     {MC_LPG_COLOR, 0.6f}, {P_CHORUS_MODE, 2}, {P_REV_MIX, 0.45f}, {P_VOLUME, 0.22f}, END}},
    {"Folder Bass", ENG_MACRO, {{MC_MODEL, 1}, {MC_TIMBRE, 0.2f}, {MC_ENV_TIMBRE, 0.6f}, {MC_HARM, 0.1f}, {MC_SUSTAIN, 0}, {MC_DECAY, 0.4f},
                     {MC_LPG_COLOR, 0.8f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.72f}, END}},
    {"Folder Pluck", ENG_MACRO, {{MC_MODEL, 1}, {MC_TIMBRE, 0.4f}, {MC_ENV_TIMBRE, 0.5f}, {MC_HARM, 0.5f}, {MC_MORPH, 0.8f}, {MC_SUSTAIN, 0},
                     {MC_DECAY, 0.8f}, {MC_LPG_COLOR, 1}, {P_DLY_MIX, 0.35f}, {P_REV_MIX, 0.25f}, {P_VOLUME, 0.64f}, END}},
    {"FM Bell", ENG_MACRO, {{MC_MODEL, 2}, {MC_HARM, 0.75f}, {MC_TIMBRE, 0.35f}, {MC_ENV_TIMBRE, 0.4f}, {MC_SUSTAIN, 0}, {MC_DECAY, 2.5f},
                     {MC_LPG_COLOR, 0.2f}, {P_REV_MIX, 0.4f}, {P_VOLUME, 0.48f}, END}},
    {"FM Bass 2-OP", ENG_MACRO, {{MC_MODEL, 2}, {MC_HARM, 0.15f}, {MC_TIMBRE, 0.3f}, {MC_MORPH, 0.3f}, {MC_ENV_TIMBRE, 0.5f}, {MC_SUSTAIN, 0},
                     {MC_DECAY, 0.5f}, {MC_LPG_COLOR, 0.5f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.62f}, END}},
    {"Vocal Pad", ENG_MACRO, {{MC_MODEL, 3}, {MC_TIMBRE, 0.2f}, {MC_LFO_TIMBRE, 0.7f}, {MC_LFO_RATE, 0.15f}, {MC_ENV_TIMBRE, 0}, {MC_MORPH, 0.6f},
                     {MC_LPG_COLOR, 0.2f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.7f}, {P_REV_MIX, 0.5f}, {P_VOLUME, 0.36f}, END}},
    {"Vocal Lead", ENG_MACRO, {{MC_MODEL, 3}, {MC_TIMBRE, 0.1f}, {MC_ENV_TIMBRE, 0.6f}, {MC_HARM, 0.6f}, {MC_MORPH, 0.7f}, {P_DLY_MIX, 0.3f}, {P_VOLUME, 0.60f}, END}},
    {"Additive Organ", ENG_MACRO, {{MC_MODEL, 4}, {MC_TIMBRE, 0.6f}, {MC_HARM, 0.4f}, {MC_ENV_TIMBRE, 0}, {MC_LPG_COLOR, 0}, {P_CHORUS_MODE, 3}, {P_VOLUME, 0.80f}, END}},
    {"Additive Pad", ENG_MACRO, {{MC_MODEL, 4}, {MC_TIMBRE, 0.4f}, {MC_MORPH, 0.5f}, {MC_LFO_TIMBRE, 0.4f}, {MC_LFO_RATE, 0.25f},
                     {MC_LPG_COLOR, 0.3f}, {P_REV_MIX, 0.45f}, {P_CHORUS_MODE, 1}, {P_VOLUME, 0.69f}, END}},
    {"Chord Stab", ENG_MACRO, {{MC_MODEL, 5}, {MC_HARM, 0.45f}, {MC_TIMBRE, 0.3f}, {MC_SUSTAIN, 0}, {MC_DECAY, 0.35f}, {MC_LPG_COLOR, 0.9f},
                     {P_DLY_MIX, 0.3f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 0.86f}, END}},
    {"Chord Pad", ENG_MACRO, {{MC_MODEL, 5}, {MC_HARM, 0.75f}, {MC_TIMBRE, 0.7f}, {MC_MORPH, 0.6f}, {MC_LPG_COLOR, 0.4f},
                     {P_CHORUS_MODE, 2}, {P_REV_MIX, 0.45f}, {P_VOLUME, 0.62f}, END}},
    {"Swarm Pad", ENG_MACRO, {{MC_MODEL, 6}, {MC_TIMBRE, 0.6f}, {MC_HARM, 0.3f}, {MC_MORPH, 0.3f}, {MC_LPG_COLOR, 0.5f},
                     {P_CHORUS_MODE, 1}, {P_REV_MIX, 0.4f}, {P_VOLUME, 0.53f}, END}},
    {"Swarm Lead", ENG_MACRO, {{MC_MODEL, 6}, {MC_TIMBRE, 0.35f}, {MC_HARM, 0}, {MC_MORPH, 0.1f}, {MC_LPG_COLOR, 0.2f}, {P_DLY_MIX, 0.3f}, {P_VOLUME, 0.58f}, END}},
    {"Noise Perc", ENG_MACRO, {{MC_MODEL, 7}, {MC_TIMBRE, 0.5f}, {MC_HARM, 0.5f}, {MC_SUSTAIN, 0}, {MC_DECAY, 0.15f}, {MC_LPG_COLOR, 0.6f},
                     {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 1.00f}, END}},
    {"Pipes", ENG_MACRO, {{MC_MODEL, 7}, {MC_TIMBRE, 0.95f}, {MC_HARM, 0.5f}, {MC_ENV_TIMBRE, 0}, {MC_LFO_TIMBRE, 0}, {P_REV_MIX, 0.35f},
                     {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.59f}, END}},

    /* ---- Saiten & Mallets 1-16 ---- */
    {"Guitar", ENG_PLUCK, {{PL_MODEL, 0}, {PL_DECAY, 3}, {PL_BRIGHT, 0.55f}, {PL_POSITION, 0.3f}, {PL_HARD, 0.5f}, {PL_STRUCT, 0.1f},
                     {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.3f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.80f}, END}},
    {"Harp", ENG_PLUCK, {{PL_MODEL, 0}, {PL_DECAY, 5}, {PL_BRIGHT, 0.45f}, {PL_POSITION, 0.5f}, {PL_HARD, 0.3f}, {PL_STRUCT, 0},
                     {PL_DAMP, 0}, {P_REV_MIX, 0.4f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.90f}, END}},
    {"Steel Pluck", ENG_PLUCK, {{PL_MODEL, 0}, {PL_DECAY, 6}, {PL_BRIGHT, 0.85f}, {PL_POSITION, 0.15f}, {PL_HARD, 0.85f}, {PL_STRUCT, 0.45f},
                     {P_REV_MIX, 0.25f}, {P_DLY_MIX, 0.15f}, {P_VOLUME, 0.61f}, END}},
    {"Koto", ENG_PLUCK, {{PL_MODEL, 0}, {PL_DECAY, 2.5f}, {PL_BRIGHT, 0.7f}, {PL_POSITION, 0.08f}, {PL_HARD, 0.9f}, {PL_STRUCT, 0.25f},
                     {P_REV_MIX, 0.35f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.56f}, END}},
    {"Bass Pluck", ENG_PLUCK, {{PL_MODEL, 0}, {PL_DECAY, 1.8f}, {PL_BRIGHT, 0.3f}, {PL_POSITION, 0.25f}, {PL_HARD, 0.4f}, {PL_DAMP, 0.8f},
                     {P_DLY_MIX, 0}, {P_VOLUME, 0.78f}, END}},
    {"Hammered Dulcimer", ENG_PLUCK, {{PL_MODEL, 0}, {PL_DECAY, 4}, {PL_BRIGHT, 0.9f}, {PL_POSITION, 0.12f}, {PL_HARD, 1}, {PL_STRUCT, 0.6f},
                     {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.4f}, {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.61f}, END}},
    {"Marimba", ENG_PLUCK, {{PL_MODEL, 1}, {PL_DECAY, 1.5f}, {PL_BRIGHT, 0.4f}, {PL_POSITION, 0.3f}, {PL_HARD, 0.5f}, {P_REV_MIX, 0.25f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.99f}, END}},
    {"Xylophone", ENG_PLUCK, {{PL_MODEL, 1}, {PL_DECAY, 0.8f}, {PL_BRIGHT, 0.8f}, {PL_POSITION, 0.2f}, {PL_HARD, 0.95f}, {PL_STRUCT, 0.4f},
                     {P_REV_MIX, 0.25f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.76f}, END}},
    {"Vibraphone", ENG_PLUCK, {{PL_MODEL, 2}, {PL_DECAY, 5}, {PL_BRIGHT, 0.5f}, {PL_HARD, 0.6f}, {PL_TREMOLO, 0.45f}, {PL_DAMP, 0.6f},
                     {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 1.00f}, END}},
    {"Kalimba", ENG_PLUCK, {{PL_MODEL, 1}, {PL_DECAY, 1.2f}, {PL_BRIGHT, 0.6f}, {PL_POSITION, 0.45f}, {PL_HARD, 0.7f}, {PL_STRUCT, 0.8f},
                     {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.79f}, END}},
    {"Bell", ENG_PLUCK, {{PL_MODEL, 3}, {PL_DECAY, 6}, {PL_BRIGHT, 0.6f}, {PL_HARD, 0.8f}, {PL_DAMP, 0}, {P_REV_MIX, 0.35f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.51f}, END}},
    {"Church Bell", ENG_PLUCK, {{PL_MODEL, 3}, {PL_DECAY, 12}, {PL_BRIGHT, 0.45f}, {PL_HARD, 0.9f}, {PL_STRUCT, 0.2f}, {PL_DAMP, 0},
                     {P_REV_MIX, 0.6f}, {P_REV_SIZE, 0.95f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.40f}, END}},
    {"Tubular Bell", ENG_PLUCK, {{PL_MODEL, 4}, {PL_DECAY, 8}, {PL_BRIGHT, 0.6f}, {PL_HARD, 0.85f}, {PL_DAMP, 0.2f}, {P_REV_MIX, 0.4f}, {P_DLY_MIX, 0}, END}},
    {"Glockenspiel", ENG_PLUCK, {{PL_MODEL, 4}, {PL_DECAY, 3}, {PL_BRIGHT, 0.9f}, {PL_HARD, 1}, {PL_STRUCT, 0.5f}, {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.52f}, END}},
    {"Steel Pan", ENG_PLUCK, {{PL_MODEL, 3}, {PL_DECAY, 2}, {PL_BRIGHT, 0.7f}, {PL_HARD, 0.6f}, {PL_STRUCT, 0.9f}, {PL_POSITION, 0.4f},
                     {P_REV_MIX, 0.25f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.54f}, END}},
    {"Wood Block", ENG_PLUCK, {{PL_MODEL, 1}, {PL_DECAY, 0.25f}, {PL_BRIGHT, 0.7f}, {PL_HARD, 1}, {PL_STRUCT, 0.7f}, {PL_POSITION, 0.1f},
                     {P_REV_MIX, 0.15f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.82f}, END}},

    /* ---- Orgel 1-16 (Zugriegel 16' 5 1/3' 8' 4' 2 2/3' 2' 1 3/5' 1 1/3' 1') ---- */
#define DBS(a, b, c, d, e, f, g, h, i) {OR_D1, a}, {OR_D1 + 1, b}, {OR_D1 + 2, c}, {OR_D1 + 3, d}, {OR_D1 + 4, e}, \
                                       {OR_D1 + 5, f}, {OR_D1 + 6, g}, {OR_D1 + 7, h}, {OR_D1 + 8, i}
    {"Jazz Organ", ENG_ORGAN, {DBS(8, 8, 8, 0, 0, 0, 0, 0, 0), {OR_PERC, 2}, {OR_PERC_FAST, 1}, {OR_CLICK, 0.4f}, {OR_LESLIE, 1}, {P_DLY_MIX, 0}, {P_VOLUME, 0.77f}, END}},
    {"Gospel", ENG_ORGAN, {DBS(8, 8, 8, 8, 0, 0, 0, 0, 0), {OR_LESLIE, 2}, {P_DRIVE, 0.2f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.78f}, END}},
    {"Rock Organ", ENG_ORGAN, {DBS(8, 8, 8, 0, 0, 0, 0, 8, 8), {OR_LESLIE, 2}, {P_DRIVE, 0.5f}, {OR_CLICK, 0.5f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.91f}, END}},
    {"Full Organ", ENG_ORGAN, {DBS(8, 8, 8, 8, 8, 8, 8, 8, 8), {OR_LESLIE, 1}, {P_REV_MIX, 0.25f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.66f}, END}},
    {"Ballad", ENG_ORGAN, {DBS(0, 0, 8, 0, 0, 0, 0, 0, 0), {OR_LESLIE, 1}, {OR_CLICK, 0.1f}, {P_REV_MIX, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.89f}, END}},
    {"Flute 8'+4'", ENG_ORGAN, {DBS(0, 0, 8, 8, 0, 0, 0, 0, 0), {OR_LESLIE, 1}, {OR_LESLIE_MIX, 0.4f}, {P_REV_MIX, 0.25f}, {P_DLY_MIX, 0}, END}},
    {"Bright Combo", ENG_ORGAN, {DBS(8, 0, 0, 0, 0, 0, 8, 8, 8), {OR_LESLIE, 2}, {OR_CLICK, 0.6f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.81f}, END}},
    {"Theater", ENG_ORGAN, {DBS(8, 7, 6, 5, 4, 3, 2, 1, 1), {OR_LESLIE, 1}, {P_REV_MIX, 0.35f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.83f}, END}},
    {"Church", ENG_ORGAN, {DBS(8, 7, 8, 7, 8, 7, 8, 7, 8), {OR_LESLIE, 0}, {OR_CLICK, 0}, {P_REV_MIX, 0.6f}, {P_REV_SIZE, 0.95f},
                     {P_DLY_MIX, 0}, {P_VOLUME, 0.53f}, END}},
    {"Percussion 2nd", ENG_ORGAN, {DBS(0, 0, 8, 0, 0, 0, 0, 0, 0), {OR_PERC, 1}, {OR_PERC_FAST, 0}, {OR_LESLIE, 1}, {P_DLY_MIX, 0}, {P_VOLUME, 0.85f}, END}},
    {"Funky", ENG_ORGAN, {DBS(8, 8, 8, 0, 0, 0, 0, 0, 0), {OR_PERC, 2}, {OR_PERC_FAST, 1}, {OR_PERC_LVL, 0.9f}, {OR_CLICK, 0.8f},
                     {OR_LESLIE, 0}, {P_DRIVE, 0.25f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.87f}, END}},
    {"Soft Pad Organ", ENG_ORGAN, {DBS(0, 0, 7, 6, 0, 0, 0, 0, 0), {OR_CLICK, 0}, {OR_LESLIE, 1}, {P_CHORUS_MODE, 2}, {P_REV_MIX, 0.4f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.89f}, END}},
    {"Mellow", ENG_ORGAN, {DBS(0, 0, 6, 0, 6, 0, 0, 0, 0), {OR_LESLIE, 1}, {OR_CLICK, 0.2f}, {P_REV_MIX, 0.25f}, {P_DLY_MIX, 0}, {P_VOLUME, 1.00f}, END}},
    {"Screaming", ENG_ORGAN, {DBS(8, 8, 8, 8, 8, 8, 8, 8, 8), {OR_LESLIE, 2}, {P_DRIVE, 0.75f}, {OR_CLICK, 0.7f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.97f}, END}},
    {"Bass Organ", ENG_ORGAN, {DBS(8, 4, 0, 0, 0, 0, 0, 0, 0), {OR_LESLIE, 1}, {OR_LESLIE_MIX, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.96f}, END}},
    {"Reggae Organ", ENG_ORGAN, {DBS(0, 0, 8, 6, 0, 0, 0, 0, 4), {OR_PERC, 2}, {OR_PERC_FAST, 1}, {OR_CLICK, 0.7f}, {OR_LESLIE, 0},
                     {P_REV_MIX, 0.15f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.91f}, END}},
#undef DBS

    /* ---- Chiptune 1-16 ---- */
    {"Chip Lead", ENG_CHIP, {{CH_PW, 0.25f}, {CH_VIB, 0.4f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.62f}, END}},
    {"Chip Arp", ENG_CHIP, {{CH_ARP, 1}, {CH_PW, 0.125f}, {CH_ARP_RATE, 25}, {P_DLY_MIX, 0.15f}, {P_VOLUME, 0.75f}, END}},
    {"Square Bass", ENG_CHIP, {{CH_PW, 0.5f}, {CH_D, 0.2f}, {CH_S, 0.6f}, {CH_R, 0.05f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.67f}, END}},
    {"Triangle Bass", ENG_CHIP, {{CH_WAVE, 1}, {CH_S, 1}, {CH_R, 0.05f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.70f}, END}},
    {"Noise Hat", ENG_CHIP, {{CH_WAVE, 3}, {CH_D, 0.06f}, {CH_S, 0}, {CH_R, 0.04f}, {CH_FLT, 3}, {CH_CUTOFF, 5000}, {P_DLY_MIX, 0}, {P_VOLUME, 1.00f}, END}},
    {"Noise Snare", ENG_CHIP, {{CH_WAVE, 3}, {CH_D, 0.18f}, {CH_S, 0}, {CH_R, 0.1f}, {CH_FLT, 2}, {CH_CUTOFF, 2000}, {CH_RESO, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 1.00f}, END}},
    {"PWM Lead", ENG_CHIP, {{CH_PW, 0.3f}, {CH_PWM_DEPTH, 0.9f}, {CH_PWM_RATE, 2}, {CH_VIB, 0.3f}, {P_DLY_MIX, 0.25f}, {P_VOLUME, 0.63f}, END}},
    {"Arp Up+Down", ENG_CHIP, {{CH_ARP, 2}, {CH_ARP_RATE, 18}, {CH_PW, 0.25f}, {CH_PWM_DEPTH, 0.5f}, {P_DLY_MIX, 0.2f}, {P_VOLUME, 0.75f}, END}},
    {"Vibrato Lead", ENG_CHIP, {{CH_WAVE, 4}, {CH_VIB, 0.7f}, {CH_VIB_DELAY, 0.25f}, {CH_A, 0.02f}, {P_DLY_MIX, 0.25f}, {P_REV_MIX, 0.15f}, {P_VOLUME, 0.55f}, END}},
    {"Lo-Fi Pad", ENG_CHIP, {{CH_WAVE, 2}, {CH_A, 0.6f}, {CH_S, 1}, {CH_R, 1.2f}, {CH_FLT, 1}, {CH_CUTOFF, 1800}, {CH_BITS, 6},
                     {CH_DOWNSAMPLE, 3}, {P_CHORUS_MODE, 2}, {P_REV_MIX, 0.4f}, {P_VOLUME, 0.72f}, END}},
    {"Saw Lead", ENG_CHIP, {{CH_WAVE, 2}, {CH_FLT, 1}, {CH_CUTOFF, 3500}, {CH_RESO, 0.5f}, {CH_VIB, 0.3f}, {P_DLY_MIX, 0.25f}, END}},
    {"Crush Bass", ENG_CHIP, {{CH_WAVE, 2}, {CH_BITS, 4}, {CH_DOWNSAMPLE, 4}, {CH_D, 0.3f}, {CH_S, 0.5f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.81f}, END}},
    {"Echo Lead", ENG_CHIP, {{CH_PW, 0.125f}, {CH_VIB, 0.35f}, {P_DLY_MIX, 0.45f}, {P_DLY_FB, 0.55f}, {P_DLY_TIME, 0.375f}, {P_VOLUME, 0.56f}, END}},
    {"Filter Bass", ENG_CHIP, {{CH_PW, 0.4f}, {CH_FLT, 1}, {CH_CUTOFF, 600}, {CH_RESO, 0.75f}, {CH_D, 0.25f}, {CH_S, 0.3f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.77f}, END}},
    {"Pulse Pad", ENG_CHIP, {{CH_PW, 0.3f}, {CH_PWM_DEPTH, 1}, {CH_PWM_RATE, 0.4f}, {CH_A, 0.4f}, {CH_S, 1}, {CH_R, 1}, {P_REV_MIX, 0.35f},
                     {P_CHORUS_MODE, 1}, {P_VOLUME, 0.38f}, END}},
    {"Retro Bell", ENG_CHIP, {{CH_WAVE, 1}, {CH_D, 0.8f}, {CH_S, 0}, {CH_R, 0.6f}, {CH_ARP, 1}, {CH_ARP_RATE, 40}, {P_DLY_MIX, 0.35f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 1.00f}, END}},
    /* ---- Ambient & Drone ---- */
    {"Ambient Init", ENG_AMB, {{P_REV_MIX, 0.4f}, {P_REV_SIZE, 0.9f}, {P_VOLUME, 0.84f}, END}},
    {"Endless Pad", ENG_AMB, {{AM_WAVE, 0.45f}, {AM_DENSITY, 5}, {AM_DETUNE, 14}, {AM_STACK, 1}, {AM_DRIFT, 0.5f}, {AM_MOTION, 0.06f},
                         {AM_CUTOFF, 1400}, {AM_FLT_MOD, 0.5f}, {AM_ATTACK, 5}, {AM_RELEASE, 10}, {AM_SHIMMER, 0.35f},
                         {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.6f}, {P_REV_MIX, 0.55f}, {P_REV_SIZE, 0.95f}, {P_REV_DAMP, 0.3f}, {P_VOLUME, 0.85f}, END}},
    {"Deep Drone", ENG_AMB, {{AM_WAVE, 0.7f}, {AM_DENSITY, 6}, {AM_DETUNE, 6}, {AM_STACK, 3}, {AM_DRIFT, 0.3f}, {AM_MOTION, 0.03f},
                        {AM_CUTOFF, 500}, {AM_RESO, 0.35f}, {AM_FLT_MOD, 0.6f}, {AM_ATTACK, 8}, {AM_RELEASE, 15}, {AM_SHIMMER, 0.1f},
                        {P_REV_MIX, 0.5f}, {P_REV_SIZE, 0.95f}, {P_VOLUME, 0.81f}, END}},
    {"Glass Garden", ENG_AMB, {{AM_WAVE, 0.15f}, {AM_DENSITY, 3}, {AM_STACK, 1}, {AM_DRONE_LVL, 0.45f}, {AM_ATTACK, 4}, {AM_RELEASE, 8},
                          {AM_GEN, 2}, {AM_SCALE, 2}, {AM_GEN_RANGE, 3}, {AM_GEN_LEN, 5}, {AM_GEN_BRIGHT, 0.45f}, {AM_GEN_LVL, 0.8f},
                          {AM_SHIMMER, 0.3f}, {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.55f}, {P_DLY_TIME, 0.5f}, {P_REV_MIX, 0.55f}, {P_REV_SIZE, 0.93f}, {P_VOLUME, 1.00f}, END}},
    {"Night Generator", ENG_AMB, {{AM_WAVE, 0.3f}, {AM_DENSITY, 4}, {AM_STACK, 5}, {AM_DRONE_LVL, 0.6f}, {AM_CUTOFF, 900}, {AM_ATTACK, 6},
                             {AM_RELEASE, 12}, {AM_GEN, 1}, {AM_SCALE, 1}, {AM_GEN_RANGE, 2}, {AM_GEN_LEN, 8}, {AM_GEN_BRIGHT, 0.2f},
                             {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.6f}, {P_DLY_TIME, 0.6f}, {P_REV_MIX, 0.6f}, {P_REV_SIZE, 0.96f}, {P_VOLUME, 0.77f}, END}},
    {"Shimmer Choir", ENG_AMB, {{AM_WAVE, 0.25f}, {AM_DENSITY, 5}, {AM_DETUNE, 10}, {AM_STACK, 4}, {AM_CUTOFF, 2500}, {AM_ATTACK, 3},
                           {AM_RELEASE, 9}, {AM_SHIMMER, 0.75f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.6f}, {P_REV_SIZE, 0.97f}, {P_VOLUME, 0.65f}, END}},
    {"Dust & Tape", ENG_AMB, {{AM_WAVE, 0.4f}, {AM_DENSITY, 4}, {AM_DETUNE, 18}, {AM_DRIFT, 0.8f}, {AM_MOTION, 0.2f}, {AM_CUTOFF, 1100},
                         {AM_NOISE, 0.45f}, {AM_ATTACK, 2}, {AM_RELEASE, 6}, {P_DRIVE, 0.2f}, {P_REV_MIX, 0.4f}, {P_VOLUME, 0.93f}, END}},
    {"Resonant Field", ENG_AMB, {{AM_WAVE, 0.85f}, {AM_DENSITY, 3}, {AM_CUTOFF, 3000}, {AM_COMB, 0.8f}, {AM_FLT_MOD, 0.3f}, {AM_ATTACK, 4},
                            {AM_RELEASE, 10}, {AM_MOTION, 0.05f}, {P_REV_MIX, 0.5f}, {P_REV_SIZE, 0.92f}, {P_VOLUME, 0.77f}, END}},
    {"Fifth Horizon", ENG_AMB, {{AM_WAVE, 0.55f}, {AM_DENSITY, 6}, {AM_DETUNE, 12}, {AM_STACK, 2}, {AM_CUTOFF, 1600}, {AM_FLT_MOD, 0.7f},
                           {AM_MOTION, 0.12f}, {AM_ATTACK, 6}, {AM_RELEASE, 12}, {AM_SHIMMER, 0.4f}, {P_REV_MIX, 0.55f}, {P_REV_SIZE, 0.95f}, {P_VOLUME, 0.72f}, END}},
    {"Bell Rain", ENG_AMB, {{AM_DRONE_LVL, 0}, {AM_GEN, 3}, {AM_SCALE, 4}, {AM_GEN_RANGE, 3}, {AM_GEN_LEN, 3}, {AM_GEN_BRIGHT, 0.7f},
                       {AM_GEN_LVL, 0.9f}, {AM_ATTACK, 0.5f}, {AM_RELEASE, 4}, {P_DLY_MIX, 0.4f}, {P_DLY_FB, 0.5f}, {P_DLY_TIME, 0.375f},
                       {P_REV_MIX, 0.5f}, {P_REV_SIZE, 0.9f}, {P_VOLUME, 1.00f}, END}},
    {"Whole Tone Dream", ENG_AMB, {{AM_WAVE, 0.2f}, {AM_DENSITY, 3}, {AM_DRONE_LVL, 0.5f}, {AM_GEN, 2}, {AM_SCALE, 5}, {AM_GEN_LEN, 6},
                              {AM_GEN_BRIGHT, 0.3f}, {AM_SHIMMER, 0.5f}, {AM_ATTACK, 5}, {AM_RELEASE, 10}, {P_REV_MIX, 0.6f}, {P_REV_SIZE, 0.96f}, {P_VOLUME, 0.89f}, END}},
    {"Dark Matter", ENG_AMB, {{AM_WAVE, 0.95f}, {AM_DENSITY, 4}, {AM_DETUNE, 30}, {AM_STACK, 0}, {AM_CUTOFF, 300}, {AM_RESO, 0.6f},
                         {AM_FLT_MOD, 0.9f}, {AM_MOTION, 0.04f}, {AM_NOISE, 0.3f}, {AM_ATTACK, 10}, {AM_RELEASE, 20},
                         {P_REV_MIX, 0.6f}, {P_REV_SIZE, 0.98f}, {P_REV_DAMP, 0.6f}, {P_VOLUME, 1.00f}, END}},
    {"Sunrise", ENG_AMB, {{AM_WAVE, 0.35f}, {AM_DENSITY, 5}, {AM_STACK, 4}, {AM_DETUNE, 8}, {AM_CUTOFF, 400}, {AM_FLT_MOD, 0.2f},
                     {AM_ATTACK, 15}, {AM_RELEASE, 12}, {AM_GEN, 1}, {AM_SCALE, 4}, {AM_GEN_LVL, 0.4f}, {AM_SHIMMER, 0.45f},
                     {P_REV_MIX, 0.55f}, {P_REV_SIZE, 0.95f}, {P_VOLUME, 0.68f}, END}},
    {"Slow Swell", ENG_AMB, {{AM_WAVE, 0.4f}, {AM_DENSITY, 4}, {AM_STACK, 1}, {AM_ATTACK, 12}, {AM_RELEASE, 8},
                          {AM_SHIMMER, 0.3f}, {P_REV_MIX, 0.5f}, {P_REV_SIZE, 0.93f}, {P_VOLUME, 0.91f}, END}},
    {"Minimal Pulse", ENG_AMB, {{AM_WAVE, 0.6f}, {AM_DENSITY, 2}, {AM_STACK, 0}, {AM_CUTOFF, 700}, {AM_DRONE_LVL, 0.4f}, {AM_GEN, 3},
                           {AM_SCALE, 6}, {AM_GEN_RANGE, 2}, {AM_GEN_LEN, 0.8f}, {AM_GEN_BRIGHT, 0.6f}, {AM_ATTACK, 2}, {AM_RELEASE, 5},
                           {P_DLY_MIX, 0.4f}, {P_DLY_FB, 0.6f}, {P_DLY_TIME, 0.3f}, {P_REV_MIX, 0.4f}, {P_VOLUME, 1.00f}, END}},
    {"Ocean Floor", ENG_AMB, {{AM_WAVE, 0.9f}, {AM_DENSITY, 3}, {AM_CUTOFF, 600}, {AM_RESO, 0.3f}, {AM_FLT_MOD, 0.8f}, {AM_MOTION, 0.15f},
                         {AM_NOISE, 0.6f}, {AM_ATTACK, 6}, {AM_RELEASE, 12}, {P_CHORUS_MODE, 3}, {P_CHORUS_MIX, 0.5f},
                         {P_REV_MIX, 0.6f}, {P_REV_SIZE, 0.97f}, {P_VOLUME, 1.00f}, END}},
    /* ---- Modular: Patches aus tools/mod_patches.py (gen_presets.py --curated-mod) ---- */
    {"Modular Init", ENG_MOD, {{16 /*m1_k1*/, 0.667f}, {22 /*m2_k1*/, 0.56f}, {24 /*m2_k3*/, 0.7f}, {34 /*m4_k1*/, 0.081f}, {35 /*m4_k2*/, 0.632f}, {P_VOLUME, 0.66f}, END}},
    {"Classic Sub", ENG_MOD, {{16 /*m1_k1*/, 0.667f}, {19 /*m2_type*/, 1}, {20 /*m2_a*/, 0}, {21 /*m2_b*/, 0}, {22 /*m2_k1*/, 1}, {24 /*m2_k3*/, 0}, {25 /*m3_type*/, 9}, {26 /*m3_a*/, 1}, {27 /*m3_b*/, 2}, {28 /*m3_k1*/, 0.4f}, {29 /*m3_k2*/, 0.45f}, {30 /*m3_k3*/, 0.5f}, {31 /*m4_type*/, 3}, {32 /*m4_a*/, 3}, {33 /*m4_b*/, 5}, {34 /*m4_k1*/, 0.441f}, {35 /*m4_k2*/, 0.45f}, {36 /*m4_k3*/, 0.775f}, {37 /*m5_type*/, 7}, {40 /*m5_k1*/, 0.081f}, {41 /*m5_k2*/, 0.564f}, {42 /*m5_k3*/, 0.4f}, {43 /*m6_type*/, 6}, {44 /*m6_a*/, 4}, {45 /*m6_b*/, 5}, {46 /*m6_k1*/, 0.8f}, {47 /*m6_k2*/, 1}, {48 /*m6_k3*/, 0}, {61 /*mod_out*/, 6}, {62 /*mod_rel*/, 0.15f}, {P_VOLUME, 0.55f}, END}},
    {"West Coast Fold", ENG_MOD, {{16 /*m1_k1*/, 0}, {19 /*m2_type*/, 7}, {20 /*m2_a*/, 0}, {21 /*m2_b*/, 0}, {22 /*m2_k1*/, 0.129f}, {23 /*m2_k2*/, 0.691f}, {24 /*m2_k3*/, 0.2f}, {25 /*m3_type*/, 13}, {26 /*m3_a*/, 1}, {27 /*m3_b*/, 2}, {28 /*m3_k1*/, 0.55f}, {29 /*m3_k2*/, 0.55f}, {30 /*m3_k3*/, 1}, {31 /*m4_type*/, 3}, {32 /*m4_a*/, 3}, {33 /*m4_b*/, 2}, {34 /*m4_k1*/, 0.636f}, {35 /*m4_k2*/, 0.1f}, {36 /*m4_k3*/, 0.75f}, {37 /*m5_type*/, 6}, {38 /*m5_a*/, 4}, {39 /*m5_b*/, 2}, {40 /*m5_k1*/, 0.9f}, {41 /*m5_k2*/, 1}, {42 /*m5_k3*/, 0}, {61 /*mod_out*/, 5}, {62 /*mod_rel*/, 0.5f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 0.61f}, END}},
    {"Karplus Pluck", ENG_MOD, {{13 /*m1_type*/, 14}, {16 /*m1_k1*/, 0.5f}, {17 /*m1_k2*/, 0.985f}, {18 /*m1_k3*/, 0.6f}, {19 /*m2_type*/, 0}, {20 /*m2_a*/, 0}, {21 /*m2_b*/, 0}, {22 /*m2_k1*/, 0.5f}, {23 /*m2_k2*/, 0.5f}, {25 /*m3_type*/, 0}, {26 /*m3_a*/, 0}, {27 /*m3_b*/, 0}, {28 /*m3_k1*/, 0.5f}, {29 /*m3_k2*/, 0.5f}, {30 /*m3_k3*/, 0.5f}, {31 /*m4_type*/, 0}, {34 /*m4_k1*/, 0.5f}, {35 /*m4_k2*/, 0.5f}, {36 /*m4_k3*/, 0.5f}, {61 /*mod_out*/, 1}, {62 /*mod_rel*/, 2.5f}, {63 /*mod_level*/, 0.9f}, {P_REV_MIX, 0.2f}, {P_DLY_MIX, 0.15f}, {P_VOLUME, 0.86f}, END}},
    {"Random Melody", ENG_MOD, {{13 /*m1_type*/, 10}, {15 /*m1_b*/, 14}, {16 /*m1_k1*/, 0.5f}, {17 /*m1_k2*/, 0}, {19 /*m2_type*/, 12}, {21 /*m2_b*/, 0}, {22 /*m2_k1*/, 0.51f}, {23 /*m2_k2*/, 0.5f}, {24 /*m2_k3*/, 0}, {25 /*m3_type*/, 1}, {27 /*m3_b*/, 0}, {28 /*m3_k1*/, 0.667f}, {29 /*m3_k2*/, 0.5f}, {30 /*m3_k3*/, 0.5f}, {32 /*m4_a*/, 14}, {34 /*m4_k1*/, 0.081f}, {35 /*m4_k2*/, 0.491f}, {36 /*m4_k3*/, 0}, {37 /*m5_type*/, 3}, {38 /*m5_a*/, 3}, {39 /*m5_b*/, 4}, {40 /*m5_k1*/, 0.523f}, {42 /*m5_k3*/, 0.75f}, {43 /*m6_type*/, 6}, {44 /*m6_a*/, 5}, {45 /*m6_b*/, 4}, {46 /*m6_k1*/, 0.9f}, {47 /*m6_k2*/, 1}, {48 /*m6_k3*/, 0}, {61 /*mod_out*/, 6}, {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.45f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 0.66f}, END}},
    {"Ring Bell", ENG_MOD, {{16 /*m1_k1*/, 0}, {19 /*m2_type*/, 15}, {21 /*m2_b*/, 0}, {22 /*m2_k1*/, 0.693f}, {23 /*m2_k2*/, 1}, {24 /*m2_k3*/, 0}, {25 /*m3_type*/, 7}, {26 /*m3_a*/, 0}, {27 /*m3_b*/, 0}, {28 /*m3_k1*/, 0}, {29 /*m3_k2*/, 0.864f}, {31 /*m4_type*/, 6}, {32 /*m4_a*/, 2}, {33 /*m4_b*/, 3}, {34 /*m4_k1*/, 0.9f}, {35 /*m4_k2*/, 1}, {36 /*m4_k3*/, 0}, {61 /*mod_out*/, 4}, {62 /*mod_rel*/, 2}, {P_REV_MIX, 0.3f}, {P_VOLUME, 0.65f}, END}},
    {"Noise Wind", ENG_MOD, {{13 /*m1_type*/, 2}, {16 /*m1_k1*/, 0.9f}, {17 /*m1_k2*/, 1}, {18 /*m1_k3*/, 0.5f}, {19 /*m2_type*/, 8}, {20 /*m2_a*/, 0}, {21 /*m2_b*/, 0}, {22 /*m2_k1*/, 0.264f}, {23 /*m2_k2*/, 1}, {24 /*m2_k3*/, 1}, {25 /*m3_type*/, 5}, {26 /*m3_a*/, 1}, {27 /*m3_b*/, 2}, {28 /*m3_k1*/, 0.56f}, {29 /*m3_k2*/, 0.85f}, {30 /*m3_k3*/, 0.7f}, {31 /*m4_type*/, 6}, {32 /*m4_a*/, 3}, {33 /*m4_b*/, 5}, {34 /*m4_k1*/, 1}, {35 /*m4_k2*/, 1}, {36 /*m4_k3*/, 0}, {37 /*m5_type*/, 7}, {40 /*m5_k1*/, 0.784f}, {41 /*m5_k2*/, 0.764f}, {42 /*m5_k3*/, 1}, {61 /*mod_out*/, 4}, {62 /*mod_rel*/, 2}, {P_REV_MIX, 0.45f}, {P_REV_SIZE, 0.9f}, {P_VOLUME, 0.73f}, END}},
    {"Dual Osc Strings", ENG_MOD, {{16 /*m1_k1*/, 0.667f}, {19 /*m2_type*/, 1}, {20 /*m2_a*/, 0}, {21 /*m2_b*/, 0}, {22 /*m2_k1*/, 0.667f}, {23 /*m2_k2*/, 0.505f}, {24 /*m2_k3*/, 0}, {25 /*m3_type*/, 9}, {26 /*m3_a*/, 1}, {27 /*m3_b*/, 2}, {28 /*m3_k1*/, 0.4f}, {29 /*m3_k2*/, 0.4f}, {30 /*m3_k3*/, 0.5f}, {31 /*m4_type*/, 3}, {32 /*m4_a*/, 3}, {33 /*m4_b*/, 6}, {34 /*m4_k1*/, 0.692f}, {35 /*m4_k2*/, 0.1f}, {36 /*m4_k3*/, 0.575f}, {37 /*m5_type*/, 6}, {38 /*m5_a*/, 4}, {39 /*m5_b*/, 6}, {40 /*m5_k1*/, 0.9f}, {41 /*m5_k2*/, 1}, {42 /*m5_k3*/, 0}, {43 /*m6_type*/, 7}, {46 /*m6_k1*/, 0.729f}, {47 /*m6_k2*/, 0.764f}, {48 /*m6_k3*/, 0.85f}, {61 /*mod_out*/, 5}, {62 /*mod_rel*/, 1.2f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.7f}, {P_REV_MIX, 0.35f}, {P_VOLUME, 0.53f}, END}},
    {"FM Bass", ENG_MOD, {{16 /*m1_k1*/, 0}, {17 /*m1_k2*/, 0.75f}, {19 /*m2_type*/, 6}, {22 /*m2_k1*/, 1}, {23 /*m2_k2*/, 1}, {24 /*m2_k3*/, 0}, {25 /*m3_type*/, 1}, {27 /*m3_b*/, 0}, {28 /*m3_k1*/, 0}, {29 /*m3_k2*/, 0.5f}, {30 /*m3_k3*/, 0.55f}, {34 /*m4_k1*/, 0}, {35 /*m4_k2*/, 0.517f}, {36 /*m4_k3*/, 0.15f}, {37 /*m5_type*/, 3}, {38 /*m5_a*/, 3}, {40 /*m5_k1*/, 0.738f}, {41 /*m5_k2*/, 0.1f}, {43 /*m6_type*/, 7}, {46 /*m6_k1*/, 0.081f}, {47 /*m6_k2*/, 0.664f}, {48 /*m6_k3*/, 0.7f}, {49 /*m7_type*/, 6}, {50 /*m7_a*/, 5}, {51 /*m7_b*/, 6}, {52 /*m7_k1*/, 0.9f}, {53 /*m7_k2*/, 1}, {54 /*m7_k3*/, 0}, {61 /*mod_out*/, 7}, {62 /*mod_rel*/, 0.2f}, {P_VOLUME, 0.57f}, END}},
    {"Clock Arp", ENG_MOD, {{13 /*m1_type*/, 8}, {16 /*m1_k1*/, 0.341f}, {17 /*m1_k2*/, 0.4f}, {18 /*m1_k3*/, 1}, {19 /*m2_type*/, 12}, {21 /*m2_b*/, 0}, {22 /*m2_k1*/, 0.26f}, {23 /*m2_k2*/, 0.5f}, {24 /*m2_k3*/, 0}, {25 /*m3_type*/, 1}, {27 /*m3_b*/, 0}, {28 /*m3_k1*/, 1}, {29 /*m3_k2*/, 0.5f}, {30 /*m3_k3*/, 0.5f}, {31 /*m4_type*/, 16}, {34 /*m4_k1*/, 0.094f}, {36 /*m4_k3*/, 0}, {37 /*m5_type*/, 7}, {38 /*m5_a*/, 4}, {40 /*m5_k1*/, 0.081f}, {41 /*m5_k2*/, 0.532f}, {42 /*m5_k3*/, 0}, {43 /*m6_type*/, 3}, {44 /*m6_a*/, 3}, {45 /*m6_b*/, 5}, {46 /*m6_k1*/, 0.501f}, {47 /*m6_k2*/, 0.45f}, {48 /*m6_k3*/, 0.725f}, {49 /*m7_type*/, 6}, {50 /*m7_a*/, 6}, {51 /*m7_b*/, 5}, {52 /*m7_k1*/, 0.9f}, {53 /*m7_k2*/, 1}, {54 /*m7_k3*/, 0}, {61 /*mod_out*/, 7}, {62 /*mod_rel*/, 0.4f}, {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.5f}, {P_VOLUME, 0.56f}, END}},
    {"Drone Fifths", ENG_MOD, {{16 /*m1_k1*/, 0.667f}, {19 /*m2_type*/, 1}, {20 /*m2_a*/, 0}, {21 /*m2_b*/, 0}, {22 /*m2_k1*/, 0.667f}, {23 /*m2_k2*/, 0.646f}, {24 /*m2_k3*/, 0}, {25 /*m3_type*/, 9}, {26 /*m3_a*/, 1}, {27 /*m3_b*/, 2}, {28 /*m3_k1*/, 0.4f}, {29 /*m3_k2*/, 0.35f}, {30 /*m3_k3*/, 0.5f}, {31 /*m4_type*/, 8}, {34 /*m4_k1*/, 0.164f}, {35 /*m4_k2*/, 0}, {36 /*m4_k3*/, 1}, {37 /*m5_type*/, 3}, {38 /*m5_a*/, 3}, {39 /*m5_b*/, 4}, {40 /*m5_k1*/, 0.501f}, {41 /*m5_k2*/, 0.55f}, {42 /*m5_k3*/, 0.625f}, {61 /*mod_out*/, 5}, {62 /*mod_rel*/, 4}, {P_REV_MIX, 0.5f}, {P_REV_SIZE, 0.92f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.6f}, {P_VOLUME, 0.53f}, END}},
    {"Comb Resonator", ENG_MOD, {{13 /*m1_type*/, 2}, {16 /*m1_k1*/, 1}, {17 /*m1_k2*/, 1}, {18 /*m1_k3*/, 0.5f}, {19 /*m2_type*/, 7}, {20 /*m2_a*/, 0}, {21 /*m2_b*/, 0}, {22 /*m2_k1*/, 0}, {23 /*m2_k2*/, 0.332f}, {24 /*m2_k3*/, 0}, {26 /*m3_a*/, 1}, {27 /*m3_b*/, 2}, {28 /*m3_k1*/, 0.6f}, {31 /*m4_type*/, 14}, {32 /*m4_a*/, 3}, {34 /*m4_k1*/, 0.5f}, {35 /*m4_k2*/, 0.97f}, {36 /*m4_k3*/, 0.75f}, {61 /*mod_out*/, 4}, {62 /*mod_rel*/, 1.5f}, {P_REV_MIX, 0.25f}, {P_VOLUME, 0.73f}, END}},
    {"Vibrato Lead", ENG_MOD, {{13 /*m1_type*/, 8}, {16 /*m1_k1*/, 0.737f}, {17 /*m1_k2*/, 0}, {18 /*m1_k3*/, 0.03f}, {19 /*m2_type*/, 1}, {21 /*m2_b*/, 0}, {22 /*m2_k1*/, 1}, {23 /*m2_k2*/, 0.5f}, {25 /*m3_type*/, 3}, {28 /*m3_k1*/, 0.662f}, {29 /*m3_k2*/, 0.3f}, {30 /*m3_k3*/, 0.65f}, {34 /*m4_k1*/, 0.27f}, {35 /*m4_k2*/, 0.732f}, {36 /*m4_k3*/, 0.8f}, {37 /*m5_type*/, 6}, {38 /*m5_a*/, 3}, {39 /*m5_b*/, 4}, {40 /*m5_k1*/, 0.85f}, {41 /*m5_k2*/, 1}, {42 /*m5_k3*/, 0}, {61 /*mod_out*/, 5}, {P_DLY_MIX, 0.25f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 0.45f}, END}},
    {"S&H Filter", ENG_MOD, {{16 /*m1_k1*/, 0.667f}, {19 /*m2_type*/, 10}, {20 /*m2_a*/, 0}, {21 /*m2_b*/, 14}, {22 /*m2_k1*/, 0.5f}, {23 /*m2_k2*/, 0.15f}, {24 /*m2_k3*/, 0}, {25 /*m3_type*/, 3}, {26 /*m3_a*/, 1}, {27 /*m3_b*/, 2}, {28 /*m3_k1*/, 0.543f}, {29 /*m3_k2*/, 0.7f}, {30 /*m3_k3*/, 0.75f}, {34 /*m4_k1*/, 0.189f}, {35 /*m4_k2*/, 0.664f}, {36 /*m4_k3*/, 0.8f}, {37 /*m5_type*/, 6}, {38 /*m5_a*/, 3}, {39 /*m5_b*/, 4}, {40 /*m5_k1*/, 0.85f}, {41 /*m5_k2*/, 1}, {42 /*m5_k3*/, 0}, {61 /*mod_out*/, 5}, {P_DLY_MIX, 0.25f}, {P_DLY_FB, 0.5f}, {P_VOLUME, 0.59f}, END}},
    {"Folded Pluck", ENG_MOD, {{13 /*m1_type*/, 14}, {16 /*m1_k1*/, 0.5f}, {17 /*m1_k2*/, 0.97f}, {18 /*m1_k3*/, 0.8f}, {19 /*m2_type*/, 13}, {21 /*m2_b*/, 0}, {22 /*m2_k1*/, 0.45f}, {23 /*m2_k2*/, 0.5f}, {24 /*m2_k3*/, 0.6f}, {25 /*m3_type*/, 4}, {27 /*m3_b*/, 0}, {28 /*m3_k1*/, 0.264f}, {29 /*m3_k2*/, 0.1f}, {30 /*m3_k3*/, 0.5f}, {31 /*m4_type*/, 0}, {34 /*m4_k1*/, 0.5f}, {35 /*m4_k2*/, 0.5f}, {36 /*m4_k3*/, 0.5f}, {62 /*mod_rel*/, 1.5f}, {P_DLY_MIX, 0.25f}, {P_REV_MIX, 0.2f}, {P_VOLUME, 0.77f}, END}},
    {"Velocity Wah", ENG_MOD, {{16 /*m1_k1*/, 0.667f}, {19 /*m2_type*/, 7}, {20 /*m2_a*/, 0}, {21 /*m2_b*/, 11}, {22 /*m2_k1*/, 0.129f}, {23 /*m2_k2*/, 0.613f}, {24 /*m2_k3*/, 0.1f}, {25 /*m3_type*/, 5}, {26 /*m3_a*/, 1}, {27 /*m3_b*/, 2}, {28 /*m3_k1*/, 0.441f}, {29 /*m3_k2*/, 0.8f}, {30 /*m3_k3*/, 0.85f}, {34 /*m4_k1*/, 0.081f}, {35 /*m4_k2*/, 0.691f}, {36 /*m4_k3*/, 0.7f}, {37 /*m5_type*/, 6}, {38 /*m5_a*/, 3}, {39 /*m5_b*/, 4}, {40 /*m5_k1*/, 1}, {41 /*m5_k2*/, 1}, {42 /*m5_k3*/, 0}, {61 /*mod_out*/, 5}, {62 /*mod_rel*/, 0.25f}, {P_VOLUME, 0.93f}, END}},
#include "presets_factory_more.inc"
};

#define COUNT ((int)(sizeof(s_factory) / sizeof(s_factory[0])))

/* Zuordnung globale Nummer → Eintrag: Werksklänge einer Engine liegen in deren Bank ab Platz 1 */
static int16_t s_map[NUM_ENGINES][PRESET_BANK_SIZE];
static int     s_bank_n[NUM_ENGINES];
static bool    s_mapped;

static void build_map(void)
{
    if (s_mapped) return;
    for (int b = 0; b < NUM_ENGINES; b++) for (int i = 0; i < PRESET_BANK_SIZE; i++) s_map[b][i] = -1;
    for (int i = 0; i < COUNT; i++) {
        int b = s_factory[i].engine;
        if (s_bank_n[b] < PRESET_BANK_SIZE) s_map[b][s_bank_n[b]++] = (int16_t)i;
    }
    s_mapped = true;
}

static int entry(int index)
{
    build_map();
    if (index < 0 || index >= NUM_ENGINES * PRESET_BANK_SIZE) return -1;
    return s_map[index / PRESET_BANK_SIZE][index % PRESET_BANK_SIZE];
}

int preset_factory_count(void) { return COUNT; }

int preset_factory_bank_count(int bank)
{
    build_map();
    return (bank >= 0 && bank < NUM_ENGINES) ? s_bank_n[bank] : 0;
}

const char *preset_factory_name(int index)
{
    int e = entry(index);
    return e >= 0 ? s_factory[e].name : 0;
}

bool preset_factory_values(int index, float *out)
{
    int e = entry(index);
    if (e < 0) return false;
    const factory_t *f = &s_factory[e];
    for (int i = 0; i < NUM_PARAMS; i++) out[i] = synth_param_def_for(f->engine, i)->def;
    out[P_ENGINE] = (float)f->engine;
    for (const pv_t *pv = f->v; pv->id >= 0; pv++) out[pv->id] = pv->v;
    return true;
}

bool preset_factory_apply(int index)
{
    float v[NUM_PARAMS];
    if (!preset_factory_values(index, v)) return false;
    synth_set_all(v);
    return true;
}
