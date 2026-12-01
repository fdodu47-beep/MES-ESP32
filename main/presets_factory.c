/*
 * Werksklänge: Abweichungen von den Standardwerten der Engine.
 * Reihenfolge = Preset-Platz (1-16) = MIDI Program Change 0-15.
 */
#include "synth.h"
#include "presets_factory.h"

typedef struct { int id; float v; } pv_t;
typedef struct { const char *name; pv_t v[24]; } factory_t;

#define END {-1, 0}

static const factory_t s_factory[] = {
    /* 1 */ {"Init", {END}},
    /* 2 */ {"Warm Pad", {{P_AENV_A, 0.6f}, {P_AENV_R, 1.2f}, {P_AENV_S, 0.8f}, {P_CUTOFF, 900}, {P_FLT_ENV, 1.0f},
                        {P_OSC2_FINE, 12}, {P_LFO_RATE, 0.3f}, {P_LFO_FILTER, 0.5f}, {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.5f}, {P_VOLUME, 0.6f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.7f}, {P_REV_MIX, 0.35f}, {P_REV_SIZE, 0.75f}, END}},
    /* 3 */ {"Acid Bass", {{P_OSC2_SEMI, -12}, {P_AENV_D, 0.25f}, {P_AENV_S, 0}, {P_CUTOFF, 220}, {P_RESO, 0.8f},
                         {P_FLT_ENV, 4}, {P_FENV_D, 0.18f}, {P_FENV_S, 0}, {P_DLY_MIX, 0.1f}, {P_VOLUME, 0.95f}, {P_DRIVE, 0.45f}, END}},
    /* 4 */ {"Square Lead", {{P_OSC1_WAVE, 1}, {P_PW, 0.3f}, {P_CUTOFF, 2500}, {P_FLT_ENV, 1.5f}, {P_LFO_RATE, 5.5f},
                           {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.45f}, {P_DLY_TIME, 0.33f}, {P_VOLUME, 0.75f}, {P_REV_MIX, 0.2f}, END}},
    /* 5 */ {"Pluck", {{P_OSC2_WAVE, 1}, {P_OSC2_SEMI, 12}, {P_OSC_MIX, 0.3f}, {P_AENV_D, 0.35f}, {P_AENV_S, 0},
                     {P_AENV_R, 0.3f}, {P_CUTOFF, 500}, {P_FLT_ENV, 3.5f}, {P_FENV_D, 0.2f}, {P_FENV_S, 0},
                     {P_DLY_MIX, 0.3f}, {P_VOLUME, 0.9f}, {P_REV_MIX, 0.25f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.4f}, END}},
    /* 6 */ {"Soft Keys", {{P_OSC1_WAVE, 2}, {P_OSC2_WAVE, 3}, {P_OSC2_SEMI, 12}, {P_OSC2_FINE, 3}, {P_AENV_D, 1.5f},
                         {P_AENV_S, 0.3f}, {P_AENV_R, 0.6f}, {P_CUTOFF, 3000}, {P_FLT_ENV, 0.5f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.6f}, {P_REV_MIX, 0.2f}, END}},
    /* 7 */ {"Sub Bass", {{P_OSC1_WAVE, 3}, {P_OSC2_WAVE, 2}, {P_OSC2_SEMI, 12}, {P_OSC2_FINE, 0}, {P_OSC_MIX, 0.25f},
                        {P_CUTOFF, 400}, {P_RESO, 0.1f}, {P_FLT_ENV, 1.0f}, {P_FENV_D, 0.15f}, {P_FENV_S, 0},
                        {P_AENV_D, 0.5f}, {P_AENV_S, 0.9f}, {P_AENV_R, 0.12f}, {P_DLY_MIX, 0}, {P_VOLUME, 0.95f}, END}},
    /* 8 */ {"Brass", {{P_OSC2_FINE, 9}, {P_CUTOFF, 600}, {P_RESO, 0.2f}, {P_FLT_ENV, 3.5f}, {P_FENV_A, 0.08f},
                     {P_FENV_D, 0.4f}, {P_FENV_S, 0.5f}, {P_FENV_R, 0.3f}, {P_AENV_A, 0.05f}, {P_AENV_S, 0.85f},
                     {P_AENV_R, 0.25f}, {P_DLY_MIX, 0.15f}, {P_VOLUME, 0.8f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.4f}, {P_REV_MIX, 0.2f}, END}},
    /* 9 */ {"Strings", {{P_OSC2_FINE, 15}, {P_CUTOFF, 2500}, {P_RESO, 0.05f}, {P_FLT_ENV, 0.5f}, {P_AENV_A, 0.4f},
                       {P_AENV_D, 0.5f}, {P_AENV_S, 0.9f}, {P_AENV_R, 0.9f}, {P_LFO_RATE, 5}, {P_LFO_PITCH, 0.08f},
                       {P_DLY_MIX, 0.25f}, {P_DLY_FB, 0.4f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.8f}, {P_REV_MIX, 0.3f}, {P_REV_SIZE, 0.7f}, END}},
    /* 10 */ {"Reso Sweep", {{P_OSC2_WAVE, 1}, {P_CUTOFF, 300}, {P_RESO, 0.75f}, {P_FLT_ENV, 0}, {P_LFO_RATE, 0.1f},
                           {P_LFO_FILTER, 2.5f}, {P_AENV_A, 0.8f}, {P_AENV_S, 1}, {P_AENV_R, 1.5f},
                           {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.55f}, {P_REV_MIX, 0.45f}, {P_REV_SIZE, 0.85f}, END}},
    /* 11 */ {"Glocke", {{P_OSC1_WAVE, 3}, {P_OSC2_WAVE, 3}, {P_OSC2_SEMI, 19}, {P_OSC2_FINE, 0}, {P_OSC_MIX, 0.35f},
                       {P_CUTOFF, 8000}, {P_FLT_ENV, 0}, {P_AENV_A, 0.001f}, {P_AENV_D, 1.8f}, {P_AENV_S, 0},
                       {P_AENV_R, 1.5f}, {P_VEL_SENS, 0.8f}, {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.4f}, {P_REV_MIX, 0.4f}, {P_REV_SIZE, 0.8f}, {P_REV_DAMP, 0.25f}, END}},
    /* 12 */ {"Chord Stab", {{P_OSC2_FINE, 10}, {P_CUTOFF, 700}, {P_RESO, 0.4f}, {P_FLT_ENV, 3}, {P_FENV_D, 0.15f},
                           {P_FENV_S, 0}, {P_AENV_D, 0.25f}, {P_AENV_S, 0}, {P_AENV_R, 0.2f}, {P_DLY_MIX, 0.3f},
                           {P_DLY_FB, 0.35f}, {P_DLY_TIME, 0.36f}, {P_VOLUME, 0.9f}, {P_REV_MIX, 0.25f}, {P_DRIVE, 0.15f}, END}},
    /* 13 */ {"Trance Saw", {{P_OSC2_FINE, 25}, {P_CUTOFF, 3500}, {P_RESO, 0.2f}, {P_FLT_ENV, 1}, {P_AENV_D, 0.3f},
                           {P_AENV_S, 0.8f}, {P_AENV_R, 0.4f}, {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.5f},
                           {P_DLY_TIME, 0.33f}, {P_VOLUME, 0.6f}, {P_CHORUS_MODE, 2}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.3f}, END}},
    /* 14 */ {"Wobble Bass", {{P_OSC2_WAVE, 1}, {P_OSC2_SEMI, -12}, {P_CUTOFF, 150}, {P_RESO, 0.6f}, {P_FLT_ENV, 0},
                            {P_LFO_WAVE, 1}, {P_LFO_RATE, 4}, {P_LFO_FILTER, 3}, {P_AENV_S, 1}, {P_AENV_R, 0.1f},
                            {P_DLY_MIX, 0}, {P_VOLUME, 0.85f}, {P_DRIVE, 0.4f}, END}},
    /* 15 */ {"Saw Bass", {{P_OSC2_SEMI, -12}, {P_OSC2_FINE, 5}, {P_CUTOFF, 500}, {P_RESO, 0.25f}, {P_FLT_ENV, 2},
                         {P_FENV_D, 0.25f}, {P_FENV_S, 0.1f}, {P_AENV_D, 0.3f}, {P_AENV_S, 0.6f}, {P_AENV_R, 0.1f},
                         {P_DLY_MIX, 0}, {P_VOLUME, 0.9f}, {P_DRIVE, 0.25f}, END}},
    /* 16 */ {"Orgel", {{P_OSC1_WAVE, 3}, {P_OSC2_WAVE, 1}, {P_OSC2_SEMI, 12}, {P_OSC2_FINE, 0}, {P_OSC_MIX, 0.3f},
                      {P_CUTOFF, 3000}, {P_FLT_ENV, 0}, {P_AENV_A, 0.005f}, {P_AENV_D, 0.1f}, {P_AENV_S, 1},
                      {P_AENV_R, 0.08f}, {P_LFO_RATE, 6}, {P_LFO_PITCH, 0.05f}, {P_DLY_MIX, 0.15f}, {P_CHORUS_MODE, 3}, {P_CHORUS_MIX, 0.5f}, {P_REV_MIX, 0.15f}, END}},
};

#define COUNT ((int)(sizeof(s_factory) / sizeof(s_factory[0])))

int preset_factory_count(void) { return COUNT; }

const char *preset_factory_name(int i) { return (i >= 0 && i < COUNT) ? s_factory[i].name : 0; }

bool preset_factory_apply(int i)
{
    if (i < 0 || i >= COUNT) return false;
    synth_reset_defaults();
    for (const pv_t *pv = s_factory[i].v; pv->id >= 0; pv++) synth_set_param(pv->id, pv->v);
    return true;
}
