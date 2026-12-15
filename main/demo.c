/*
 * Demo-Songs: Übersetzer (Song → Ereignisliste) und Abspieler. Beschreibung in demo.h,
 * die Songs selbst stehen in demo_songs.inc.
 */
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "synth.h"
#include "seq.h"
#include "presets_factory.h"
#include "demo.h"

void *synth_alloc(size_t n);   /* synth.c: bevorzugt PSRAM */

/* ------------------------------------------------------------------ */
/* Songformat                                                           */
/* ------------------------------------------------------------------ */
typedef struct { int16_t id; float v; } dpv_t;
#define DEND {-1, 0}

typedef struct {
    int8_t      a_bank;      /* Sound A: Engine/Bank und Name des Werksklangs */
    const char *a_name;
    dpv_t       a[20];       /* Abweichungen (Effekte, Lautstärke, Klang), Ende mit DEND */
    int8_t      b_bank;      /* Sound B per Split, -1 = keiner */
    const char *b_name;
    dpv_t       b[12];
    uint8_t     split;       /* Noten darunter spielen Sound B */
    int8_t      b_oct;       /* Transponierung von Sound B in Oktaven */
    float       b_level;
} dscene_t;

enum { TA = 0, TB = 1 };
typedef struct { uint8_t target, vel, gate; } dtrack_t;   /* vel 1..127 (Bezug), gate in % */
typedef struct { int16_t id; float from, to; } dauto_t;   /* id 0 = keine Fahrt */

#define DTRACKS 5
typedef struct {
    uint8_t     bars;
    int8_t      scene;           /* Szene ab diesem Abschnitt, -1 = bleibt */
    const char *p[DTRACKS];      /* Pattern je Spur (NULL = still), wiederholt sich im Abschnitt */
    int8_t      tr[DTRACKS];     /* Transponierung in Halbtönen */
    dauto_t     au[3];
} dsect_t;

typedef struct {
    const char     *name, *genre, *sounds;
    float           bpm, swing, tail;
    const dscene_t *scenes;
    int             nscenes;
    dtrack_t        tracks[DTRACKS];
    const dsect_t  *sects;
    int             nsects;
} dsong_t;

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))
#include "demo_songs.inc"

#define NSONGS COUNT(s_songs)
#define TPS    12            /* Ticks je Sechzehntel (erlaubt Arpeggien mit 2, 3, 4 und 6 Tönen) */
#define MAXSC  6

/* ------------------------------------------------------------------ */
/* Ereignisse                                                           */
/* ------------------------------------------------------------------ */
enum { K_OFF = 0, K_SCENE, K_PARAM, K_ON, K_END };
typedef struct { uint32_t t; uint8_t k, a, b, _r; float v; } demo_ev_t;

typedef struct {
    demo_ev_t   *ev;
    int      n, cap;          /* cap = 0: nur zählen */
    int      bad;
    const dsong_t *song;
    const dscene_t *sc;       /* Szene des aktuellen Abschnitts */
} gen_t;

static void emit(gen_t *g, uint32_t t, int k, int a, int b, float v)
{
    if (g->cap) {
        if (g->n >= g->cap) return;
        demo_ev_t *e = &g->ev[g->n];
        e->t = t; e->k = (uint8_t)k; e->a = (uint8_t)a; e->b = (uint8_t)b; e->_r = 0; e->v = v;
    }
    g->n++;
}

/* Ton einer Spur auf die gesendete Notennummer abbilden (Split: B unter dem Splitpunkt, transponiert) */
static int map_note(gen_t *g, int target, int n)
{
    const dscene_t *sc = g->sc;
    if (sc->b_bank >= 0) {
        if (target == TB) {
            n -= 12 * sc->b_oct;
            if (n < 0 || n >= sc->split) { g->bad++; return -1; }
        } else if (n < sc->split || n > 127) { g->bad++; return -1; }
    } else if (target == TB || n < 0 || n > 127) { g->bad++; return -1; }
    return n;
}

#ifdef SYNTH_HOST
int demo_host_mute;   /* PC-Analyse: Bitmaske stummer Spuren */
static int s_cur_track;
#endif

static void note(gen_t *g, int target, int n, int vel, uint32_t on, uint32_t off)
{
#ifdef SYNTH_HOST
    if (demo_host_mute & (1 << s_cur_track)) return;
#endif
    int m = map_note(g, target, n);
    if (m < 0) return;
    if (vel < 1) vel = 1;
    if (vel > 127) vel = 127;
    if (off <= on) off = on + 1;
    emit(g, on, K_ON, m, vel, 0.f);
    emit(g, off, K_OFF, m, 0, 0.f);
}

static int parse_pitch(const char **ps)
{
    static const int8_t pc[7] = {9, 11, 0, 2, 4, 5, 7};   /* A B C D E F G */
    const char *s = *ps;
    if (*s < 'A' || *s > 'G') return -1;
    int n = pc[*s - 'A'];
    s++;
    if (*s == '#') { n++; s++; }
    else if (*s == 'b') { n--; s++; }
    int neg = 0, o = 0, dig = 0;
    if (*s == '-') { neg = 1; s++; }
    while (*s >= '0' && *s <= '9') { o = o * 10 + (*s - '0'); s++; dig = 1; }
    if (!dig) return -1;
    *ps = s;
    return 12 * ((neg ? -o : o) + 1) + n;
}

/* Ein gelesenes Noten-Token */
typedef struct {
    int     n[8], cnt;    /* Töne */
    bool    arp;          /* Töne nacheinander statt gleichzeitig */
    bool    slide;        /* legato zum vorigen Token */
    bool    rest;
    int     vel;          /* % */
    uint32_t start, dur;  /* Ticks */
} tok_t;

static bool read_token(const char **ps, tok_t *t)
{
    const char *s = *ps;
    while (*s == ' ' || *s == '\n' || *s == '\t' || *s == '|') s++;
    if (!*s) { *ps = s; return false; }
    memset(t, 0, sizeof(*t));
    t->vel = 100;
    t->dur = 1;
    if (*s == '-') { t->cnt = -1; *ps = s + 1; return true; }   /* Verlängerung */
    if (*s == '~') { t->slide = true; s++; }
    if (*s == '.') { t->rest = true; s++; }
    else {
        for (;;) {
            int p = parse_pitch(&s);
            if (p < 0) break;
            if (t->cnt < 8) t->n[t->cnt++] = p;
            if (*s == '+') { s++; continue; }
            if (*s == '/') { t->arp = true; s++; continue; }
            break;
        }
        if (!t->cnt) t->rest = true;
    }
    for (;;) {
        if (*s == '!') { t->vel = 122; s++; }
        else if (*s == '?') { t->vel = 62; s++; }
        else if (*s == ':') {
            s++;
            int d = 0;
            while (*s >= '0' && *s <= '9') { d = d * 10 + (*s - '0'); s++; }
            if (d > 0) t->dur = (uint32_t)d;
        } else break;
    }
    while (*s && *s != ' ' && *s != '\n' && *s != '\t' && *s != '|') s++;   /* Unbekanntes überspringen */
    t->dur *= TPS;
    *ps = s;
    return true;
}

static void flush(gen_t *g, const tok_t *t, const dtrack_t *tk, int tr, bool next_slide, uint32_t limit)
{
    if (t->rest || t->cnt <= 0) return;
    uint32_t dur = t->dur;
    if (t->start + dur > limit) dur = limit - t->start;
    if (!dur) return;
    int vel = tk->vel * t->vel / 100;
    if (t->arp) {
        uint32_t sub = dur / (uint32_t)t->cnt;
        if (!sub) sub = 1;
        for (int i = 0; i < t->cnt; i++) {
            uint32_t on = t->start + sub * (uint32_t)i;
            uint32_t len = sub * tk->gate / 100;
            note(g, tk->target, t->n[i] + tr, vel, on, on + (len ? len : 1));
        }
        return;
    }
    uint32_t off = next_slide ? t->start + dur + 1 : t->start + (dur * tk->gate / 100 ? dur * tk->gate / 100 : 1);
    for (int i = 0; i < t->cnt; i++) note(g, tk->target, t->n[i] + tr, vel, t->start, off);
}

static void gen_melodic(gen_t *g, const char *pat, const dtrack_t *tk, int tr, uint32_t t0, uint32_t len)
{
    const char *s = pat;
    tok_t prev = {0}, cur;
    bool have = false, any = false;
    uint32_t t = t0, end = t0 + len;
    while (t < end) {
        if (!read_token(&s, &cur)) {
            if (!any) break;           /* leeres Pattern */
            s = pat;                   /* von vorn */
            continue;
        }
        any = true;
        if (cur.cnt == -1) {           /* '-' */
            if (have) prev.dur += TPS;
            t += TPS;
            continue;
        }
        if (have) flush(g, &prev, tk, tr, cur.slide && !cur.rest, end);
        cur.start = t;
        prev = cur;
        have = true;
        t += cur.dur;
    }
    if (have) flush(g, &prev, tk, tr, false, end);
}

static int drum_note(char c)
{
    switch (c) {
    case 'K': return 36; case 'S': return 38; case 'C': return 39; case 'R': return 37;
    case 'H': return 42; case 'O': return 46; case 'Y': return 49; case 'L': return 41;
    case 'T': return 45; case 'U': return 48; case 'B': return 56; default: return -1;
    }
}

static void gen_drums(gen_t *g, const char *pat, const dtrack_t *tk, uint32_t t0, uint32_t len)
{
    const char *s = pat + 1;   /* '#' */
    uint32_t steps = len / TPS;
    while (*s) {
        while (*s == ' ' || *s == ';' || *s == '\n') s++;
        int dn = drum_note(*s);
        if (dn < 0) { while (*s && *s != ';') s++; continue; }
        s++;
        while (*s == ' ') s++;
        const char *line = s;
        int n = 0;
        while (line[n] && line[n] != ';' && line[n] != ' ' && line[n] != '\n') n++;
        s = line + n;
        if (!n) continue;
        for (uint32_t st = 0; st < steps; st++) {
            char c = line[st % (uint32_t)n];
            int v = c == 'X' ? 124 : c == 'x' ? 96 : c == 'o' ? 64 : c == 'g' ? 40 : c == 'r' ? 80 : 0;
            if (!v) continue;
            v = v * tk->vel / 100;
            uint32_t t = t0 + st * TPS;
            note(g, tk->target, dn, v, t, t + TPS / 2 - 1);
            if (c == 'r') note(g, tk->target, dn, v * 3 / 4, t + TPS / 2, t + TPS - 1);
        }
    }
}

static float lerp_param(int engine, int id, float a, float b, float x)
{
    const param_def_t *d = synth_param_def_for(engine, id);
    if (d && d->curve == CURVE_LOG && a > 0.f && b > 0.f) return a * powf(b / a, x);   /* exponentiell */
    return a + (b - a) * x;
}

static int song_engine_at(const dsong_t *s, int sc) { return s->scenes[sc].a_bank; }

static uint32_t song_ticks(const dsong_t *s)
{
    uint32_t t = 0;
    for (int i = 0; i < s->nsects; i++) t += (uint32_t)s->sects[i].bars * 16 * TPS;
    return t;
}

static void generate(gen_t *g)
{
    const dsong_t *s = g->song;
    uint32_t t = 0;
    int sc = 0;
    for (int i = 0; i < s->nsects; i++) {
        const dsect_t *x = &s->sects[i];
        uint32_t len = (uint32_t)x->bars * 16 * TPS;
        if (x->scene >= 0 && x->scene < s->nscenes && x->scene < MAXSC) {
            if (x->scene != sc || i == 0) emit(g, t, K_SCENE, x->scene, 0, 0.f);
            sc = x->scene;
        }
        g->sc = &s->scenes[sc];
        for (int k = 0; k < DTRACKS; k++) {
            const char *p = x->p[k];
            if (!p) continue;
#ifdef SYNTH_HOST
            s_cur_track = k;
#endif
            if (p[0] == '#') gen_drums(g, p, &s->tracks[k], t, len);
            else gen_melodic(g, p, &s->tracks[k], x->tr[k], t, len);
        }
        for (int a = 0; a < 3; a++) {
            const dauto_t *au = &x->au[a];
            if (au->id <= 0 || au->id >= NUM_PARAMS) continue;
            int eng = song_engine_at(s, sc);
            for (uint32_t u = 0; u <= len; u += 3) {
                float v = lerp_param(eng, au->id, au->from, au->to, (float)u / (float)len);
                emit(g, t + u, K_PARAM, au->id, 0, v);
            }
        }
        t += len;
    }
    emit(g, t, K_END, 0, 0, 0.f);
}

static inline uint32_t ev_key(const demo_ev_t *e) { return (e->t << 3) | e->k; }

static void sift(demo_ev_t *a, int i, int n)
{
    for (;;) {
        int c = 2 * i + 1;
        if (c >= n) return;
        if (c + 1 < n && ev_key(&a[c + 1]) > ev_key(&a[c])) c++;
        if (ev_key(&a[c]) <= ev_key(&a[i])) return;
        demo_ev_t tmp = a[i]; a[i] = a[c]; a[c] = tmp;
        i = c;
    }
}

static void heapsort_ev(demo_ev_t *a, int n)
{
    for (int i = n / 2 - 1; i >= 0; i--) sift(a, i, n);
    for (int e = n - 1; e > 0; e--) {
        demo_ev_t tmp = a[0]; a[0] = a[e]; a[e] = tmp;
        sift(a, 0, e);
    }
}

/* ------------------------------------------------------------------ */
/* Abspielen                                                            */
/* ------------------------------------------------------------------ */
enum { ST_IDLE = 0, ST_PLAY, ST_STOPREQ, ST_DONE };

static volatile int      s_state;
static volatile int      s_in_proc;       /* Audio-Task ist gerade in demo_process() */
static volatile int      s_song = -1;
static volatile uint32_t s_serial;
static demo_ev_t            *s_ev;
static int               s_cap, s_n, s_i, s_bad, s_nev;
static double            s_pos;           /* Samples seit Songbeginn (negativ = Vorlauf) */
static uint32_t          s_tail_samples;
static uint32_t          s_end_at;        /* Sample, an dem der Song (mit Ausklang) endet; 0 = noch nicht */
static float           (*s_sv)[2][NUM_PARAMS];   /* Szenen: Werte von Sound A und B */
static synth_perf_t      s_pf[MAXSC];
static bool              s_hasb[MAXSC];
static int               s_pending_scene = -1;

/* gemerkter Zustand vor dem Demo */
static bool         s_saved;
static float        s_save_p[NUM_PARAMS];
static synth_perf_t s_save_pf;
static bool         s_save_fx;
static int          s_save_vl;

int demo_count(void) { return NSONGS; }
static const dsong_t *song(int i) { return (i >= 0 && i < NSONGS) ? &s_songs[i] : NULL; }
const char *demo_name(int i)   { return song(i) ? song(i)->name : ""; }
const char *demo_genre(int i)  { return song(i) ? song(i)->genre : ""; }
const char *demo_sounds(int i) { return song(i) ? song(i)->sounds : ""; }
float demo_bpm(int i)          { return song(i) ? song(i)->bpm : 0.f; }

static double step_samples(const dsong_t *s) { return SYNTH_SAMPLE_RATE * 60.0 / (s->bpm * 4.0); }

float demo_length(int i)
{
    const dsong_t *s = song(i);
    if (!s) return 0.f;
    return (float)(song_ticks(s) / TPS * step_samples(s) / SYNTH_SAMPLE_RATE + s->tail);
}

int   demo_current(void)  { return s_state != ST_IDLE ? s_song : -1; }
float demo_position(void) { return s_state == ST_PLAY && s_pos > 0 ? (float)(s_pos / SYNTH_SAMPLE_RATE) : 0.f; }
bool  demo_audible(void)  { return s_state == ST_PLAY && s_pos >= 0; }
uint32_t demo_serial(void) { return s_serial; }
int   demo_bad_notes(void)   { return s_bad; }
int   demo_event_count(void) { return s_nev; }

static void scene_values(const dsong_t *s, int k)
{
    const dscene_t *sc = &s->scenes[k];
    float *a = s_sv[k][0], *b = s_sv[k][1];
    int ia = -1, ib = -1;
    for (int j = 0; j < preset_factory_bank_count(sc->a_bank) && ia < 0; j++) {
        const char *nm = preset_factory_name(PRESET_INDEX(sc->a_bank, j));
        if (nm && !strcmp(nm, sc->a_name)) ia = PRESET_INDEX(sc->a_bank, j);
    }
    if (ia < 0 || !preset_factory_values(ia, a)) {   /* Name fehlt: Standardwerte der Engine */
        for (int j = 0; j < NUM_PARAMS; j++) a[j] = synth_param_def_for(sc->a_bank, j)->def;
        a[P_ENGINE] = sc->a_bank;
        s_bad++;
    }
    for (const dpv_t *v = sc->a; v->id >= 0; v++) if (v->id < NUM_PARAMS) a[v->id] = v->v;
    synth_perf_t *p = &s_pf[k];
    *p = s_save_pf;
    p->arp_on = 0;
    p->layer_mode = LAYER_OFF;
    s_hasb[k] = false;
    if (sc->b_bank >= 0) {
        for (int j = 0; j < preset_factory_bank_count(sc->b_bank) && ib < 0; j++) {
            const char *nm = preset_factory_name(PRESET_INDEX(sc->b_bank, j));
            if (nm && !strcmp(nm, sc->b_name)) ib = PRESET_INDEX(sc->b_bank, j);
        }
        if (ib < 0 || !preset_factory_values(ib, b)) {
            for (int j = 0; j < NUM_PARAMS; j++) b[j] = synth_param_def_for(sc->b_bank, j)->def;
            b[P_ENGINE] = sc->b_bank;
            s_bad++;
        }
        for (const dpv_t *v = sc->b; v->id >= 0; v++) if (v->id < NUM_PARAMS) b[v->id] = v->v;
        p->layer_mode = LAYER_SPLIT;
        p->split = sc->split;
        p->layer_oct = sc->b_oct;
        p->layer_level = sc->b_level;
        s_hasb[k] = true;
    }
}

/* Szene k anwenden. blocking = aus einer normalen Task (darf auf die Übergabe von Sound B warten). */
static bool apply_scene(int k, bool blocking)
{
    if (!blocking && !synth_try_set_layer_params(s_hasb[k] ? s_sv[k][1] : NULL)) return false;
    if (blocking) synth_set_layer_params(s_hasb[k] ? s_sv[k][1] : NULL);
    synth_set_all(s_sv[k][0]);
    synth_set_perf(&s_pf[k]);
    return true;
}

static void halt_player(void)
{
    s_state = ST_IDLE;
    while (s_in_proc) { }   /* Audio-Task verlässt demo_process() in Mikrosekunden */
}

bool demo_start(int i)
{
    const dsong_t *s = song(i);
    if (!s) return false;
    halt_player();
    if (!s_saved) {
        synth_get_all(s_save_p);
        synth_get_perf(&s_save_pf);
        s_save_fx = synth_fx_off();
        s_save_vl = synth_voice_limit();
        s_saved = true;
    }
    seq_play(false);
    synth_panic();

    /* Ereignisse zählen, Speicher holen (bleibt für weitere Songs, wenn groß genug), erzeugen */
    gen_t g = { .song = s };
    generate(&g);
    int need = g.n;
    size_t bytes = sizeof(demo_ev_t) * (size_t)need + sizeof(float) * 2 * NUM_PARAMS * MAXSC;
    if (need > s_cap) {
        free(s_ev);
        s_ev = synth_alloc(bytes);
        s_cap = s_ev ? need : 0;
        if (!s_ev) { s_song = -1; s_state = ST_DONE; return false; }
    }
    s_sv = (float (*)[2][NUM_PARAMS])(void *)(s_ev + s_cap);
    g = (gen_t){ .song = s, .ev = s_ev, .cap = s_cap };
    generate(&g);
    s_n = g.n;
    s_bad = g.bad;
    s_nev = s_n;
    heapsort_ev(s_ev, s_n);

    /* Ticks → Samples (mit Swing: jede zweite Sechzehntel später, Unterteilungen gestaucht) */
    double sp = step_samples(s);
    for (int k = 0; k < s_n; k++) {
        uint32_t st = s_ev[k].t / TPS, sub = s_ev[k].t % TPS;
        double x = st * sp;
        if (st & 1) x += s->swing * sp + sub * sp * (1.0 - s->swing) / TPS;
        else x += sub * sp * (1.0 + s->swing) / TPS;
        s_ev[k].t = (uint32_t)(x + 0.5);
    }
    for (int k = 0; k < s->nscenes && k < MAXSC; k++) scene_values(s, k);
    s_tail_samples = (uint32_t)(s->tail * SYNTH_SAMPLE_RATE);

    synth_set_fx_off(false);       /* das Demo soll mit seinen Effekten klingen */
    synth_set_voice_limit(0);
    apply_scene(0, true);
    s_i = 0;
    s_end_at = 0;
    s_pending_scene = -1;
    s_pos = -0.3 * SYNTH_SAMPLE_RATE;   /* Vorlauf: Engine-Wechsel und Effekte kommen zur Ruhe */
    s_song = i;
    s_serial++;
    s_state = ST_PLAY;
    return true;
}

void demo_stop(void)
{
    if (s_state == ST_PLAY) s_state = ST_STOPREQ;
}

void demo_process(int frames)
{
    s_in_proc = 1;
    int st = s_state;
    if (st == ST_STOPREQ) {
        synth_midi(0xB0, 123, 0);
        synth_midi(0xB0, 120, 0);
        s_state = ST_DONE;
    } else if (st == ST_PLAY) {
        double end = s_pos + frames;
        if (s_pending_scene >= 0 && apply_scene(s_pending_scene, false)) s_pending_scene = -1;
        while (s_i < s_n && s_pending_scene < 0 && (double)s_ev[s_i].t < end) {
            const demo_ev_t *e = &s_ev[s_i++];
            switch (e->k) {
            case K_ON:    synth_midi(0x90, e->a, e->b); break;
            case K_OFF:   synth_midi(0x80, e->a, 0); break;
            case K_PARAM: synth_set_param(e->a, e->v); break;
            case K_SCENE:
                /* Sound B ist gerade in Übergabe: im nächsten Block nochmal, bis dahin keine weiteren Ereignisse */
                if (!apply_scene(e->a, false)) s_pending_scene = e->a;
                break;
            case K_END:
                synth_midi(0xB0, 123, 0);
                s_end_at = e->t + s_tail_samples;
                break;
            }
        }
        s_pos = end;
        if (s_end_at && s_pos >= s_end_at) {
            synth_midi(0xB0, 120, 0);
            s_state = ST_DONE;
        }
    }
    s_in_proc = 0;
}

bool demo_poll(void)
{
    if (s_state != ST_DONE) return false;
    halt_player();
    synth_panic();
    if (s_saved) {
        synth_set_layer_params(NULL);
        synth_set_all(s_save_p);
        synth_set_perf(&s_save_pf);
        synth_set_fx_off(s_save_fx);
        synth_set_voice_limit(s_save_vl);
        s_saved = false;
    }
    s_song = -1;
    s_serial++;
    return true;
}
