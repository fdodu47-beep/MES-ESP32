/*
 * Bedienoberfläche am Gerät (siehe panel_ui.h)
 *
 * Layout 240 x 240 (passt auch auf 240 x 320, dann mit mehr Abstand), hoher Kontrast:
 *   Kopfzeile:  Seitennummer + Seitenname in Seitenfarbe, rechts Engine bzw. FEIN
 *   Liste:      Preset-Name + Sequencer-Lauflicht, 8 Zeilen mit Nummer, Bezeichnung, Wert (fett), Balken
 *   Großansicht beim Drehen (2,5 s): Bezeichnung, Wert in 44-px-Schrift, dicker Balken,
 *               darunter alle 8 Regler als Säulen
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

/* ------------------------------------------------------------------ */
/* Zustand für eigene Oberflächen (Touch-UI)                           */
/* ------------------------------------------------------------------ */
void panel_set_page(int page)
{
    if (page < 0 || page >= PANEL_PAGES) return;
    s_page = page;
    s_touched = -1;
}
bool        panel_fine(void) { return s_fine; }
const char *panel_page_title(int page) { return page_get(page)->title; }
uint32_t    panel_page_color(int page) { return page_get(page)->color; }
int         panel_knob_param(int knob) { return (knob >= 0 && knob < PANEL_KNOBS) ? page_get(s_page)->knob[knob] : SP_NONE; }
bool panel_knob_stepped(int knob)
{
    int id = panel_knob_param(knob);
    if (id < NUM_PARAMS) return synth_param_def(id)->step >= 1.f;
    return id == SP_PRESET || id == SP_PATTERN;
}
void panel_knob_info(int knob, char *label, int llen, char *val, int vlen, float *norm)
{
    const page_t *pg = page_get(s_page);
    if (knob < 0 || knob >= PANEL_KNOBS) { label[0] = val[0] = 0; *norm = -1.f; return; }
    knob_text(pg->knob[knob], label, llen, val, vlen, norm);
    if (pg->label[knob]) snprintf(label, llen, "%s", pg->label[knob]);
}
int         panel_active_knob(void) { return s_touched; }
const char *panel_message(void) { return s_now < s_msg_until ? s_msg : NULL; }

/* Text auf maxw Pixel kürzen (mit "…") */
static const char *fit(const gfx_font_t *f, const char *s, int maxw, char *buf, int len)
{
    if (gfx_text_width(f, s) <= maxw) return s;
    snprintf(buf, len, "%s", s);
    int n = (int)strlen(buf);
    while (n > 0) {
        do n--; while (n > 0 && ((unsigned char)buf[n] & 0xC0) == 0x80);   /* UTF-8 */
        strcpy(buf + n, "…");
        if (gfx_text_width(f, buf) <= maxw) break;
    }
    return buf;
}

static float clamp01(float v) { return v < 0.f ? 0.f : v > 1.f ? 1.f : v; }

/* Kopfzeile: Seitennummer, Seitenname, Engine bzw. FEIN */
static void draw_header(gfx_t *g, const page_t *pg, uint16_t bg, uint16_t accent)
{
    char buf[16], t[32];
    gfx_rect(g, 0, 0, g->w, 30, accent);
    snprintf(buf, sizeof(buf), "%d", s_page + 1);
    gfx_rect(g, 4, 4, 22, 22, bg);
    gfx_text(g, &font_bold, 15, 5, buf, accent, ALIGN_CENTER);
    static const char *const eng_tag[NUM_ENGINES] = {"VA", "MONO", "ACID", "DCO", "FM", "DRUM", "STR", "WT", "MACRO", "PHYS", "ORGEL", "CHIP", "AMB", "MOD"};
    int et = (int)synth_get_param(P_ENGINE);
    const char *tag = s_fine ? "FEIN" : eng_tag[(et >= 0 && et < NUM_ENGINES) ? et : 0];
    int tw = gfx_text_width(&font_bold, tag);
    gfx_text(g, &font_bold, 32, 5, fit(&font_bold, pg->title, g->w - 32 - tw - 14, t, sizeof(t)), bg, ALIGN_LEFT);
    gfx_text(g, &font_bold, g->w - 6, 5, tag, bg, ALIGN_RIGHT);
}

/* Großansicht des gerade gedrehten Reglers + Übersicht aller 8 Regler */
static void draw_focus(gfx_t *g, const page_t *pg, uint16_t fg, uint16_t mut, uint16_t accent, uint16_t track)
{
    char label[32], val[48], t[48], num[12];
    float norm;
    int k = s_touched;
    knob_text(pg->knob[k], label, sizeof(label), val, sizeof(val), &norm);
    if (pg->label[k]) snprintf(label, sizeof(label), "%s", pg->label[k]);

    /* Reglernummer + Bezeichnung */
    snprintf(num, sizeof(num), "%d", k + 1);
    gfx_rect(g, 6, 38, 24, 24, accent);
    gfx_text(g, &font_bold, 18, 40, num, RGB565(16, 18, 22), ALIGN_CENTER);
    gfx_text(g, &font_bold, 38, 40, fit(&font_bold, label, g->w - 44, t, sizeof(t)), fg, ALIGN_LEFT);

    /* Wert so groß wie möglich */
    const gfx_font_t *vf = &font_huge;
    if (gfx_text_width(vf, val) > g->w - 12) vf = &font_big;
    if (gfx_text_width(vf, val) > g->w - 12) vf = &font_bold;
    int vy = 72 + (font_huge.height - vf->height) / 2;
    gfx_text(g, vf, g->w / 2, vy, fit(vf, val, g->w - 12, t, sizeof(t)), accent, ALIGN_CENTER);

    /* dicker Balken */
    int by = 132, bw = g->w - 24;
    gfx_rect(g, 12, by, bw, 14, track);
    if (norm >= 0.f) gfx_rect(g, 12, by, (int)(bw * clamp01(norm)), 14, accent);

    /* Übersicht: 8 Säulen */
    int top = 160, colw = g->w / PANEL_KNOBS, bh = g->h - top - 24;
    for (int i = 0; i < PANEL_KNOBS; i++) {
        float n;
        char l2[32], v2[48];
        knob_text(pg->knob[i], l2, sizeof(l2), v2, sizeof(v2), &n);
        int x = i * colw + 6, w = colw - 12;
        bool hot = i == k;
        gfx_rect(g, x, top, w, bh, track);
        if (n >= 0.f) {
            int h = (int)(bh * clamp01(n));
            gfx_rect(g, x, top + bh - h, w, h, hot ? accent : mut);
        }
        snprintf(num, sizeof(num), "%d", i + 1);
        gfx_text(g, &font_bold, x + w / 2, g->h - 22, num, hot ? accent : fg, ALIGN_CENTER);
    }
}

/* Liste aller 8 Regler: Nummer, Bezeichnung, Wert (fett), Balken */
static void draw_list(gfx_t *g, const page_t *pg, uint16_t bg, uint16_t fg, uint16_t mut, uint16_t accent, uint16_t track)
{
    char buf[48], label[32], val[48], t[48];
    /* Zeile 2: Preset + Sequencer */
    int pr = s_h.current_preset();
    char name[24] = "";
    if (pr >= 0) s_h.preset_name(pr, name, sizeof(name));
    snprintf(buf, sizeof(buf), "%02d %s", pr + 1, name);
    int step = seq_current_step(), len = seq_get()->length;
    int nshow = len > 16 ? SEQ_STEPS : 16, pitch = nshow > 16 ? 3 : 5;
    int sx = g->w - 6 - nshow * pitch;
    gfx_text(g, &font_bold, 6, 33, fit(&font_bold, buf, sx - 12, t, sizeof(t)), fg, ALIGN_LEFT);
    for (int i = 0; i < nshow; i++) {
        int x = sx + i * pitch;
        uint16_t c = (i >= len) ? bg : (i == step ? accent : (step >= 0 ? mut : track));
        gfx_rect(g, x, 39, pitch - 1, 9, c);
    }

    int top = 56, rowh = (g->h - top) / PANEL_KNOBS;
    for (int k = 0; k < PANEL_KNOBS; k++) {
        int y = top + k * rowh;
        float norm;
        knob_text(pg->knob[k], label, sizeof(label), val, sizeof(val), &norm);
        if (pg->label[k]) snprintf(label, sizeof(label), "%s", pg->label[k]);
        snprintf(buf, sizeof(buf), "%d", k + 1);
        gfx_text(g, &font_bold, 9, y, buf, accent, ALIGN_CENTER);
        char vb[48];
        const char *vs = fit(&font_bold, val, 120, vb, sizeof(vb));
        int vw = gfx_text_width(&font_bold, vs);
        gfx_text(g, &font_bold, g->w - 4, y, vs, fg, ALIGN_RIGHT);
        gfx_text(g, &font_bold, 22, y, fit(&font_bold, label, g->w - 22 - vw - 10, t, sizeof(t)), RGB565(200, 204, 210), ALIGN_LEFT);
        int bw = g->w - 26;
        gfx_rect(g, 22, y + rowh - 2, bw, 2, track);
        if (norm >= 0.f) gfx_rect(g, 22, y + rowh - 2, (int)(bw * clamp01(norm)), 2, accent);
    }
}

uint32_t panel_render(gfx_t *g)
{
    const page_t *pg = page_get(s_page);
    /* hoher Kontrast: fast schwarzer Grund, weiße Schrift, kräftige Seitenfarbe */
    const uint16_t bg = RGB565(0, 0, 0), fg = RGB565(255, 255, 255), mut = RGB565(150, 154, 160);
    const uint16_t accent = c565(pg->color), track = RGB565(50, 54, 62);

    gfx_fill(g, bg);
    draw_header(g, pg, bg, accent);
    if (s_touched >= 0) draw_focus(g, pg, fg, mut, accent, track);
    else draw_list(g, pg, bg, fg, mut, accent, track);

    /* kurze Meldung (Preset geladen, Start/Stop) */
    if (s_now < s_msg_until) {
        char t[48];
        const gfx_font_t *mf = gfx_text_width(&font_big, s_msg) <= g->w - 28 ? &font_big : &font_bold;
        const char *m = fit(mf, s_msg, g->w - 28, t, sizeof(t));
        int w = gfx_text_width(mf, m) + 24, x = (g->w - w) / 2, y = g->h / 2 - 24;
        gfx_rect(g, x - 2, y - 2, w + 4, 52, bg);
        gfx_rect(g, x, y, w, 48, accent);
        gfx_text(g, mf, g->w / 2, y + 24 - mf->height / 2, m, bg, ALIGN_CENTER);
    }

    /* Prüfsumme (nur neu senden, wenn sich etwas geändert hat) */
    uint32_t h = 2166136261u;
    for (int i = 0; i < g->w * g->h; i += 3) h = (h ^ g->px[i]) * 16777619u;
    return h;
}

/* Balken im 100er-Raster: x, y (von oben), Länge; Höhe 11 – wie case/doeklong_logo.scad und docs/doeklong-logo.svg */
static const uint8_t LOGO_BARS[4][3] = { {18, 18, 34}, {18, 36, 48}, {18, 54, 56}, {18, 72, 64} };
#define LOGO_ORANGE RGB565(0xF2, 0x8C, 0x28)

void panel_draw_logo(gfx_t *g, int x, int y, int size, uint16_t ink, uint16_t hole)
{
    gfx_rrect(g, x, y, size, size, size / 5, ink);
    for (int i = 0; i < 4; i++) {
        int bx = x + LOGO_BARS[i][0] * size / 100, by = y + LOGO_BARS[i][1] * size / 100;
        int bw = (LOGO_BARS[i][0] + LOGO_BARS[i][2]) * size / 100 - LOGO_BARS[i][0] * size / 100;
        int bh = (LOGO_BARS[i][1] + 11) * size / 100 - LOGO_BARS[i][1] * size / 100;
        gfx_rect(g, bx, by, bw, bh, i == 3 ? LOGO_ORANGE : hole);
    }
}

void panel_render_splash(gfx_t *g, const char *version)
{
    const uint16_t bg = RGB565(0, 0, 0), fg = RGB565(242, 242, 242), mut = RGB565(150, 154, 160);
    gfx_fill(g, bg);
    int size = g->h >= 200 ? 96 : g->h * 2 / 5;
    int block = size + 14 + font_big.height + 10 + font_bold.height + 6 + font_small.height;
    int y = (g->h - block) / 2;
    panel_draw_logo(g, (g->w - size) / 2, y, size, fg, bg);
    y += size + 14;
    gfx_text(g, &font_big, g->w / 2, y, "DoeKlong", fg, ALIGN_CENTER);
    y += font_big.height + 10;
    gfx_text(g, &font_bold, g->w / 2, y, "MES · Multi-Engine Synth", mut, ALIGN_CENTER);
    y += font_bold.height + 6;
    if (version && *version) {
        char v[40];
        snprintf(v, sizeof(v), "Firmware %s", version);
        gfx_text(g, &font_small, g->w / 2, y, v, mut, ALIGN_CENTER);
    }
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
