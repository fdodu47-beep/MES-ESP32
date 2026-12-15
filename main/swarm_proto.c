/*
 * MES-Swarm: plattformunabhängiger Teil (siehe swarm_proto.h)
 */
#include <string.h>
#include <math.h>
#include "swarm_proto.h"

/* ------------------------------------------------------------------ */
/* Lesen und Schreiben (Little-Endian)                                 */
/* ------------------------------------------------------------------ */
typedef struct { uint8_t *p; int n, cap; bool err; } wbuf_t;
typedef struct { const uint8_t *p; int n, len; bool err; } rbuf_t;

static void w8(wbuf_t *b, uint8_t v) { if (b->n < b->cap) b->p[b->n++] = v; else b->err = true; }
static void w16(wbuf_t *b, uint16_t v) { w8(b, (uint8_t)v); w8(b, (uint8_t)(v >> 8)); }
static void w32(wbuf_t *b, uint32_t v) { w16(b, (uint16_t)v); w16(b, (uint16_t)(v >> 16)); }
static void w64(wbuf_t *b, uint64_t v) { w32(b, (uint32_t)v); w32(b, (uint32_t)(v >> 32)); }
static void wf(wbuf_t *b, float f) { uint32_t v; memcpy(&v, &f, 4); w32(b, v); }

static uint8_t r8(rbuf_t *b) { if (b->n < b->len) return b->p[b->n++]; b->err = true; return 0; }
static uint16_t r16(rbuf_t *b) { uint16_t lo = r8(b); return (uint16_t)(lo | (uint16_t)r8(b) << 8); }
static uint32_t r32(rbuf_t *b) { uint32_t lo = r16(b); return lo | (uint32_t)r16(b) << 16; }
static uint64_t r64(rbuf_t *b) { uint64_t lo = r32(b); return lo | (uint64_t)r32(b) << 32; }
static float rf(rbuf_t *b) { uint32_t v = r32(b); float f; memcpy(&f, &v, 4); return f; }

int sw_encode(const sw_msg_t *m, uint8_t *out, int cap)
{
    wbuf_t b = { out, 0, cap > SW_MAX_PACKET ? SW_MAX_PACKET : cap, false };
    w8(&b, 0x4D); w8(&b, 0x57); w8(&b, SW_VERSION);
    w8(&b, m->h.type); w8(&b, m->h.group); w8(&b, m->h.flags);
    w32(&b, m->h.src); w16(&b, m->h.seq);
    switch (m->h.type) {
    case SW_HELLO: {
        const sw_hello_t *h = &m->u.hello;
        w8(&b, h->platform); w8(&b, h->fw[0]); w8(&b, h->fw[1]); w8(&b, h->fw[2]);
        w8(&b, h->role); w8(&b, h->prio); w8(&b, h->free_voices); w8(&b, h->engine);
        bool end = false;
        for (int i = 0; i < SW_NAME_LEN; i++) {
            char c = end ? 0 : h->name[i];
            if (!c) end = true;
            w8(&b, (uint8_t)c);
        }
        break;
    }
    case SW_BYE: case SW_PANIC: break;
    case SW_BEAT:
        w64(&b, m->u.beat.t_us); wf(&b, m->u.beat.bpm); w32(&b, m->u.beat.tick);
        w8(&b, m->u.beat.running); w16(&b, m->u.beat.pattern);
        break;
    case SW_TRANSPORT:
        w8(&b, m->u.transport.cmd); w64(&b, m->u.transport.t_us); w32(&b, m->u.transport.tick);
        break;
    case SW_SYNC_REQ: w64(&b, m->u.sync_req.t1); break;
    case SW_SYNC_RESP:
        w32(&b, m->u.sync_resp.target); w64(&b, m->u.sync_resp.t1); w64(&b, m->u.sync_resp.t2); w64(&b, m->u.sync_resp.t3);
        break;
    case SW_NOTE:
        w32(&b, m->u.note.target); w8(&b, m->u.note.status); w8(&b, m->u.note.note); w8(&b, m->u.note.vel);
        break;
    case SW_VOICEMAP: {
        const sw_voicemap_t *v = &m->u.voicemap;
        int n = v->count > SW_MAX_MEMBERS ? SW_MAX_MEMBERS : v->count;
        w8(&b, v->mode); w8(&b, (uint8_t)n);
        for (int i = 0; i < n; i++) { w32(&b, v->m[i].id); w8(&b, v->m[i].voices); w8(&b, v->m[i].lo); w8(&b, v->m[i].hi); }
        break;
    }
    case SW_PLAYED: w8(&b, m->u.played.note); w8(&b, m->u.played.vel); w8(&b, m->u.played.gen); break;
    case SW_KEY: w8(&b, m->u.key.root); w8(&b, m->u.key.scale); break;
    case SW_PARAM: w32(&b, m->u.param.target); w16(&b, m->u.param.param); wf(&b, m->u.param.value); break;
    case SW_PRESET:
        w32(&b, m->u.preset.target); w8(&b, m->u.preset.engine); w8(&b, m->u.preset.bank); w8(&b, m->u.preset.slot);
        break;
    case SW_PATTERN: w32(&b, m->u.pattern.target); w16(&b, m->u.pattern.index); break;
    default: return -1;
    }
    return b.err ? -1 : b.n;
}

bool sw_decode(const uint8_t *in, int len, sw_msg_t *m)
{
    if (len < SW_HDR_LEN || len > SW_MAX_PACKET) return false;
    rbuf_t b = { in, 0, len, false };
    if (r8(&b) != 0x4D || r8(&b) != 0x57 || r8(&b) != SW_VERSION) return false;
    memset(m, 0, sizeof(*m));
    m->h.type = r8(&b); m->h.group = r8(&b); m->h.flags = r8(&b);
    m->h.src = r32(&b); m->h.seq = r16(&b);
    switch (m->h.type) {
    case SW_HELLO: {
        sw_hello_t *h = &m->u.hello;
        h->platform = r8(&b); h->fw[0] = r8(&b); h->fw[1] = r8(&b); h->fw[2] = r8(&b);
        h->role = r8(&b); h->prio = r8(&b); h->free_voices = r8(&b); h->engine = r8(&b);
        for (int i = 0; i < SW_NAME_LEN; i++) {
            uint8_t c = r8(&b);
            h->name[i] = (c == '"' || c == '\\') ? '\'' : (c >= 0x20 && c < 0x7F) ? (char)c : (c ? '?' : 0);
        }
        h->name[SW_NAME_LEN] = 0;
        break;
    }
    case SW_BYE: case SW_PANIC: break;
    case SW_BEAT:
        m->u.beat.t_us = r64(&b); m->u.beat.bpm = rf(&b); m->u.beat.tick = r32(&b);
        m->u.beat.running = r8(&b); m->u.beat.pattern = r16(&b);
        if (!(m->u.beat.bpm >= 10.f && m->u.beat.bpm <= 400.f)) return false;
        break;
    case SW_TRANSPORT:
        m->u.transport.cmd = r8(&b); m->u.transport.t_us = r64(&b); m->u.transport.tick = r32(&b);
        if (m->u.transport.cmd > SW_TR_LOCATE) return false;
        break;
    case SW_SYNC_REQ: m->u.sync_req.t1 = r64(&b); break;
    case SW_SYNC_RESP:
        m->u.sync_resp.target = r32(&b); m->u.sync_resp.t1 = r64(&b); m->u.sync_resp.t2 = r64(&b); m->u.sync_resp.t3 = r64(&b);
        break;
    case SW_NOTE:
        m->u.note.target = r32(&b); m->u.note.status = r8(&b); m->u.note.note = r8(&b); m->u.note.vel = r8(&b);
        if ((m->u.note.status & 0xE0) != 0x80 || m->u.note.note > 127 || m->u.note.vel > 127) return false;
        break;
    case SW_VOICEMAP: {
        sw_voicemap_t *v = &m->u.voicemap;
        v->mode = r8(&b); v->count = r8(&b);
        if (v->count > SW_MAX_MEMBERS) return false;
        for (int i = 0; i < v->count; i++) { v->m[i].id = r32(&b); v->m[i].voices = r8(&b); v->m[i].lo = r8(&b); v->m[i].hi = r8(&b); }
        break;
    }
    case SW_PLAYED:
        m->u.played.note = r8(&b); m->u.played.vel = r8(&b); m->u.played.gen = r8(&b);
        if (m->u.played.note > 127 || m->u.played.vel > 127 || !m->u.played.vel) return false;
        break;
    case SW_KEY:
        m->u.key.root = r8(&b); m->u.key.scale = r8(&b);
        if (m->u.key.root > 11 || m->u.key.scale >= SW_NUM_SCALES) return false;
        break;
    case SW_PARAM:
        m->u.param.target = r32(&b); m->u.param.param = r16(&b); m->u.param.value = rf(&b);
        if (!isfinite(m->u.param.value)) return false;
        break;
    case SW_PRESET:
        m->u.preset.target = r32(&b); m->u.preset.engine = r8(&b); m->u.preset.bank = r8(&b); m->u.preset.slot = r8(&b);
        break;
    case SW_PATTERN: m->u.pattern.target = r32(&b); m->u.pattern.index = r16(&b); break;
    default: return false;
    }
    return !b.err;
}

/* ------------------------------------------------------------------ */
bool sw_dedup_check(sw_dedup_t *d, uint32_t src, uint16_t seq)
{
    for (int i = 0; i < 32; i++)
        if (d->src[i] == src && d->seq[i] == seq && src) return false;
    d->src[d->pos] = src;
    d->seq[d->pos] = seq;
    d->pos = (d->pos + 1) & 31;
    return true;
}

/* ------------------------------------------------------------------ */
/* Zeitabgleich                                                        */
/* ------------------------------------------------------------------ */
void sw_sync_reset(sw_sync_t *s) { memset(s, 0, sizeof(*s)); }

void sw_sync_add(sw_sync_t *s, int64_t t1, int64_t t2, int64_t t3, int64_t t4)
{
    int64_t rtt = (t4 - t1) - (t3 - t2);
    if (rtt < 0 || rtt > 200000) return;              /* unplausibel (über 200 ms) */
    s->off[s->pos] = ((t2 - t1) + (t3 - t4)) / 2;
    s->rtt[s->pos] = rtt;
    s->pos = (s->pos + 1) % SW_SYNC_N;
    if (s->n < SW_SYNC_N) s->n++;
}

bool sw_sync_offset(const sw_sync_t *s, int64_t *offset, int64_t *rtt)
{
    if (!s->n) return false;
    int best = 0;
    for (int i = 1; i < s->n; i++) if (s->rtt[i] < s->rtt[best]) best = i;
    if (offset) *offset = s->off[best];
    if (rtt) *rtt = s->rtt[best];
    return true;
}

/* ------------------------------------------------------------------ */
/* Taktmodell                                                          */
/* ------------------------------------------------------------------ */
static double tpus(float bpm) { return (double)bpm * SW_PPQN / 60e6; }

void sw_clock_reset(sw_clock_t *c) { uint32_t g = c->gen; memset(c, 0, sizeof(*c)); c->gen = g; c->bpm = 120.f; }

void sw_clock_beat(sw_clock_t *c, const sw_beat_t *b, int64_t offset)
{
    bool was = c->valid && c->running;
    c->tick_b = b->tick;
    c->t_b = (int64_t)b->t_us - offset;
    c->bpm = b->bpm;
    c->ticks_per_us = tpus(b->bpm);
    c->running = b->running != 0;
    c->valid = true;
    if (c->running && !was) c->gen++;                 /* TRANSPORT verpasst: Start aus BEAT erkennen */
}

void sw_clock_transport(sw_clock_t *c, const sw_transport_t *t, float bpm, int64_t offset)
{
    if (t->cmd == SW_TR_STOP) { c->running = false; c->valid = true; return; }
    c->tick_b = t->tick;
    c->t_b = (int64_t)t->t_us - offset;
    if (bpm > 0.f) { c->bpm = bpm; }
    c->ticks_per_us = tpus(c->bpm);
    c->running = true;
    c->valid = true;
    c->gen++;
}

double sw_clock_pos(const sw_clock_t *c, int64_t now)
{
    return (double)c->tick_b + (double)(now - c->t_b) * c->ticks_per_us;
}

/* ------------------------------------------------------------------ */
/* Takterzeugung beim Folger                                           */
/* ------------------------------------------------------------------ */
void sw_gen_reset(sw_gen_t *g) { memset(g, 0, sizeof(*g)); }

void sw_gen_step(sw_gen_t *g, const sw_clock_t *c, int64_t now, sw_gen_out_t *out)
{
    memset(out, 0, sizeof(*out));
    if (!c->valid || !c->running) {
        if (g->playing) { out->stop = true; g->playing = false; }
        return;
    }
    double pos = sw_clock_pos(c, now);
    if (pos < 0.) return;                             /* Start liegt noch in der Zukunft */
    int64_t target = (int64_t)floor(pos);             /* dieser Tick ist fällig */

    if (!g->playing || g->gen != c->gen) {
        /* Start, Sprung oder Einstieg in einen laufenden Schwarm */
        g->playing = true;
        g->gen = c->gen;
        out->locate = true;
        out->locate_tick = (uint32_t)target;
        out->ticks = 1;
        g->next = target + 1;
        return;
    }
    int64_t due = target + 1 - g->next;
    if (due > SW_GEN_RELOCATE || due < -SW_GEN_RELOCATE) {
        out->locate = true;
        out->locate_tick = (uint32_t)target;
        out->ticks = 1;
        g->next = target + 1;
        return;
    }
    if (due <= 0) return;                             /* eigener Takt ist voraus: warten */
    int n = due > SW_GEN_MAX_PER_BLOCK ? SW_GEN_MAX_PER_BLOCK : (int)due;
    out->ticks = n;
    g->next += n;
}

/* ------------------------------------------------------------------ */
/* Leiterwahl                                                          */
/* ------------------------------------------------------------------ */
uint32_t sw_elect(const sw_member_t *m, int n)
{
    int best = -1;
    for (int i = 0; i < n; i++) {
        const sw_hello_t *h = &m[i].hello;
        if (h->role != SW_ROLE_LEADER && h->role != SW_ROLE_AUTO) continue;
        if (best < 0) { best = i; continue; }
        const sw_hello_t *b = &m[best].hello;
        int rank_i = h->role == SW_ROLE_LEADER, rank_b = b->role == SW_ROLE_LEADER;
        if (rank_i != rank_b) { if (rank_i > rank_b) best = i; continue; }
        if (h->prio != b->prio) { if (h->prio > b->prio) best = i; continue; }
        if (m[i].id < m[best].id) best = i;
    }
    return best < 0 ? 0 : m[best].id;
}

/* ------------------------------------------------------------------ */
/* Notenverteilung                                                     */
/* ------------------------------------------------------------------ */
static void split_ranges(sw_alloc_t *a)
{
    /* Bereiche gleichmäßig über C2..C7 (36..96), Ränder bis 0 bzw. 127 */
    for (int i = 0; i < a->n; i++) {
        a->lo[i] = (uint8_t)(i == 0 ? 0 : 36 + 60 * i / a->n);
        a->hi[i] = (uint8_t)(i == a->n - 1 ? 127 : 36 + 60 * (i + 1) / a->n - 1);
    }
}

void sw_alloc_init(sw_alloc_t *a, uint8_t mode)
{
    memset(a, 0, sizeof(*a));
    a->mode = mode;
}

void sw_alloc_members(sw_alloc_t *a, const uint32_t *ids, int n)
{
    uint32_t sorted[SW_MAX_MEMBERS];
    if (n > SW_MAX_MEMBERS) n = SW_MAX_MEMBERS;
    for (int i = 0; i < n; i++) sorted[i] = ids[i];
    for (int i = 1; i < n; i++)
        for (int j = i; j > 0 && sorted[j] < sorted[j - 1]; j--) { uint32_t t = sorted[j]; sorted[j] = sorted[j - 1]; sorted[j - 1] = t; }
    uint8_t act[SW_MAX_MEMBERS] = {0};
    for (int i = 0; i < n; i++)
        for (int j = 0; j < a->n; j++) if (a->id[j] == sorted[i]) act[i] = a->active[j];
    a->n = n;
    for (int i = 0; i < n; i++) { a->id[i] = sorted[i]; a->active[i] = act[i]; }
    split_ranges(a);
    if (a->rr >= n) a->rr = 0;
}

static int index_of(const sw_alloc_t *a, uint32_t id)
{
    for (int i = 0; i < a->n; i++) if (a->id[i] == id) return i;
    return -1;
}

uint32_t sw_alloc_note_on(sw_alloc_t *a, uint8_t note)
{
    note &= 127;
    if (a->mode == SW_MAP_LAYER || a->n == 0) { a->owner[note] = 0; return 0; }
    /* Gleiche Note nochmals angeschlagen: beim selben Gerät bleiben */
    if (a->owner[note]) {
        int k = index_of(a, a->owner[note]);
        if (k >= 0) return a->owner[note];
    }
    int pick = 0;
    if (a->mode == SW_MAP_SPLIT) {
        for (int i = 0; i < a->n; i++) if (note >= a->lo[i] && note <= a->hi[i]) { pick = i; break; }
    } else {
        /* reihum: das Gerät mit den wenigsten klingenden Noten, bei Gleichstand das nächste in der Reihe */
        int best = -1;
        for (int k = 0; k < a->n; k++) {
            int i = (a->rr + k) % a->n;
            if (best < 0 || a->active[i] < a->active[best]) best = i;
        }
        pick = best;
        a->rr = (pick + 1) % a->n;
    }
    if (a->active[pick] < 255) a->active[pick]++;
    a->owner[note] = a->id[pick];
    return a->id[pick];
}

uint32_t sw_alloc_note_off(sw_alloc_t *a, uint8_t note)
{
    note &= 127;
    uint32_t o = a->owner[note];
    a->owner[note] = 0;
    if (!o) return 0;
    int k = index_of(a, o);
    if (k >= 0 && a->active[k]) a->active[k]--;
    return o;
}

/* ------------------------------------------------------------------ */
/* Schwarm-Musik                                                       */
/* ------------------------------------------------------------------ */
static const int8_t s_scales[SW_NUM_SCALES][13] = {   /* Stufen in Halbtönen, -1 = Ende */
    {0, 2, 4, 5, 7, 9, 11, -1}, {0, 2, 3, 5, 7, 8, 10, -1}, {0, 2, 3, 5, 7, 9, 10, -1},
    {0, 2, 4, 7, 9, -1}, {0, 3, 5, 7, 10, -1}, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, -1},
};

static int scale_len(uint8_t scale)
{
    const int8_t *s = s_scales[scale % SW_NUM_SCALES];
    int n = 0;
    while (n < 12 && s[n] >= 0) n++;
    return n;
}

static int clamp_note(int n) { while (n < 0) n += 12; while (n > 127) n -= 12; return n; }

/* Stufe (Oktave * Länge + Index) der höchsten Skalennote <= note */
static int note_to_degree(int note, uint8_t root, uint8_t scale)
{
    const int8_t *s = s_scales[scale % SW_NUM_SCALES];
    int len = scale_len(scale);
    int rel = note - (root % 12);
    int oct = rel >= 0 ? rel / 12 : -((11 - rel) / 12);
    int pc = rel - oct * 12, idx = 0;
    for (int i = 0; i < len; i++) if (s[i] <= pc) idx = i;
    return oct * len + idx;
}

static int degree_to_note(int deg, uint8_t root, uint8_t scale)
{
    const int8_t *s = s_scales[scale % SW_NUM_SCALES];
    int len = scale_len(scale);
    int oct = deg >= 0 ? deg / len : -((len - 1 - deg) / len);
    int idx = deg - oct * len;
    return (root % 12) + oct * 12 + s[idx];
}

uint8_t sw_scale_snap(uint8_t note, uint8_t root, uint8_t scale)
{
    int lo = degree_to_note(note_to_degree(note, root, scale), root, scale);
    int hi = degree_to_note(note_to_degree(note, root, scale) + 1, root, scale);
    return (uint8_t)clamp_note(note - lo <= hi - note ? lo : hi);
}

uint8_t sw_scale_step(uint8_t note, int deg, uint8_t root, uint8_t scale)
{
    int d = note_to_degree(sw_scale_snap(note, root, scale), root, scale) + deg;
    return (uint8_t)clamp_note(degree_to_note(d, root, scale));
}

static uint32_t xs(uint32_t *r) { *r ^= *r << 13; *r ^= *r >> 17; *r ^= *r << 5; return *r; }

bool sw_respond(const sw_resp_cfg_t *c, uint8_t note, uint8_t vel, uint8_t gen, uint32_t rnd, sw_answer_t *out)
{
    memset(out, 0, sizeof(*out));
    uint32_t r = rnd ? rnd : 0x9E3779B9u;
    int depth = c->depth < 1 ? 1 : c->depth > SW_MAX_GEN ? SW_MAX_GEN : c->depth;
    if (gen >= depth || note > 127 || !vel) return false;
    if ((int)(xs(&r) % 100u) >= (c->prob > 100 ? 100 : c->prob)) return false;

    int delay = c->delay < 1 ? 1 : c->delay > 16 ? 16 : c->delay;
    int oct = c->octave < -2 ? -2 : c->octave > 2 ? 2 : c->octave;
    int base = sw_scale_snap(note, c->root, c->scale);
    /* jede Generation etwas leiser, damit Ketten ausklingen */
    int v = vel * (gen == 0 ? 85 : gen == 1 ? 70 : 55) / 100;
    if (v < 20) v = 20;
    out->gen = (uint8_t)(gen + 1);
    out->len = 3;                                       /* 3/32 = punktierte Sechzehntel */

    switch (c->character % SW_NUM_CHARS) {
    case SW_CHAR_ECHO:                                  /* gleicher Ton, später */
        out->n = 1;
        out->note[0] = (uint8_t)clamp_note(base + 12 * oct);
        out->at[0] = (uint8_t)delay;
        out->vel[0] = (uint8_t)v;
        break;
    case SW_CHAR_HARMONY: {                             /* Terz, Quinte, Sexte oder Oktave darüber */
        static const int8_t degs[4] = { 2, 4, 5, 7 };
        int d = degs[xs(&r) % 4];
        out->n = 1;
        out->note[0] = (uint8_t)clamp_note(sw_scale_step((uint8_t)base, d, c->root, c->scale) + 12 * oct);
        out->at[0] = (uint8_t)delay;
        out->vel[0] = (uint8_t)v;
        out->len = 6;
        break;
    }
    case SW_CHAR_COUNTER: {                             /* Gegenbewegung nach unten, auf der Zählzeit „und“ */
        static const int8_t degs[3] = { -2, -3, -4 };
        int d = degs[xs(&r) % 3];
        out->n = 2;
        out->note[0] = (uint8_t)clamp_note(sw_scale_step((uint8_t)base, d, c->root, c->scale) + 12 * oct);
        out->note[1] = (uint8_t)clamp_note(sw_scale_step((uint8_t)base, d - 1, c->root, c->scale) + 12 * oct);
        out->at[0] = (uint8_t)(delay + 1);
        out->at[1] = (uint8_t)(delay + 3);
        out->vel[0] = (uint8_t)v;
        out->vel[1] = (uint8_t)(v * 85 / 100);
        break;
    }
    default: {                                          /* Rhythmus: kurzes Motiv aus Grundton und Quinte */
        static const uint8_t pat[4][3] = { {0, 1, 2}, {0, 2, 3}, {0, 1, 3}, {0, 3, 4} };
        const uint8_t *p = pat[xs(&r) % 4];
        int fifth = sw_scale_step((uint8_t)base, 4, c->root, c->scale);
        out->n = 3;
        for (int i = 0; i < 3; i++) {
            out->note[i] = (uint8_t)clamp_note((i == 1 ? fifth : base) + 12 * oct);
            out->at[i] = (uint8_t)(delay + p[i]);
            out->vel[i] = (uint8_t)(i == 0 ? v : v * 75 / 100);
        }
        out->len = 2;
        break;
    }
    }
    for (int i = 0; i < out->n; i++) if (out->vel[i] < 1) out->vel[i] = 1;
    return true;
}

/* ------------------------------------------------------------------ */
/* Tonart erkennen                                                     */
/* ------------------------------------------------------------------ */
float sw_key_detect(const float hist[12], uint8_t *root, uint8_t *scale)
{
    /* Krumhansl-Kessler-Profile */
    static const float prof[2][12] = {
        { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f },
        { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f } };
    float hm = 0.f;
    for (int i = 0; i < 12; i++) hm += hist[i];
    hm /= 12.f;
    float best = -2.f;
    *root = 0; *scale = SW_SCALE_MAJOR;
    for (int m = 0; m < 2; m++) {
        float pm = 0.f;
        for (int i = 0; i < 12; i++) pm += prof[m][i];
        pm /= 12.f;
        for (int r = 0; r < 12; r++) {
            float sxy = 0.f, sxx = 0.f, syy = 0.f;
            for (int i = 0; i < 12; i++) {
                float x = hist[(r + i) % 12] - hm, y = prof[m][i] - pm;
                sxy += x * y; sxx += x * x; syy += y * y;
            }
            float c = (sxx > 0.f && syy > 0.f) ? sxy / sqrtf(sxx * syy) : -1.f;
            if (c > best + 1e-6f) { best = c; *root = (uint8_t)r; *scale = m ? SW_SCALE_MINOR : SW_SCALE_MAJOR; }
        }
    }
    return best;
}
