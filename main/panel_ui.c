/*
 * Bedienoberfläche am Gerät (siehe panel_ui.h)
 *
 * Layout 240 x 240 (passt auch auf 240 x 320, dann mit mehr Abstand):
 *   Kopfzeile:  Seitennummer + Seitenname in Seitenfarbe
 *   Zeile 2:    Preset-Name, rechts Sequencer-Lauflicht
 *   8 Zeilen:   Reglernummer, Bezeichnung, Wert, Balken
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "panel_ui.h"
#include "synth.h"
#include "seq.h"

/* Sonderfunktionen neben normalen Parametern */
enum { SP_NONE = 1000, SP_PRESET, SP_PATTERN, SP_BPM, SP_SWING, SP_GATE };

typedef struct { const char *title; uint32_t color; int knob[PANEL_KNOBS]; const char *label[PANEL_KNOBS]; } page_t;

/* Seiten 1-3 hängen von der Engine ab, 4 (Effekte) und 5 (Preset & Seq) sind gleich */
#define C1 0xFF8A3D
#define C2 0x5AA2F0
#define C3 0x3CC08E
static const page_t s_eng_pages[NUM_ENGINES][3] = {
    [ENG_VA] = {
        {"OSZILLATOREN", C1, {P_OSC1_WAVE, P_OSC2_WAVE, P_OSC2_SEMI, P_OSC2_FINE, P_OSC_MIX, P_PW, P_NOISE, P_DRIVE}, {0}},
        {"FILTER", C2, {P_FLT_TYPE, P_CUTOFF, P_RESO, P_FLT_ENV, P_FENV_A, P_FENV_D, P_FENV_S, P_FENV_R},
         {0, 0, 0, 0, "Hüllkurve Attack", "Hüllkurve Decay", "Hüllkurve Sustain", "Hüllkurve Release"}},
        {"AMP & LFO", C3, {P_AENV_A, P_AENV_D, P_AENV_S, P_AENV_R, P_LFO_RATE, P_LFO_WAVE, P_LFO_PITCH, P_LFO_FILTER},
         {"Amp Attack", "Amp Decay", "Amp Sustain", "Amp Release", "LFO-Rate", "LFO-Form", 0, 0}},
    },
    [ENG_MONO] = {
        {"OSZILLATOREN", C1, {M_O1_RANGE, M_O1_WAVE, M_O2_RANGE, M_O2_FREQ, M_O2_WAVE, M_O3_RANGE, M_O3_FREQ, M_O3_WAVE}, {0}},
        {"MIXER & MOD", C2, {M_MIX1, M_MIX2, M_MIX3, M_NOISE, P_DRIVE, M_GLIDE_MODE, M_GLIDE, M_MODAMT},
         {"Pegel Osc 1", "Pegel Osc 2", "Pegel Osc 3", "Rauschen", "Overload", 0, 0, 0}},
        {"FILTER & ENV", C3, {M_CUTOFF, M_EMPH, M_CONTOUR, M_FA, M_FD, M_FS, M_AD, M_AS},
         {0, 0, 0, "Filter Attack", "Filter Decay", "Filter Sustain", "Lautstärke Decay", "Lautstärke Sustain"}},
    },
    [ENG_ACID] = {
        {"ACID BASS", C1, {A_WAVE, A_TUNE, A_CUTOFF, A_RESO, A_ENVMOD, A_DECAY, A_ACCENT, A_SLIDE}, {0}},
        {"PERFORMANCE", C2, {A_CUTOFF, A_RESO, A_ENVMOD, A_DECAY, A_ACCENT, P_DRIVE, P_DLY_MIX, P_DLY_FB},
         {0, 0, 0, 0, 0, "Distortion", "Delay-Anteil", "Delay-Feedback"}},
        {"MASTER", C3, {P_VOLUME, P_DRIVE, P_DLY_TIME, P_CHORUS_MODE, P_REV_MIX, P_REV_SIZE, P_BEND_RANGE, P_VEL_SENS},
         {0, "Distortion", "Delay-Zeit", 0, "Hall-Anteil", "Hall-Größe", 0, 0}},
    },
    [ENG_DCO] = {
        {"DCO", C1, {J_RANGE, J_SAW, J_PULSE, J_PW, J_PWM_SRC, J_SUB, J_NOISE, J_HPF}, {0}},
        {"FILTER", C2, {J_CUTOFF, J_RESO, J_ENV, J_ENV_POL, J_LFO_FLT, J_KEYTRACK, P_DRIVE, J_VCA},
         {0, 0, "Hüllkurve → Cutoff", "Hüllkurve Polarität", "LFO → Cutoff", 0, 0, 0}},
        {"ENV & LFO", C3, {J_A, J_D, J_S, J_R, J_LFO_RATE, J_LFO_DELAY, J_LFO_PITCH, P_VEL_SENS},
         {0, 0, 0, 0, "LFO-Rate", "LFO-Delay", 0, 0}},
    },
    [ENG_FM] = {
        {"FM PEGEL", C1, {FM_ALG, FM_FB, FM_OP(0, OP_LVL), FM_OP(1, OP_LVL), FM_OP(2, OP_LVL), FM_OP(3, OP_LVL), FM_VELMOD, FM_LFO_PITCH},
         {0, 0, "Op 1 Pegel", "Op 2 Pegel", "Op 3 Pegel", "Op 4 Pegel", "Velocity → Mod", "Vibrato"}},
        {"FM RATIOS", C2, {FM_OP(0, OP_RATIO), FM_OP(0, OP_FINE), FM_OP(1, OP_RATIO), FM_OP(1, OP_FINE),
                           FM_OP(2, OP_RATIO), FM_OP(2, OP_FINE), FM_OP(3, OP_RATIO), FM_OP(3, OP_FINE)},
         {"Op 1 Ratio", "Op 1 Fein", "Op 2 Ratio", "Op 2 Fein", "Op 3 Ratio", "Op 3 Fein", "Op 4 Ratio", "Op 4 Fein"}},
        {"FM ENV 1+2", C3, {FM_OP(0, OP_A), FM_OP(0, OP_D), FM_OP(0, OP_S), FM_OP(0, OP_R),
                            FM_OP(1, OP_A), FM_OP(1, OP_D), FM_OP(1, OP_S), FM_OP(1, OP_R)},
         {"Op 1 Attack", "Op 1 Decay", "Op 1 Sustain", "Op 1 Release", "Op 2 Attack", "Op 2 Decay", "Op 2 Sustain", "Op 2 Release"}},
    },
    [ENG_DRUM] = {
        {"KICK & SNARE", C1, {D_KICK_TUNE, D_KICK_DECAY, D_KICK_PUNCH, D_KICK_CLICK, D_SN_TUNE, D_SN_DECAY, D_SN_SNAPPY, D_SN_NDECAY},
         {"Kick Tune", "Kick Decay", "Kick Punch", "Kick Klick", "Snare Tune", "Snare Decay", "Snare Snappy", "Snare Rauschen"}},
        {"HATS & CLAP", C2, {D_HH_TUNE, D_HH_TONE, D_CH_DECAY, D_OH_DECAY, D_CY_DECAY, D_CP_TONE, D_CP_DECAY, D_TOM_TUNE},
         {"Hat Tune", "Hat Klang", "Hat zu Decay", "Hat offen Decay", 0, 0, 0, "Tom Tune"}},
        {"DRUM MIXER", C3, {D_KICK_LVL, D_SN_LVL, D_CP_LVL, D_TOM_LVL, D_HH_LVL, D_CY_LVL, D_RIM_LVL, D_CB_LVL},
         {"Kick", "Snare", "Clap", "Toms", "Hi-Hats", "Becken", 0, 0}},
    },
    [ENG_STR] = {
        {"REGISTER", C1, {ST_16, ST_8, ST_4, ST_WAVE, ST_TONE, ST_ATTACK, ST_RELEASE, ST_VIBRATO}, {0}},
        {"ENSEMBLE", C2, {ST_ENSEMBLE, ST_PHASER, ST_PH_RATE, ST_PH_FB, P_CHORUS_MODE, P_CHORUS_MIX, P_REV_MIX, P_REV_SIZE},
         {0, 0, 0, 0, 0, 0, "Hall-Anteil", "Hall-Größe"}},
        {"MASTER", C3, {P_VOLUME, P_DRIVE, P_DLY_TIME, P_DLY_FB, P_DLY_MIX, P_REV_DAMP, P_BEND_RANGE, P_VEL_SENS},
         {0, 0, "Delay-Zeit", "Delay-Feedback", "Delay-Anteil", "Hall-Dämpfung", 0, 0}},
    },
    [ENG_WT] = {
        {"WAVETABLE", C1, {WT_TABLE, WT_POS, WT_ENV_POS, WT_LFO_POS, WT_LFO_RATE, WT_DETUNE, WT_SUB, WT_CUTOFF},
         {0, 0, "Hüllk. → Position", 0, 0, 0, 0, 0}},
        {"FILTER & MOD", C2, {WT_RESO, WT_FLT_ENV, WT_KEYTRACK, WT_MA, WT_MD, WT_MS, WT_MR, P_DRIVE},
         {0, 0, 0, "Mod Attack", "Mod Decay", "Mod Sustain", "Mod Release", 0}},
        {"AMP", C3, {WT_AA, WT_AD, WT_AS, WT_AR, P_VOLUME, P_VEL_SENS, P_CHORUS_MODE, P_REV_MIX},
         {"Amp Attack", "Amp Decay", "Amp Sustain", "Amp Release", 0, 0, 0, "Hall-Anteil"}},
    },
    [ENG_MACRO] = {
        {"MACRO OSC", C1, {MC_MODEL, MC_HARM, MC_TIMBRE, MC_MORPH, MC_ENV_TIMBRE, MC_ENV_MORPH, MC_DECAY, MC_LPG_COLOR},
         {0, 0, 0, 0, "Hüllk. → Timbre", "Hüllk. → Morph", 0, "LPG-Farbe"}},
        {"MODULATION", C2, {MC_SUSTAIN, MC_LFO_RATE, MC_LFO_TIMBRE, P_DRIVE, P_CHORUS_MODE, P_CHORUS_MIX, P_DLY_MIX, P_REV_MIX},
         {0, 0, 0, 0, 0, 0, "Delay-Anteil", "Hall-Anteil"}},
        {"MASTER", C3, {P_VOLUME, P_VEL_SENS, P_BEND_RANGE, P_DLY_TIME, P_DLY_FB, P_REV_SIZE, P_REV_DAMP, P_CHORUS_MIX},
         {0, 0, 0, "Delay-Zeit", "Delay-Feedback", "Hall-Größe", "Hall-Dämpfung", 0}},
    },
    [ENG_PLUCK] = {
        {"PHYS. MODELL", C1, {PL_MODEL, PL_DECAY, PL_BRIGHT, PL_STRUCT, PL_HARD, PL_POSITION, PL_DAMP, PL_TREMOLO}, {0}},
        {"EFFEKTE", C2, {P_CHORUS_MODE, P_CHORUS_MIX, P_DLY_TIME, P_DLY_FB, P_DLY_MIX, P_REV_SIZE, P_REV_DAMP, P_REV_MIX},
         {0, 0, "Delay-Zeit", "Delay-Feedback", "Delay-Anteil", "Hall-Größe", "Hall-Dämpfung", "Hall-Anteil"}},
        {"MASTER", C3, {P_VOLUME, P_VEL_SENS, P_DRIVE, P_BEND_RANGE, PL_MODEL, PL_DECAY, PL_BRIGHT, PL_HARD}, {0}},
    },
    [ENG_ORGAN] = {
        {"ZUGRIEGEL", C1, {OR_D1, OR_D1 + 1, OR_D1 + 2, OR_D1 + 3, OR_D1 + 4, OR_D1 + 5, OR_D1 + 6, OR_D1 + 7}, {0}},
        {"PERC & ROTOR", C2, {OR_D1 + 8, OR_PERC, OR_PERC_FAST, OR_PERC_LVL, OR_CLICK, OR_LESLIE, OR_LESLIE_MIX, P_DRIVE},
         {0, 0, "Percussion-Abklingen", 0, 0, 0, 0, "Übersteuerung"}},
        {"MASTER", C3, {P_VOLUME, P_REV_MIX, P_REV_SIZE, P_CHORUS_MODE, P_CHORUS_MIX, P_DLY_MIX, P_BEND_RANGE, P_VEL_SENS},
         {0, "Hall-Anteil", "Hall-Größe", 0, 0, "Delay-Anteil", 0, 0}},
    },
    [ENG_CHIP] = {
        {"CHIP OSC", C1, {CH_WAVE, CH_PW, CH_PWM_RATE, CH_PWM_DEPTH, CH_A, CH_D, CH_S, CH_R}, {0}},
        {"FILTER & ARP", C2, {CH_FLT, CH_CUTOFF, CH_RESO, CH_ARP, CH_ARP_RATE, CH_VIB, CH_VIB_DELAY, P_DLY_MIX},
         {0, 0, 0, 0, 0, 0, 0, "Delay-Anteil"}},
        {"LO-FI", C3, {CH_BITS, CH_DOWNSAMPLE, P_VOLUME, P_DRIVE, P_DLY_TIME, P_DLY_FB, P_REV_MIX, P_VEL_SENS},
         {0, 0, 0, 0, "Delay-Zeit", "Delay-Feedback", "Hall-Anteil", 0}},
    },
    [ENG_AMB] = {
        {"DRONE", C1, {AM_WAVE, AM_DENSITY, AM_DETUNE, AM_STACK, AM_DRIFT, AM_MOTION, AM_FLT_MOD, AM_DRONE_LVL}, {0}},
        {"FILTER & RAUM", C2, {AM_CUTOFF, AM_RESO, AM_NOISE, AM_COMB, AM_ATTACK, AM_RELEASE, AM_HOLD, AM_SHIMMER}, {0}},
        {"GENERATIV", C3, {AM_GEN, AM_SCALE, AM_GEN_RANGE, AM_GEN_LEN, AM_GEN_BRIGHT, AM_GEN_LVL, P_REV_MIX, P_VOLUME},
         {0, 0, 0, 0, 0, 0, "Hall-Anteil", 0}},
    },
    [ENG_MOD] = {
        {"MODUL 1-4", C1, {MOD_P(0, MOD_K1), MOD_P(0, MOD_K2), MOD_P(1, MOD_K1), MOD_P(1, MOD_K2), MOD_P(2, MOD_K1), MOD_P(2, MOD_K2), MOD_P(3, MOD_K1), MOD_P(3, MOD_K2)},
         {"M1 Regler 1", "M1 Regler 2", "M2 Regler 1", "M2 Regler 2", "M3 Regler 1", "M3 Regler 2", "M4 Regler 1", "M4 Regler 2"}},
        {"MODUL 5-8", C2, {MOD_P(4, MOD_K1), MOD_P(4, MOD_K2), MOD_P(5, MOD_K1), MOD_P(5, MOD_K2), MOD_P(6, MOD_K1), MOD_P(6, MOD_K2), MOD_P(7, MOD_K1), MOD_P(7, MOD_K2)},
         {"M5 Regler 1", "M5 Regler 2", "M6 Regler 1", "M6 Regler 2", "M7 Regler 1", "M7 Regler 2", "M8 Regler 1", "M8 Regler 2"}},
        {"REGLER 3 & AUSGANG", C3, {MOD_P(0, MOD_K3), MOD_P(1, MOD_K3), MOD_P(2, MOD_K3), MOD_P(3, MOD_K3), MOD_P(4, MOD_K3), MOD_REL, MOD_LEVEL, P_REV_MIX},
         {"M1 Regler 3", "M2 Regler 3", "M3 Regler 3", "M4 Regler 3", "M5 Regler 3", "Release", "Pegel", "Hall-Anteil"}},
    },
};
static const page_t s_fx_page =
    {"EFFEKTE", 0xA078F0, {P_CHORUS_MODE, P_CHORUS_MIX, P_DLY_TIME, P_DLY_FB, P_DLY_MIX, P_REV_SIZE, P_REV_DAMP, P_REV_MIX},
     {"Chorus", "Chorus-Anteil", "Delay-Zeit", "Delay-Feedback", "Delay-Anteil", "Hall-Größe", "Hall-Dämpfung", "Hall-Anteil"}};
static const page_t s_seq_page =
    {"PRESET & SEQ", 0xE6BE50, {SP_PRESET, SP_PATTERN, SP_BPM, SP_SWING, SP_GATE, P_VOLUME, P_ENGINE, P_VEL_SENS}, {0}};

static const page_t *page_get(int i)
{
    if (i == 3) return &s_fx_page;
    if (i == 4) return &s_seq_page;
    int e = (int)synth_get_param(P_ENGINE);
    if (e < 0 || e >= NUM_ENGINES) e = 0;
    return &s_eng_pages[e][i < 0 ? 0 : i > 2 ? 2 : i];
}

static panel_hooks_t s_h;
static int      s_page;
static bool     s_fine;
static uint32_t s_now, s_touch_ms[PANEL_KNOBS];
static int      s_touched = -1;
/* Preset/Pattern-Auswahl wird erst nach kurzer Pause geladen */
static int      s_sel_preset = -1, s_sel_pattern = -1;
static uint32_t s_sel_ms;
static uint32_t s_msg_until;
static char     s_msg[48];

static uint16_t c565(uint32_t rgb) { return RGB565((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255); }

void panel_init(const panel_hooks_t *hooks) { s_h = *hooks; }
int  panel_page(void) { return s_page; }
void panel_set_fine(bool fine) { s_fine = fine; }

static void flash(const char *m) { snprintf(s_msg, sizeof(s_msg), "%s", m); s_msg_until = s_now + 1200; }

/* ------------------------------------------------------------------ */
/* Werte ändern                                                        */
/* ------------------------------------------------------------------ */
static float to_norm(const param_def_t *d, float v)
{
    if (d->curve == CURVE_LOG) return logf(v / d->min) / logf(d->max / d->min);
    return (v - d->min) / (d->max - d->min);
}

static float from_norm(const param_def_t *d, float n)
{
    if (n < 0.f) n = 0.f;
    if (n > 1.f) n = 1.f;
    if (d->curve == CURVE_LOG) return d->min * powf(d->max / d->min, n);
    return d->min + n * (d->max - d->min);
}

static int next_slot(int cur, int dir, int count, bool (*name)(int, char *, int))
{
    char tmp[4];
    int s = cur;
    for (int i = 0; i < count; i++) {
        s = (s + dir + count) % count;
        if (name(s, tmp, sizeof(tmp))) return s;
    }
    return cur;
}

void panel_encoder(int knob, int detents)
{
    if (knob < 0 || knob >= PANEL_KNOBS || detents == 0) return;
    s_touch_ms[knob] = s_now;
    s_touched = knob;
    int id = page_get(s_page)->knob[knob];
    /* schnelles Drehen beschleunigt */
    float accel = (abs(detents) >= 3) ? 4.f : 1.f;

    if (id < NUM_PARAMS) {
        const param_def_t *d = synth_param_def(id);
        float v = synth_get_param(id);
        if (d->step >= 1.f) {
            v += (float)detents * d->step;
        } else {
            float step = s_fine ? 0.002f : 0.01f;
            v = from_norm(d, to_norm(d, v) + (float)detents * step * accel);
        }
        synth_set_param(id, v);
        return;
    }
    const seq_pattern_t *p = seq_get();
    int dir = detents > 0 ? 1 : -1;
    switch (id) {
    case SP_PRESET: {
        int base = s_sel_preset >= 0 ? s_sel_preset : s_h.current_preset();
        for (int i = 0; i < abs(detents); i++) base = next_slot(base, dir, s_h.preset_slots, s_h.preset_name);
        s_sel_preset = base; s_sel_ms = s_now;
        break;
    }
    case SP_PATTERN: {
        int base = s_sel_pattern >= 0 ? s_sel_pattern : s_h.current_pattern();
        for (int i = 0; i < abs(detents); i++) base = next_slot(base, dir, s_h.pattern_slots, s_h.pattern_name);
        s_sel_pattern = base; s_sel_ms = s_now;
        break;
    }
    case SP_BPM:   seq_set_bpm(p->bpm + (float)detents * (s_fine ? 0.1f : 1.f) * accel); break;
    case SP_SWING: seq_set_swing(p->swing + (float)detents * 0.01f); break;
    case SP_GATE:  seq_set_gate(p->gate + (float)detents * 0.01f); break;
    default: break;
    }
}

void panel_button(int knob)
{
    char m[48];
    if (knob >= 0 && knob < PANEL_PAGES) {
        s_page = knob;
        s_touched = -1;
        return;
    }
    if (knob == 5 || knob == 6) {
        int s = next_slot(s_h.current_preset(), knob == 5 ? -1 : 1, s_h.preset_slots, s_h.preset_name);
        if (s_h.load_preset(s)) {
            char n[24] = "";
            s_h.preset_name(s, n, sizeof(n));
            snprintf(m, sizeof(m), "%02d %s", s + 1, n);
            flash(m);
        }
        return;
    }
    if (knob == 7) {
        bool play = !seq_is_playing();
        seq_play(play);
        flash(play ? "Sequencer Start" : "Sequencer Stop");
    }
}

void panel_tick(uint32_t now_ms)
{
    s_now = now_ms;
    /* Preset/Pattern 400 ms nach dem letzten Drehen laden */
    if ((s_sel_preset >= 0 || s_sel_pattern >= 0) && now_ms - s_sel_ms > 400) {
        if (s_sel_preset >= 0 && s_sel_preset != s_h.current_preset()) s_h.load_preset(s_sel_preset);
        if (s_sel_pattern >= 0 && s_sel_pattern != s_h.current_pattern()) s_h.load_pattern(s_sel_pattern);
        s_sel_preset = s_sel_pattern = -1;
    }
    if (s_touched >= 0 && now_ms - s_touch_ms[s_touched] > 2500) s_touched = -1;
}

/* ------------------------------------------------------------------ */
/* Anzeige                                                             */
/* ------------------------------------------------------------------ */
static void fmt_param(int id, char *out, int len)
{
    const param_def_t *d = synth_param_def(id);
    float v = synth_get_param(id);
    if (d->curve == CURVE_ENUM) {
        int idx = (int)lroundf(v - d->min), i = 0;
        const char *o = d->options;
        while (i < idx && (o = strchr(o, '|'))) { o++; i++; }
        const char *e = o ? strchr(o, '|') : NULL;
        int n = o ? (e ? (int)(e - o) : (int)strlen(o)) : 0;
        if (n >= len) n = len - 1;
        memcpy(out, o ? o : "", n);
        out[n] = 0;
        return;
    }
    if (!strcmp(d->unit, "Hz")) {
        if (v >= 1000.f) snprintf(out, len, "%.2f kHz", v / 1000.f);
        else if (v < 10.f) snprintf(out, len, "%.2f Hz", v);
        else snprintf(out, len, "%.0f Hz", v);
    } else if (!strcmp(d->unit, "s")) {
        if (v < 1.f) snprintf(out, len, "%.0f ms", v * 1000.f);
        else snprintf(out, len, "%.2f s", v);
    } else if (!strcmp(d->unit, "%")) {
        snprintf(out, len, "%.0f %%", v * 100.f);
    } else if (!strcmp(d->unit, "st") || !strcmp(d->unit, "ct")) {
        if (d->step >= 1.f) snprintf(out, len, "%s%.0f %s", (v > 0 && d->min < 0) ? "+" : "", v, d->unit);
        else snprintf(out, len, "%.2f %s", v, d->unit);
    } else if (!strcmp(d->unit, "oct")) {
        snprintf(out, len, "%s%.1f Okt", (v > 0 && d->min < 0) ? "+" : "", v);
    } else if (d->step >= 1.f) {
        snprintf(out, len, "%.0f", v);
    } else {
        snprintf(out, len, "%.2f", v);
    }
    for (char *c = out; *c; c++) if (*c == '.') *c = ',';   /* deutsches Komma */
}

static void knob_text(int id, char *label, int llen, char *val, int vlen, float *norm)
{
    char tmp[24];
    const seq_pattern_t *p = seq_get();
    *norm = -1.f;
    if (id < NUM_PARAMS) {
        const param_def_t *d = synth_param_def(id);
        snprintf(label, llen, "%s", d->label);
        fmt_param(id, val, vlen);
        *norm = to_norm(d, synth_get_param(id));
        return;
    }
    switch (id) {
    case SP_PRESET: {
        int s = s_sel_preset >= 0 ? s_sel_preset : s_h.current_preset();
        snprintf(label, llen, "Preset");
        if (s >= 0 && s_h.preset_name(s, tmp, sizeof(tmp))) snprintf(val, vlen, "%02d %s", s + 1, tmp);
        else snprintf(val, vlen, "–");
        break;
    }
    case SP_PATTERN: {
        int s = s_sel_pattern >= 0 ? s_sel_pattern : s_h.current_pattern();
        snprintf(label, llen, "Pattern");
        if (s >= 0 && s_h.pattern_name(s, tmp, sizeof(tmp))) snprintf(val, vlen, "%02d %s", s + 1, tmp);
        else snprintf(val, vlen, "–");
        break;
    }
    case SP_BPM:   snprintf(label, llen, "Tempo"); snprintf(val, vlen, "%.0f BPM", p->bpm); *norm = (p->bpm - 40.f) / 200.f; break;
    case SP_SWING: snprintf(label, llen, "Swing"); snprintf(val, vlen, "%.0f %%", p->swing * 100.f); *norm = p->swing * 2.f; break;
    case SP_GATE:  snprintf(label, llen, "Gate");  snprintf(val, vlen, "%.0f %%", p->gate * 100.f); *norm = p->gate; break;
    default: label[0] = val[0] = 0; break;
    }
}

uint32_t panel_render(gfx_t *g)
{
    const page_t *pg = page_get(s_page);
    const uint16_t bg = RGB565(16, 18, 22), fg = RGB565(235, 235, 232), mut = RGB565(130, 134, 142);
    const uint16_t accent = c565(pg->color), line = RGB565(44, 48, 56);
    char buf[48], label[32], val[48];

    gfx_fill(g, bg);

    /* Kopfzeile */
    gfx_rect(g, 0, 0, g->w, 28, accent);
    snprintf(buf, sizeof(buf), "%d", s_page + 1);
    gfx_rect(g, 4, 4, 20, 20, bg);
    gfx_text(g, &font_bold, 14, 4, buf, accent, ALIGN_CENTER);
    gfx_text(g, &font_bold, 30, 4, pg->title, bg, ALIGN_LEFT);
    static const char *const eng_tag[NUM_ENGINES] = {"VA", "MONO", "ACID", "DCO", "FM", "DRUM", "STR", "WT", "MACRO", "PHYS", "ORGEL", "CHIP", "AMB", "MOD"};
    int et = (int)synth_get_param(P_ENGINE);
    const char *tag = s_fine ? "FEIN" : eng_tag[(et >= 0 && et < NUM_ENGINES) ? et : 0];
    if (30 + gfx_text_width(&font_bold, pg->title) + 10 + gfx_text_width(&font_small, tag) <= g->w - 6)
        gfx_text(g, &font_small, g->w - 6, 7, tag, bg, ALIGN_RIGHT);

    /* Zeile 2: Preset + Sequencer */
    int pr = s_h.current_preset();
    char name[24] = "";
    if (pr >= 0) s_h.preset_name(pr, name, sizeof(name));
    snprintf(buf, sizeof(buf), "%02d %s", pr + 1, name);
    gfx_text(g, &font_small, 6, 31, buf, fg, ALIGN_LEFT);
    int step = seq_current_step(), len = seq_get()->length;
    /* Schrittanzeige: 16 Felder; bei längeren Patterns 32 schmale (gleiche Gesamtbreite) */
    int nshow = len > 16 ? SEQ_STEPS : 16, pitch = nshow > 16 ? 3 : 6;
    for (int i = 0; i < nshow; i++) {
        int x = g->w - 6 - (nshow - i) * pitch;
        uint16_t c = (i >= len) ? bg : (i == step ? accent : (step >= 0 ? line : RGB565(30, 33, 39)));
        gfx_rect(g, x, 36, pitch - 1, 7, c);
    }

    /* 8 Regler */
    int top = 50, rowh = (g->h - top) / PANEL_KNOBS;
    for (int k = 0; k < PANEL_KNOBS; k++) {
        int y = top + k * rowh;
        float norm;
        knob_text(pg->knob[k], label, sizeof(label), val, sizeof(val), &norm);
        if (pg->label[k]) snprintf(label, sizeof(label), "%s", pg->label[k]);
        bool hot = (k == s_touched);
        if (hot) gfx_rect(g, 0, y, g->w, rowh - 1, RGB565(34, 38, 46));
        snprintf(buf, sizeof(buf), "%d", k + 1);
        gfx_text(g, &font_small, 10, y + 2, buf, hot ? accent : mut, ALIGN_CENTER);
        gfx_text(g, &font_small, 22, y + 2, label, hot ? fg : RGB565(200, 202, 206), ALIGN_LEFT);
        gfx_text(g, hot ? &font_bold : &font_small, g->w - 6, y + (hot ? 1 : 2), val, hot ? accent : fg, ALIGN_RIGHT);
        int bw = g->w - 28;
        gfx_rect(g, 22, y + rowh - 4, bw, 2, line);
        if (norm >= 0.f) gfx_rect(g, 22, y + rowh - 4, (int)(bw * (norm > 1.f ? 1.f : norm)), 2, hot ? accent : mut);
    }

    /* kurze Meldung (Preset geladen, Start/Stop) */
    if (s_now < s_msg_until) {
        int w = gfx_text_width(&font_bold, s_msg) + 24, x = (g->w - w) / 2, y = g->h / 2 - 18;
        gfx_rect(g, x, y, w, 36, accent);
        gfx_text(g, &font_bold, g->w / 2, y + 8, s_msg, bg, ALIGN_CENTER);
    }

    /* Prüfsumme (nur neu senden, wenn sich etwas geändert hat) */
    uint32_t h = 2166136261u;
    for (int i = 0; i < g->w * g->h; i += 3) h = (h ^ g->px[i]) * 16777619u;
    return h;
}

void panel_leds(uint32_t rgb[9])
{
    uint32_t c = page_get(s_page)->color;
    uint32_t dim = ((c >> 16 & 255) / 10) << 16 | ((c >> 8 & 255) / 10) << 8 | ((c & 255) / 10);
    uint32_t mid = ((c >> 16 & 255) / 4) << 16 | ((c >> 8 & 255) / 4) << 8 | ((c & 255) / 4);
    for (int k = 0; k < PANEL_KNOBS; k++) rgb[k] = (k == s_touched) ? mid : dim;
    /* Lauflicht: bei laufendem Sequencer blinkt LED (Schritt % 8) kurz */
    int st = seq_current_step();
    if (st >= 0) rgb[st % 8] = 0x303030;
    rgb[8] = s_fine ? 0x202020 : 0;
}
