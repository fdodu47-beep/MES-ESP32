/*
 * MES-Swarm: Funk (ESP-NOW und UDP), Task und Einstellungen (siehe swarm.h, Protokoll in swarm_proto.c)
 *
 * Transport:
 *   - ESP-NOW (nur Chips mit eigenem WLAN, also ESP32-S3): Rundsendung, kein Router nötig.
 *   - UDP (alle, auch ESP32-P4, dessen WLAN über den ESP32-C6 mit esp_hosted läuft und kein ESP-NOW
 *     durchreicht): HELLO, BYE und PANIC als Rundsendung ins WLAN, alles andere direkt an jedes Gerät,
 *     das nur über UDP erreichbar ist. Rundsendungen puffert ein Router bis zum nächsten Beacon, direkte
 *     Pakete nicht. Doppelt ankommende Pakete (ESP-NOW und UDP) fallen über die Paketnummer heraus.
 *
 * Aufteilung:
 *   - Empfang: der ESP-NOW-Rückruf (WLAN-Task) und der UDP-Task legen Pakete mit Empfangszeit in eine
 *     Warteschlange.
 *   - swarm_task (Kern 0): Pakete auswerten, HELLO/BEAT/SYNC senden, Leiter wählen, Fernsteuerung.
 *   - Audio-Task (Kern 1): Folger geben Clock-Ticks an den Sequencer, Leiter merken ihre Position.
 *     Der Austausch läuft über kleine Sequenzsperren (Schreiber zählt hoch, Leser wiederholt bei Änderung).
 */
#include <stdio.h>
#include <inttypes.h>
#include "sdkconfig.h"
#include "swarm.h"

#if !defined(CONFIG_MES_SWARM) || !CONFIG_MES_SWARM

void   swarm_start(void) {}
void   swarm_audio_pre(int64_t now_us) { (void)now_us; }
void   swarm_audio_post(int64_t now_us, int64_t block_us) { (void)now_us; (void)block_us; }
bool   swarm_route_note(uint8_t status, uint8_t note, uint8_t vel) { (void)status; (void)note; (void)vel; return true; }
bool   swarm_following(void) { return false; }
void   swarm_note_played(uint8_t status, uint8_t note, uint8_t vel) { (void)status; (void)note; (void)vel; }
bool   swarm_command(const char *key, int value) { (void)key; (void)value; return false; }
size_t swarm_status_json(char *buf, size_t cap) { int n = snprintf(buf, cap, "{\"available\":false}"); return n < 0 ? 0 : (size_t)n; }
bool   swarm_poll_changed(void) { return false; }

#else

#include <string.h>
#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_mac.h"
#include "esp_wifi.h"
#include "lwip/sockets.h"
#include "lwip/inet.h"
#include <unistd.h>
#if CONFIG_SOC_WIFI_SUPPORTED && !CONFIG_ESP_WIFI_REMOTE_ENABLED
#define SW_ESPNOW 1
#include "esp_now.h"
#else
#define SW_ESPNOW 0                                    /* ESP32-P4: WLAN über esp_hosted, nur UDP */
#endif
#include "esp_app_desc.h"
#include "nvs.h"

#include "swarm_proto.h"
#include "synth.h"
#include "seq.h"
#include "presets.h"
#include "patterns.h"
#include "wifi.h"
#include "web_server.h"

static const char *TAG = "swarm";

/* ------------------------------------------------------------------ */
/* Einstellungen                                                       */
/* ------------------------------------------------------------------ */
#define CFG_MAGIC 0x53574D01u
typedef struct {
    uint32_t magic;
    uint8_t  on, role, group, prio, mode, send, accept, _r;
    /* ab 0.19.0: Schwarm-Musik */
    uint8_t  resp, character, prob, delay, depth, root, scale;
    int8_t   octave;
    /* ab 0.26.0: Tonart automatisch, Dichtegrenze, Filter */
    uint8_t  autokey, maxbar, filt, _r2;
} swarm_cfg_t;
#define CFG_SIZE_V1 12                          /* Einstellungen bis 0.16 (ohne Schwarm-Musik) */
#define CFG_SIZE_V2 20                          /* Einstellungen 0.19 bis 0.25 */
enum { FILT_ALL = 0, FILT_BEAT = 1, FILT_BAR = 2 };

static swarm_cfg_t s_cfg = { CFG_MAGIC, 0, SW_ROLE_AUTO, 0, 100, SW_MAP_OFF, 0, 1, 0,
                             0, SW_CHAR_HARMONY, 60, 4, 1, 0, SW_SCALE_MINOR, 0,
                             1, 4, FILT_BEAT, 0 };

static void cfg_load(void)
{
    nvs_handle_t h;
    if (nvs_open("swarm", NVS_READONLY, &h) != ESP_OK) return;
    swarm_cfg_t c = s_cfg; size_t n = sizeof(c);
    if (nvs_get_blob(h, "cfg", &c, &n) == ESP_OK && (n == sizeof(c) || n == CFG_SIZE_V1 || n == CFG_SIZE_V2) && c.magic == CFG_MAGIC) s_cfg = c;
    nvs_close(h);
}

static void cfg_save(void)
{
    nvs_handle_t h;
    if (nvs_open("swarm", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_blob(h, "cfg", &s_cfg, sizeof(s_cfg));
    nvs_commit(h);
    nvs_close(h);
}

/* ------------------------------------------------------------------ */
/* Zustand                                                             */
/* ------------------------------------------------------------------ */
enum { ACT_OFF = 0, ACT_ALONE, ACT_LEADER, ACT_FOLLOWER };
static const char *const ACT_NAMES[] = { "off", "alone", "leader", "follower" };

typedef struct { int64_t t; uint32_t ip; uint8_t via; uint8_t len; uint8_t data[SW_MAX_PACKET]; uint8_t mac[6]; } rx_item_t;
enum { VIA_ESPNOW = 0, VIA_UDP = 1 };
#define SW_UDP_PORT 47460                              /* wie in der Spezifikation */

/* Geräte, die über UDP zu hören sind; direkte Pakete gehen an die, die nicht auch per ESP-NOW zu hören sind */
typedef struct { uint32_t id, ip; int64_t last_udp, last_espnow; } udp_peer_t;
static udp_peer_t   s_peers[SW_MAX_MEMBERS];
static portMUX_TYPE s_peer_mux = portMUX_INITIALIZER_UNLOCKED;
static int          s_udp = -1;
static volatile bool s_udp_ok;

static QueueHandle_t     s_rxq;
static SemaphoreHandle_t s_lock;               /* Mitglieder, Status */
static portMUX_TYPE      s_alloc_mux = portMUX_INITIALIZER_UNLOCKED;
static bool              s_started, s_espnow_ok;
static inline bool link_ok(void) { return s_espnow_ok || s_udp_ok; }
static uint32_t          s_id;
static char              s_name[SW_NAME_LEN + 1];
static uint8_t           s_fw[3];
static uint16_t          s_seq;
static sw_dedup_t        s_dedup;

static sw_member_t s_members[SW_MAX_MEMBERS];  /* andere Geräte der Gruppe */
static int         s_nmembers;
static uint32_t    s_leader;                   /* gewählter Leiter (auch das eigene Gerät), 0 = keiner */
static volatile int s_act = ACT_OFF;
static int64_t     s_leader_seen;              /* letztes Paket vom Leiter */
static int64_t     s_leader_since;             /* seit wann dieser Leiter gilt */
static volatile bool s_changed = true;

/* Folger */
static sw_sync_t   s_sync;
static uint32_t    s_lnotes[4];                /* vom Leiter angeschlagene Noten */
static float       s_last_bpm = 120.f;
static int64_t     s_offset, s_rtt;
static bool        s_offset_ok;

/* Leiter */
static sw_alloc_t  s_alloc;
static bool        s_alloc_dirty = true;

/* Schwarm-Musik */
static uint8_t  s_lkey_root = 0xFF, s_lkey_scale;  /* Tonart vom Leiter (0xFF = keine) */
/* Tonart erkennen (Leiter oder allein): Tonklassen der gespielten Noten, klingt mit der Zeit ab */
static float    s_hist[12];
static float    s_hist_sum;
static uint8_t  s_akey_root = 0xFF, s_akey_scale;  /* erkannte Tonart (0xFF = noch keine) */
static int64_t  s_akey_t;
/* Dichte: Antworten im laufenden Takt, Filter: zuletzt beantwortete Note */
static int64_t  s_bar_idx = -1;
static int      s_bar_count;
static int64_t  s_last_heard_t;
static uint32_t s_rnd = 0x2545F491u;
typedef struct { uint8_t note, vel, gen; } played_t;
static played_t s_played[32];                      /* hier gespielte Noten, swarm_task meldet sie */
static int      s_played_w, s_played_r;
static portMUX_TYPE s_played_mux = portMUX_INITIALIZER_UNLOCKED;
typedef struct { int64_t due; uint8_t note, vel, gen, on; } ans_t;
static ans_t    s_ans[32];                         /* geplante Antworten (Note an/aus), spielt der Audio-Task */
static portMUX_TYPE s_ans_mux = portMUX_INITIALIZER_UNLOCKED;
static int      s_answers_total;

/* Wiederholungen (TRANSPORT, Note-Off) */
typedef struct { int64_t due; uint8_t len; uint8_t data[40]; } rep_t;
static rep_t s_rep[16];
static portMUX_TYPE s_rep_mux = portMUX_INITIALIZER_UNLOCKED;

/* ---------- Sequenzsperre zwischen swarm_task und Audio-Task ---------- */
typedef struct { volatile uint32_t seq; sw_clock_t c; } clock_box_t;
typedef struct { int64_t t_end; double pos; float bpm; bool playing; } snap_t;
typedef struct { volatile uint32_t seq; snap_t s; } snap_box_t;
static clock_box_t s_clock_box;
static sw_clock_t  s_clock;                    /* Arbeitskopie im swarm_task */
static snap_box_t  s_snap_box;
static sw_gen_t    s_gen;                      /* nur Audio-Task */

static void clock_publish(void)
{
    __atomic_fetch_add(&s_clock_box.seq, 1, __ATOMIC_ACQ_REL);
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    s_clock_box.c = s_clock;
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    __atomic_fetch_add(&s_clock_box.seq, 1, __ATOMIC_ACQ_REL);
}

static bool clock_read(sw_clock_t *out)
{
    for (int tries = 0; tries < 4; tries++) {
        uint32_t a = __atomic_load_n(&s_clock_box.seq, __ATOMIC_ACQUIRE);
        if (a & 1) continue;
        __atomic_thread_fence(__ATOMIC_SEQ_CST);
        *out = s_clock_box.c;
        __atomic_thread_fence(__ATOMIC_SEQ_CST);
        if (__atomic_load_n(&s_clock_box.seq, __ATOMIC_ACQUIRE) == a) return true;
    }
    return false;
}

static bool snap_read(snap_t *out)
{
    for (int tries = 0; tries < 8; tries++) {
        uint32_t a = __atomic_load_n(&s_snap_box.seq, __ATOMIC_ACQUIRE);
        if (a & 1) { taskYIELD(); continue; }
        __atomic_thread_fence(__ATOMIC_SEQ_CST);
        *out = s_snap_box.s;
        __atomic_thread_fence(__ATOMIC_SEQ_CST);
        if (__atomic_load_n(&s_snap_box.seq, __ATOMIC_ACQUIRE) == a) return true;
    }
    return false;
}

/* ------------------------------------------------------------------ */
/* Senden                                                              */
/* ------------------------------------------------------------------ */
#if SW_ESPNOW
static const uint8_t BCAST[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
#endif
static bool udp_everyone(uint8_t type) { return type == SW_HELLO || type == SW_BYE || type == SW_PANIC; }

static int build(sw_msg_t *m, uint8_t type, uint8_t *out, int cap)
{
    m->h.type = type;
    m->h.group = s_cfg.group;
    m->h.flags = s_act == ACT_LEADER ? SW_F_LEADER : 0;
    m->h.src = s_id;
    m->h.seq = __atomic_add_fetch(&s_seq, 1, __ATOMIC_RELAXED);
    return sw_encode(m, out, cap);
}

static void udp_send_to(uint32_t ip, const uint8_t *d, int len)
{
    struct sockaddr_in a = { 0 };
    a.sin_family = AF_INET;
    a.sin_port = htons(SW_UDP_PORT);
    a.sin_addr.s_addr = ip;
    sendto(s_udp, d, (size_t)len, 0, (struct sockaddr *)&a, sizeof(a));
}

static void send_raw(const uint8_t *d, int len)
{
    if (len <= 0) return;
#if SW_ESPNOW
    if (s_espnow_ok) esp_now_send(BCAST, d, (size_t)len);
#endif
    if (!s_udp_ok || s_udp < 0) return;
    if (udp_everyone(d[3])) { udp_send_to(htonl(INADDR_BROADCAST), d, len); return; }
    uint32_t ips[SW_MAX_MEMBERS];
    int n = 0;
    int64_t now = esp_timer_get_time();
    taskENTER_CRITICAL(&s_peer_mux);
    for (int i = 0; i < SW_MAX_MEMBERS; i++)
        if (s_peers[i].ip && now - s_peers[i].last_udp < 4000000 && now - s_peers[i].last_espnow > 3000000)
            ips[n++] = s_peers[i].ip;
    taskEXIT_CRITICAL(&s_peer_mux);
    for (int i = 0; i < n; i++) udp_send_to(ips[i], d, len);
}

/* merkt, über welchen Weg ein Gerät zu hören ist (Rückruf-Kontext: nur kurze Sperre) */
static void note_peer(uint32_t id, const rx_item_t *it)
{
    taskENTER_CRITICAL(&s_peer_mux);
    int k = -1, old = 0;
    for (int i = 0; i < SW_MAX_MEMBERS; i++) {
        if (s_peers[i].id == id) { k = i; break; }
        int64_t ti = s_peers[i].last_udp > s_peers[i].last_espnow ? s_peers[i].last_udp : s_peers[i].last_espnow;
        int64_t to = s_peers[old].last_udp > s_peers[old].last_espnow ? s_peers[old].last_udp : s_peers[old].last_espnow;
        if (ti < to) old = i;
    }
    if (k < 0) { k = old; memset(&s_peers[k], 0, sizeof(s_peers[k])); s_peers[k].id = id; }
    if (it->via == VIA_UDP) { s_peers[k].ip = it->ip; s_peers[k].last_udp = it->t; }
    else s_peers[k].last_espnow = it->t;
    taskEXIT_CRITICAL(&s_peer_mux);
}

static char peer_via(uint32_t id, int64_t now)
{
    char c = '-';
    taskENTER_CRITICAL(&s_peer_mux);
    for (int i = 0; i < SW_MAX_MEMBERS; i++) if (s_peers[i].id == id) {
        bool e = now - s_peers[i].last_espnow < 4000000, u = now - s_peers[i].last_udp < 4000000;
        c = e && u ? 'b' : e ? 'e' : u ? 'u' : '-';
    }
    taskEXIT_CRITICAL(&s_peer_mux);
    return c;
}

static void send_msg(sw_msg_t *m, uint8_t type)
{
    uint8_t buf[SW_MAX_PACKET];
    int n = build(m, type, buf, sizeof(buf));
    send_raw(buf, n);
}

/* Paket jetzt senden und nach delay_us einmal mit Flag „Wiederholung“ (gleiche Nummer) */
static void send_twice(sw_msg_t *m, uint8_t type, int64_t delay_us)
{
    uint8_t buf[40];
    int n = build(m, type, buf, sizeof(buf));
    if (n <= 0) return;
    send_raw(buf, n);
    buf[5] |= SW_F_REPEAT;
    int64_t due = esp_timer_get_time() + delay_us;
    taskENTER_CRITICAL(&s_rep_mux);
    for (int i = 0; i < 16; i++) if (!s_rep[i].len) { s_rep[i].due = due; s_rep[i].len = (uint8_t)n; memcpy(s_rep[i].data, buf, n); break; }
    taskEXIT_CRITICAL(&s_rep_mux);
}

static void send_repeats(int64_t now)
{
    for (int i = 0; i < 16; i++) {
        rep_t r = { 0 };
        taskENTER_CRITICAL(&s_rep_mux);
        if (s_rep[i].len && now >= s_rep[i].due) { r = s_rep[i]; s_rep[i].len = 0; }
        taskEXIT_CRITICAL(&s_rep_mux);
        if (r.len) send_raw(r.data, r.len);
    }
}

/* ------------------------------------------------------------------ */
/* Empfang (WLAN-Task)                                                 */
/* ------------------------------------------------------------------ */
#if SW_ESPNOW
static void on_recv(const esp_now_recv_info_t *info, const uint8_t *data, int len)
{
    if (!s_rxq || len < SW_HDR_LEN || len > SW_MAX_PACKET || data[0] != 0x4D || data[1] != 0x57) return;
    rx_item_t it;
    it.t = esp_timer_get_time();
    it.ip = 0;
    it.via = VIA_ESPNOW;
    it.len = (uint8_t)len;
    memcpy(it.data, data, len);
    memcpy(it.mac, info && info->src_addr ? info->src_addr : BCAST, 6);
    xQueueSend(s_rxq, &it, 0);
}
#endif

static void udp_task(void *arg)
{
    (void)arg;
    rx_item_t it;
    for (;;) {
        struct sockaddr_in from;
        socklen_t fl = sizeof(from);
        int len = recvfrom(s_udp, it.data, sizeof(it.data), 0, (struct sockaddr *)&from, &fl);
        if (len < 0) { vTaskDelay(pdMS_TO_TICKS(100)); continue; }
        it.t = esp_timer_get_time();
        if (len < SW_HDR_LEN || it.data[0] != 0x4D || it.data[1] != 0x57 || !s_rxq) continue;
        it.ip = from.sin_addr.s_addr;
        it.via = VIA_UDP;
        it.len = (uint8_t)len;
        memset(it.mac, 0, 6);
        xQueueSend(s_rxq, &it, 0);
    }
}

/* ------------------------------------------------------------------ */
/* Mitglieder und Rollen                                               */
/* ------------------------------------------------------------------ */
static void self_hello(sw_hello_t *h)
{
    memset(h, 0, sizeof(*h));
#if CONFIG_IDF_TARGET_ESP32P4
    h->platform = SW_PLATFORM_PRO;
#else
    h->platform = SW_PLATFORM_MINI;
#endif
    memcpy(h->fw, s_fw, 3);
    h->role = s_cfg.role;
    h->prio = s_cfg.prio;
    int fv = SYNTH_MAX_VOICES - synth_active_voices();
    h->free_voices = (uint8_t)(fv < 0 ? 0 : fv);
    h->engine = (uint8_t)synth_get_param(P_ENGINE);
    strlcpy(h->name, s_name, sizeof(h->name));
}

static int member_index(uint32_t id)
{
    for (int i = 0; i < s_nmembers; i++) if (s_members[i].id == id) return i;
    return -1;
}

static void leader_notes_off(void)
{
    for (int n = 0; n < 128; n++)
        if (s_lnotes[n >> 5] & (1u << (n & 31))) synth_midi(0x80, (uint8_t)n, 0);
    memset(s_lnotes, 0, sizeof(s_lnotes));
}

static void update_roles(int64_t now)
{
    /* Mitglieder ohne HELLO seit 3 s entfernen */
    for (int i = 0; i < s_nmembers;) {
        if (now - s_members[i].last_seen > 3000000) {
            ESP_LOGI(TAG, "%s (%08" PRIx32 ") nicht mehr erreichbar", s_members[i].hello.name, s_members[i].id);
            s_members[i] = s_members[--s_nmembers];
            s_changed = true;
            s_alloc_dirty = true;
        } else i++;
    }

    int act;
    uint32_t leader = 0;
    if (!s_cfg.on || !link_ok()) {
        act = ACT_OFF;
    } else {
        sw_member_t all[SW_MAX_MEMBERS + 1];
        int n = 0;
        all[n].id = s_id; all[n].last_seen = now; self_hello(&all[n].hello); n++;
        for (int i = 0; i < s_nmembers; i++) all[n++] = s_members[i];
        leader = sw_elect(all, n);
        act = leader == 0 ? ACT_ALONE : leader == s_id ? ACT_LEADER : ACT_FOLLOWER;
    }

    if (leader != s_leader || act != s_act) {
        bool was_follower = s_act == ACT_FOLLOWER;
        ESP_LOGI(TAG, "Rolle: %s, Leiter %08" PRIx32, ACT_NAMES[act], leader);
        if (was_follower) leader_notes_off();
        s_leader = leader;
        s_act = act;
        s_leader_since = now;
        s_leader_seen = now;
        s_changed = true;
        s_alloc_dirty = true;
        sw_sync_reset(&s_sync);
        s_offset_ok = false;
        if (act == ACT_FOLLOWER) {
            sw_clock_reset(&s_clock);
            clock_publish();
            seq_follow(true, s_last_bpm);
        } else {
            seq_follow(false, 0.f);
            if (was_follower) { sw_clock_reset(&s_clock); clock_publish(); }
        }
    }

    /* Folger: 2 s nichts vom Leiter → seine Noten beenden (der Takt läuft frei weiter) */
    if (s_act == ACT_FOLLOWER && now - s_leader_seen > 2000000 && (s_lnotes[0] | s_lnotes[1] | s_lnotes[2] | s_lnotes[3]))
        leader_notes_off();
}

/* ------------------------------------------------------------------ */
/* Schwarm-Musik                                                       */
/* ------------------------------------------------------------------ */
static void push_played(uint8_t note, uint8_t vel, uint8_t gen)
{
    taskENTER_CRITICAL(&s_played_mux);
    int next = (s_played_w + 1) & 31;
    if (next != s_played_r) { s_played[s_played_w] = (played_t){ note, vel, gen }; s_played_w = next; }
    taskEXIT_CRITICAL(&s_played_mux);
}

void swarm_note_played(uint8_t status, uint8_t note, uint8_t vel)
{
    if (s_act == ACT_OFF || (status & 0xF0) != 0x90 || !vel) return;
    push_played(note & 127, vel & 127, 0);
}

static void key_count(uint8_t note, uint8_t vel);

/* hier gespielte Noten an die anderen melden (swarm_task) */
static void send_played(void)
{
    for (;;) {
        played_t pl;
        bool got = false;
        taskENTER_CRITICAL(&s_played_mux);
        if (s_played_r != s_played_w) { pl = s_played[s_played_r]; s_played_r = (s_played_r + 1) & 31; got = true; }
        taskEXIT_CRITICAL(&s_played_mux);
        if (!got) break;
        sw_msg_t m = { 0 };
        m.u.played.note = pl.note; m.u.played.vel = pl.vel; m.u.played.gen = pl.gen;
        send_msg(&m, SW_PLAYED);
        if (!pl.gen) key_count(pl.note, pl.vel);
    }
}

static void key_now(uint8_t *root, uint8_t *scale)
{
    if (s_act == ACT_FOLLOWER && s_lkey_root < 12) { *root = s_lkey_root; *scale = s_lkey_scale; }
    else if (s_cfg.autokey && s_akey_root < 12) { *root = s_akey_root; *scale = s_akey_scale; }
    else { *root = s_cfg.root % 12; *scale = s_cfg.scale % SW_NUM_SCALES; }
}

/* gespielte Note (eigene oder gehörte, nur Generation 0) für die Tonart zählen (swarm_task) */
static void key_count(uint8_t note, uint8_t vel)
{
    float w = 0.5f + vel / 254.f;
    s_hist[note % 12] += w;
    s_hist_sum += w;
}

/* alle 2 s: Tonart neu schätzen; ein Wechsel gilt erst, wenn dieselbe neue Tonart zweimal hintereinander
 * am besten passt (swarm_task) */
static void key_update(int64_t now)
{
    static uint8_t cand_r = 0xFF, cand_s;
    if (now - s_akey_t < 2000000) return;
    s_akey_t = now;
    if (s_hist_sum >= 6.f) {                           /* sonst zu wenig Noten */
        uint8_t r, sc;
        float q = sw_key_detect(s_hist, &r, &sc);
        if (q >= 0.5f && (r != s_akey_root || sc != s_akey_scale)) {
            if (s_akey_root >= 12 || (r == cand_r && sc == cand_s)) {
                s_akey_root = r; s_akey_scale = sc;
                s_alloc_dirty = true;                  /* KEY gleich mit senden */
                s_changed = true;
                cand_r = 0xFF;
                ESP_LOGI(TAG, "Tonart erkannt: %u %s (%.2f)", r, sc == SW_SCALE_MINOR ? "Moll" : "Dur", (double)q);
            } else {
                cand_r = r; cand_s = sc;
            }
        } else {
            cand_r = 0xFF;
        }
    }
    for (int i = 0; i < 12; i++) s_hist[i] *= 0.75f;  /* ältere Noten zählen weniger */
    s_hist_sum *= 0.75f;
}

/* Raster des gemeinsamen Takts: Position in Ticks zur eigenen Zeit t. false = kein laufender Takt. */
static bool grid_pos(int64_t t, double *pos, double *tpus)
{
    if (s_act == ACT_FOLLOWER && s_clock.valid && s_clock.running) {
        *pos = sw_clock_pos(&s_clock, t);
        *tpus = s_clock.ticks_per_us;
        return true;
    }
    snap_t sn;
    if (snap_read(&sn) && sn.playing && sn.bpm > 0.f) {
        *tpus = (double)sn.bpm * SW_PPQN / 60e6;
        *pos = sn.pos + (double)(t - sn.t_end) * *tpus;
        return true;
    }
    return false;
}

static void ans_put(int64_t due, uint8_t note, uint8_t vel, uint8_t gen, uint8_t on)
{
    taskENTER_CRITICAL(&s_ans_mux);
    for (int i = 0; i < 32; i++)
        if (!s_ans[i].due) { s_ans[i] = (ans_t){ due, note, vel, gen, on }; break; }
    taskEXIT_CRITICAL(&s_ans_mux);
}

/* Auf eine gehörte Note antworten: Antwort im Raster des gemeinsamen Takts planen (sonst nach dem Tempo) */
static void respond(const sw_played_t *pl, int64_t heard_t)
{
    if (!s_cfg.resp) return;
    double pos = 0., tpus = 0.;
    bool grid = grid_pos(heard_t, &pos, &tpus);
    if (!grid || tpus <= 0.) { tpus = (double)seq_tempo() * SW_PPQN / 60e6; }
    /* Filter: nur Noten auf Zählzeiten oder am Taktanfang (ohne Takt: Mindestabstand) */
    if (s_cfg.filt != FILT_ALL) {
        double span = s_cfg.filt == FILT_BAR ? 96. : 24.;
        if (grid) {
            double ph = fmod(pos, span);
            if (ph > 3. && ph < span - 3.) return;
        } else if (s_last_heard_t && (double)(heard_t - s_last_heard_t) * tpus < span - 3.) {
            return;
        }
        s_last_heard_t = heard_t;
    }
    /* Dichte: höchstens maxbar Antworten je Takt */
    int64_t bar = grid ? (int64_t)floor(pos / 96.) : (int64_t)((double)heard_t * tpus / 96.);
    if (bar != s_bar_idx) { s_bar_idx = bar; s_bar_count = 0; }
    if (s_cfg.maxbar && s_bar_count >= s_cfg.maxbar) return;
    sw_resp_cfg_t c = { s_cfg.character, s_cfg.prob, s_cfg.delay, s_cfg.depth, s_cfg.octave, 0, 0 };
    key_now(&c.root, &c.scale);
    s_rnd = s_rnd * 1664525u + 1013904223u + (uint32_t)heard_t;
    sw_answer_t a;
    if (!sw_respond(&c, pl->note, pl->vel, pl->gen, s_rnd, &a)) return;
    s_bar_count++;
    double step_us = 6. / tpus;                       /* ein Sechzehntel */
    for (int i = 0; i < a.n; i++) {
        int64_t due;
        if (grid) {
            double target = (floor(pos / 6.) + a.at[i]) * 6.;
            due = heard_t + (int64_t)((target - pos) / tpus);
        } else {
            due = heard_t + (int64_t)(a.at[i] * step_us);
        }
        int64_t off = due + (int64_t)(a.len * step_us / 2.);
        ans_put(due, a.note[i], a.vel[i], a.gen, 1);
        ans_put(off, a.note[i], 0, a.gen, 0);
    }
    s_answers_total++;
}

/* Audio-Task: fällige Antworten spielen */
static void play_answers(int64_t now)
{
    for (int i = 0; i < 32; i++) {
        ans_t a = { 0 };
        taskENTER_CRITICAL(&s_ans_mux);
        if (s_ans[i].due && s_ans[i].due <= now) { a = s_ans[i]; s_ans[i].due = 0; }
        taskEXIT_CRITICAL(&s_ans_mux);
        if (!a.due) continue;
        if (a.on) { synth_midi(0x90, a.note, a.vel); push_played(a.note, a.vel, a.gen); }
        else synth_midi(0x80, a.note, 0);
    }
}

/* ------------------------------------------------------------------ */
/* Pakete auswerten                                                    */
/* ------------------------------------------------------------------ */
static bool for_me(uint32_t target) { return target == 0 || target == s_id; }

static bool remote_allowed(void)
{
    if (!s_cfg.accept) return false;
    int k = member_index(s_leader);
    /* Parameter-Nummern können sich zwischen Versionen ändern: nur bei gleicher Haupt- und Nebenversion */
    return k >= 0 && s_members[k].hello.fw[0] == s_fw[0] && s_members[k].hello.fw[1] == s_fw[1];
}

static void handle_packet(const rx_item_t *it)
{
    sw_msg_t m;
    if (!sw_decode(it->data, it->len, &m)) return;
    if (m.h.group != s_cfg.group || m.h.src == s_id || !m.h.src) return;
    note_peer(m.h.src, it);
    if (!sw_dedup_check(&s_dedup, m.h.src, m.h.seq)) return;

    if (m.h.type == SW_HELLO) {
        int k = member_index(m.h.src);
        if (k < 0) {
            if (s_nmembers >= SW_MAX_MEMBERS) return;
            k = s_nmembers++;
            s_members[k].id = m.h.src;
            ESP_LOGI(TAG, "neu im Schwarm: %s (%08" PRIx32 ")", m.u.hello.name, m.h.src);
            s_changed = true;
            s_alloc_dirty = true;
        } else if (s_members[k].hello.role != m.u.hello.role || s_members[k].hello.prio != m.u.hello.prio) {
            s_changed = true;
        }
        s_members[k].hello = m.u.hello;
        s_members[k].last_seen = it->t;
        if (m.h.src == s_leader) s_leader_seen = it->t;
        return;
    }
    if (m.h.type == SW_BYE) {
        int k = member_index(m.h.src);
        if (k >= 0) { s_members[k] = s_members[--s_nmembers]; s_changed = true; s_alloc_dirty = true; }
        return;
    }
    if (m.h.type == SW_PANIC) { synth_panic(); memset(s_lnotes, 0, sizeof(s_lnotes)); return; }
    if (m.h.type == SW_PLAYED) {
        if (s_act == ACT_OFF) return;
        if (!m.u.played.gen) key_count(m.u.played.note, m.u.played.vel);
        respond(&m.u.played, it->t);
        return;
    }

    if (s_act == ACT_LEADER) {
        if (m.h.type == SW_SYNC_REQ) {
            sw_msg_t r = { 0 };
            r.u.sync_resp.target = m.h.src;
            r.u.sync_resp.t1 = m.u.sync_req.t1;
            r.u.sync_resp.t2 = (uint64_t)it->t;
            r.u.sync_resp.t3 = (uint64_t)esp_timer_get_time();
            send_msg(&r, SW_SYNC_RESP);
        }
        return;
    }
    if (s_act != ACT_FOLLOWER || m.h.src != s_leader) return;
    s_leader_seen = it->t;

    switch (m.h.type) {
    case SW_SYNC_RESP:
        if (m.u.sync_resp.target == s_id) {
            sw_sync_add(&s_sync, (int64_t)m.u.sync_resp.t1, (int64_t)m.u.sync_resp.t2, (int64_t)m.u.sync_resp.t3, it->t);
            s_offset_ok = sw_sync_offset(&s_sync, &s_offset, &s_rtt);
        }
        break;
    case SW_BEAT:
        s_last_bpm = m.u.beat.bpm;
        if (!s_offset_ok) break;                  /* erst nach dem ersten Zeitabgleich */
        sw_clock_beat(&s_clock, &m.u.beat, s_offset);
        clock_publish();
        seq_follow(true, s_last_bpm);
        break;
    case SW_TRANSPORT:
        if (!s_offset_ok) break;
        sw_clock_transport(&s_clock, &m.u.transport, s_last_bpm, s_offset);
        clock_publish();
        break;
    case SW_KEY:
        if (s_lkey_root != m.u.key.root || s_lkey_scale != m.u.key.scale) s_changed = true;
        s_lkey_root = m.u.key.root;
        s_lkey_scale = m.u.key.scale;
        break;
    case SW_NOTE:
        if (!for_me(m.u.note.target)) break;
        {
            uint8_t st = m.u.note.status, n = m.u.note.note & 127, v = m.u.note.vel;
            bool on = (st & 0xF0) == 0x90 && v;
            if (on) s_lnotes[n >> 5] |= 1u << (n & 31); else s_lnotes[n >> 5] &= ~(1u << (n & 31));
            synth_midi(st, n, v);
        }
        break;
    case SW_PARAM:
        if (for_me(m.u.param.target) && remote_allowed() && m.u.param.param < NUM_PARAMS)
            synth_set_param(m.u.param.param, m.u.param.value);
        break;
    case SW_PRESET:
        if (for_me(m.u.preset.target) && remote_allowed() && m.u.preset.bank < PRESET_BANKS) {
            int idx = PRESET_INDEX(m.u.preset.bank, m.u.preset.slot % PRESET_SLOTS);
            if (preset_load(idx) == ESP_OK) {
                char msg[16];
                snprintf(msg, sizeof(msg), "preset %d", idx);
                web_broadcast(msg);
            }
        }
        break;
    case SW_PATTERN:
        if (for_me(m.u.pattern.target) && remote_allowed() && m.u.pattern.index < PATTERN_TOTAL) {
            if (pattern_load(m.u.pattern.index, false) == ESP_OK) web_broadcast("seqreload");
        }
        break;
    default:
        break;
    }
}

/* ------------------------------------------------------------------ */
/* Leiter: Takt senden                                                 */
/* ------------------------------------------------------------------ */
static bool    s_was_playing;
static int64_t s_last_beat_t;
static int64_t s_last_quarter = -1;

static void beat_from_snap(const snap_t *sn, sw_beat_t *b)
{
    double fl = floor(sn->pos < 0. ? 0. : sn->pos);
    double tp = (double)sn->bpm * SW_PPQN / 60e6;
    b->tick = (uint32_t)fl;
    b->t_us = (uint64_t)(sn->t_end - (int64_t)((sn->pos - fl) / (tp > 0. ? tp : 1e-9)));
    b->bpm = sn->bpm;
    b->running = sn->playing;
    b->pattern = (uint16_t)(pattern_current() < 0 ? 0 : pattern_current());
}

static void leader_clock(int64_t now)
{
    snap_t sn;
    if (!snap_read(&sn)) return;
    sw_msg_t m = { 0 };
    if (sn.playing != s_was_playing) {
        s_was_playing = sn.playing;
        sw_beat_t b; beat_from_snap(&sn, &b);
        m.u.transport.cmd = sn.playing ? SW_TR_START : SW_TR_STOP;
        m.u.transport.t_us = b.t_us;
        m.u.transport.tick = b.tick;
        send_twice(&m, SW_TRANSPORT, 10000);
        s_last_quarter = -1;
    }
    int64_t quarter = sn.playing ? (int64_t)floor(sn.pos / SW_PPQN) : -1;
    if ((sn.playing && quarter != s_last_quarter) || now - s_last_beat_t > 250000) {
        s_last_quarter = quarter;
        s_last_beat_t = now;
        memset(&m, 0, sizeof(m));
        beat_from_snap(&sn, &m.u.beat);
        send_msg(&m, SW_BEAT);
    }
}

/* ------------------------------------------------------------------ */
/* Leiter: Notenverteilung                                             */
/* ------------------------------------------------------------------ */
static int64_t s_last_map_t;

static void leader_voicemap(int64_t now)
{
    if (!s_alloc_dirty && now - s_last_map_t < 5000000) return;
    uint32_t ids[SW_MAX_MEMBERS];
    int n = 0;
    ids[n++] = s_id;
    for (int i = 0; i < s_nmembers && n < SW_MAX_MEMBERS; i++) ids[n++] = s_members[i].id;
    taskENTER_CRITICAL(&s_alloc_mux);
    if (s_alloc.mode != s_cfg.mode) { uint32_t keep[128]; memcpy(keep, s_alloc.owner, sizeof(keep)); sw_alloc_init(&s_alloc, s_cfg.mode); memcpy(s_alloc.owner, keep, sizeof(keep)); }
    sw_alloc_members(&s_alloc, ids, n);
    sw_msg_t m = { 0 };
    m.u.voicemap.mode = s_alloc.mode;
    m.u.voicemap.count = (uint8_t)s_alloc.n;
    for (int i = 0; i < s_alloc.n; i++) {
        m.u.voicemap.m[i].id = s_alloc.id[i];
        m.u.voicemap.m[i].voices = s_alloc.active[i];
        m.u.voicemap.m[i].lo = s_alloc.lo[i];
        m.u.voicemap.m[i].hi = s_alloc.hi[i];
    }
    taskEXIT_CRITICAL(&s_alloc_mux);
    s_alloc_dirty = false;
    s_last_map_t = now;
    send_msg(&m, SW_VOICEMAP);
    memset(&m, 0, sizeof(m));
    key_now(&m.u.key.root, &m.u.key.scale);           /* gemeinsame Tonart (eingestellt oder erkannt) */
    send_msg(&m, SW_KEY);
}

static void announce_live(uint8_t status, uint8_t note, uint8_t vel)
{
    synth_perf_t p;
    synth_get_perf(&p);
    if (!p.arp_on) swarm_note_played(status, note, vel);   /* mit Arpeggiator meldet er seine eigenen Noten */
}

bool swarm_route_note(uint8_t status, uint8_t note, uint8_t vel)
{
    if (s_act != ACT_LEADER || s_cfg.mode == SW_MAP_OFF) { announce_live(status, note, vel); return true; }
    bool on = (status & 0xF0) == 0x90 && vel;
    uint32_t target;
    taskENTER_CRITICAL(&s_alloc_mux);
    target = on ? sw_alloc_note_on(&s_alloc, note) : sw_alloc_note_off(&s_alloc, note);
    taskEXIT_CRITICAL(&s_alloc_mux);
    if (target == s_id || target == 0) announce_live(status, note, vel);
    if (target == s_id) return true;                   /* spielt nur hier */
    sw_msg_t m = { 0 };
    m.u.note.target = target;
    m.u.note.status = status;
    m.u.note.note = note & 127;
    m.u.note.vel = vel & 127;
    if (on) send_msg(&m, SW_NOTE);
    else    send_twice(&m, SW_NOTE, 20000);            /* Note-Off wird einmal wiederholt */
    return target == 0;                                /* Layer: auch hier, sonst nur beim Ziel */
}

/* ------------------------------------------------------------------ */
/* Leiter: Fernsteuerung                                               */
/* ------------------------------------------------------------------ */
static float   s_sent[NUM_PARAMS];
static int     s_sent_preset = -2, s_sent_pattern = -2;
static bool    s_sent_valid;

static void leader_remote(void)
{
    if (!s_cfg.send) { s_sent_valid = false; return; }
    sw_msg_t m;
    int pr = preset_current();
    if (pr != s_sent_preset) {
        s_sent_preset = pr;
        if (pr >= 0 && s_sent_valid) {
            memset(&m, 0, sizeof(m));
            m.u.preset.bank = m.u.preset.engine = (uint8_t)(pr / PRESET_SLOTS);
            m.u.preset.slot = (uint8_t)(pr % PRESET_SLOTS);
            send_msg(&m, SW_PRESET);
        }
    }
    int pt = pattern_current();
    if (pt != s_sent_pattern) {
        s_sent_pattern = pt;
        if (pt >= 0 && s_sent_valid) {
            memset(&m, 0, sizeof(m));
            m.u.pattern.index = (uint16_t)pt;
            send_msg(&m, SW_PATTERN);
        }
    }
    /* Parameter: Abweichungen zum zuletzt gesendeten Stand, höchstens 16 je Durchlauf */
    int sent = 0;
    for (int i = 0; i < NUM_PARAMS && sent < 16; i++) {
        float v = synth_get_param(i);
        if (s_sent_valid && v == s_sent[i]) continue;
        s_sent[i] = v;
        if (!s_sent_valid) continue;
        memset(&m, 0, sizeof(m));
        m.u.param.param = (uint16_t)i;
        m.u.param.value = v;
        send_msg(&m, SW_PARAM);
        sent++;
    }
    s_sent_valid = true;
}

/* ------------------------------------------------------------------ */
/* Task                                                                */
/* ------------------------------------------------------------------ */
static void swarm_task(void *arg)
{
    (void)arg;
    int64_t last_hello = 0, last_sync = 0, last_remote = 0;
    rx_item_t it;
    for (;;) {
        bool got = xQueueReceive(s_rxq, &it, pdMS_TO_TICKS(5)) == pdTRUE;
        int64_t now = esp_timer_get_time();
        xSemaphoreTake(s_lock, portMAX_DELAY);
        if (got && s_cfg.on) {
            handle_packet(&it);
            while (xQueueReceive(s_rxq, &it, 0) == pdTRUE) handle_packet(&it);
        }
        update_roles(now);
        if (s_act != ACT_OFF) {
            if (now - last_hello >= 1000000) {
                last_hello = now;
                sw_msg_t m = { 0 };
                self_hello(&m.u.hello);
                send_msg(&m, SW_HELLO);
            }
            if (s_act == ACT_FOLLOWER) {
                int64_t iv = now - s_leader_since < 10000000 ? 250000 : 2000000;
                if (now - last_sync >= iv) {
                    last_sync = now;
                    sw_msg_t m = { 0 };
                    m.u.sync_req.t1 = (uint64_t)esp_timer_get_time();
                    send_msg(&m, SW_SYNC_REQ);
                }
            }
            if (s_cfg.autokey && s_act != ACT_FOLLOWER) key_update(now);
            if (s_act == ACT_LEADER) {
                leader_clock(now);
                leader_voicemap(now);
                if (now - last_remote >= 33000) { last_remote = now; leader_remote(); }
            } else {
                s_sent_valid = false;
                s_was_playing = false;
            }
        }
        xSemaphoreGive(s_lock);
        if (s_act != ACT_OFF) send_played();
        else { taskENTER_CRITICAL(&s_played_mux); s_played_r = s_played_w; taskEXIT_CRITICAL(&s_played_mux); }
        send_repeats(now);
    }
}

/* ------------------------------------------------------------------ */
/* Audio-Task                                                          */
/* ------------------------------------------------------------------ */
void swarm_audio_pre(int64_t now_us)
{
    if (!s_started) return;
    play_answers(now_us);
    if (s_act != ACT_FOLLOWER) {
        if (s_gen.playing) sw_gen_reset(&s_gen);
        return;
    }
    sw_clock_t c;
    if (!clock_read(&c)) return;                       /* gerade in Arbeit: im nächsten Block */
    sw_gen_out_t o;
    sw_gen_step(&s_gen, &c, now_us, &o);
    if (o.stop) seq_midi_realtime(0xFC);
    if (o.locate) seq_locate(o.locate_tick);
    for (int i = 0; i < o.ticks; i++) seq_midi_realtime(0xF8);
}

void swarm_audio_post(int64_t now_us, int64_t block_us)
{
    if (!s_started) return;
    __atomic_fetch_add(&s_snap_box.seq, 1, __ATOMIC_ACQ_REL);
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    s_snap_box.s.t_end = now_us + block_us;
    s_snap_box.s.pos = seq_position_ticks();
    s_snap_box.s.bpm = seq_tempo();
    s_snap_box.s.playing = seq_is_playing();
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    __atomic_fetch_add(&s_snap_box.seq, 1, __ATOMIC_ACQ_REL);
}

bool swarm_following(void) { return s_act == ACT_FOLLOWER; }

/* ------------------------------------------------------------------ */
/* Start, Weboberfläche                                                */
/* ------------------------------------------------------------------ */
static void udp_start(void)
{
    if (s_udp >= 0) return;
    int fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (fd < 0) { ESP_LOGE(TAG, "UDP-Socket fehlt"); return; }
    int one = 1;
    setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &one, sizeof(one));
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    struct sockaddr_in a = { 0 };
    a.sin_family = AF_INET;
    a.sin_port = htons(SW_UDP_PORT);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(fd, (struct sockaddr *)&a, sizeof(a)) < 0) { ESP_LOGE(TAG, "UDP-Port %d belegt", SW_UDP_PORT); close(fd); return; }
    s_udp = fd;
    if (xTaskCreatePinnedToCore(udp_task, "swarm_udp", 3072, NULL, 6, NULL, 0) != pdPASS) {
        ESP_LOGE(TAG, "UDP-Task startet nicht"); close(fd); s_udp = -1; return;
    }
    s_udp_ok = true;
    ESP_LOGI(TAG, "UDP bereit (Port %d)", SW_UDP_PORT);
}

static void espnow_start(void)
{
#if !SW_ESPNOW
    udp_start();
#else
    udp_start();
    if (s_espnow_ok) return;
    esp_err_t err = esp_now_init();
    if (err != ESP_OK) { ESP_LOGE(TAG, "ESP-NOW startet nicht: %s", esp_err_to_name(err)); return; }
    esp_now_register_recv_cb(on_recv);
    esp_now_peer_info_t peer = { 0 };
    memcpy(peer.peer_addr, BCAST, 6);
    peer.channel = 0;                                  /* aktueller Kanal des WLANs */
    peer.ifidx = wifi_is_ap_mode() ? WIFI_IF_AP : WIFI_IF_STA;
    peer.encrypt = false;
    err = esp_now_add_peer(&peer);
    if (err != ESP_OK && err != ESP_ERR_ESPNOW_EXIST) {
        ESP_LOGE(TAG, "ESP-NOW-Rundsendung nicht möglich: %s", esp_err_to_name(err));
        esp_now_deinit();
        return;
    }
    s_espnow_ok = true;
    ESP_LOGI(TAG, "ESP-NOW bereit (%s)", wifi_is_ap_mode() ? "Access Point" : "WLAN");
#endif
}

void swarm_start(void)
{
    if (s_started) return;
    cfg_load();
    uint8_t mac[6] = { 0 };
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    s_id = (uint32_t)mac[2] << 24 | (uint32_t)mac[3] << 16 | (uint32_t)mac[4] << 8 | mac[5];
    if (!s_id) s_id = 1;
    snprintf(s_name, sizeof(s_name), "%.10s-%02x%02x", CONFIG_SYNTH_HOSTNAME, mac[4], mac[5]);
    unsigned a = 0, b = 0, c = 0;
    sscanf(esp_app_get_description()->version, "%u.%u.%u", &a, &b, &c);
    s_fw[0] = (uint8_t)a; s_fw[1] = (uint8_t)b; s_fw[2] = (uint8_t)c;
    sw_alloc_init(&s_alloc, s_cfg.mode);
    sw_clock_reset(&s_clock);
    /* Empfangspuffer (16 × 272 Byte) im PSRAM, der interne Speicher wird für WLAN und Webserver gebraucht */
    s_rxq = xQueueCreateWithCaps(16, sizeof(rx_item_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s_rxq) s_rxq = xQueueCreate(16, sizeof(rx_item_t));
    s_lock = xSemaphoreCreateMutex();
    if (!s_rxq || !s_lock) { ESP_LOGE(TAG, "kein Speicher"); return; }
    if (s_cfg.on) espnow_start();
    s_started = true;
    xTaskCreatePinnedToCore(swarm_task, "swarm", 4096, NULL, 5, NULL, 0);
    ESP_LOGI(TAG, "MES-Swarm %s, Gerät %s (%08" PRIx32 "), Gruppe %u", s_cfg.on ? "an" : "aus", s_name, s_id, s_cfg.group);
}

bool swarm_command(const char *key, int v)
{
    if (!s_started || !key) return false;
    xSemaphoreTake(s_lock, portMAX_DELAY);
    bool ok = true;
    if      (!strcmp(key, "on"))     { s_cfg.on = v != 0; if (s_cfg.on) espnow_start(); else { sw_msg_t m = { 0 }; send_msg(&m, SW_BYE); } }
    else if (!strcmp(key, "role"))   s_cfg.role = (uint8_t)(v < 0 || v > 2 ? SW_ROLE_AUTO : v);
    else if (!strcmp(key, "group"))  { s_cfg.group = (uint8_t)(v < 0 ? 0 : v > 15 ? 15 : v); s_nmembers = 0; s_alloc_dirty = true; }
    else if (!strcmp(key, "prio"))   s_cfg.prio = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
    else if (!strcmp(key, "mode"))   { s_cfg.mode = (uint8_t)(v < 0 || v > 3 ? 0 : v); s_alloc_dirty = true; }
    else if (!strcmp(key, "send"))   s_cfg.send = v != 0;
    else if (!strcmp(key, "accept")) s_cfg.accept = v != 0;
    else if (!strcmp(key, "resp"))   s_cfg.resp = v != 0;
    else if (!strcmp(key, "char"))   s_cfg.character = (uint8_t)(v < 0 || v >= SW_NUM_CHARS ? 0 : v);
    else if (!strcmp(key, "prob"))   s_cfg.prob = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
    else if (!strcmp(key, "delay"))  s_cfg.delay = (uint8_t)(v < 1 ? 1 : v > 16 ? 16 : v);
    else if (!strcmp(key, "depth"))  s_cfg.depth = (uint8_t)(v < 1 ? 1 : v > SW_MAX_GEN ? SW_MAX_GEN : v);
    else if (!strcmp(key, "oct"))    s_cfg.octave = (int8_t)(v < -2 ? -2 : v > 2 ? 2 : v);
    else if (!strcmp(key, "root"))   { s_cfg.root = (uint8_t)(v < 0 || v > 11 ? 0 : v); s_alloc_dirty = true; }
    else if (!strcmp(key, "scale"))  { s_cfg.scale = (uint8_t)(v < 0 || v >= SW_NUM_SCALES ? 0 : v); s_alloc_dirty = true; }
    else if (!strcmp(key, "autokey")) { s_cfg.autokey = v != 0; s_alloc_dirty = true; }
    else if (!strcmp(key, "maxbar")) s_cfg.maxbar = (uint8_t)(v < 0 ? 0 : v > 16 ? 16 : v);
    else if (!strcmp(key, "filt"))   s_cfg.filt = (uint8_t)(v < 0 || v > 2 ? 0 : v);
    else if (!strcmp(key, "panic"))  { sw_msg_t m = { 0 }; send_msg(&m, SW_PANIC); synth_panic(); }
    else ok = false;
    if (ok && strcmp(key, "panic")) cfg_save();
    s_changed = true;
    xSemaphoreGive(s_lock);
    return ok;
}

size_t swarm_status_json(char *b, size_t cap)
{
    if (!s_started) return (size_t)snprintf(b, cap, "{\"available\":false}");
    uint8_t ch = 0;
#if SW_ESPNOW
    wifi_second_chan_t sc;
    esp_wifi_get_channel(&ch, &sc);
#endif
    xSemaphoreTake(s_lock, portMAX_DELAY);
    int64_t now = esp_timer_get_time();
    uint8_t kr, ks;
    key_now(&kr, &ks);
    size_t n = (size_t)snprintf(b, cap,
        "{\"available\":true,\"on\":%d,\"ok\":%d,\"role\":%u,\"group\":%u,\"prio\":%u,\"mode\":%u,\"send\":%u,\"accept\":%u,"
        "\"id\":\"%08" PRIx32 "\",\"name\":\"%s\",\"channel\":%u,\"ap\":%d,\"act\":\"%s\",\"leader\":\"%08" PRIx32 "\","
        "\"synced\":%d,\"offset\":%lld,\"rtt\":%lld,"
        "\"resp\":%u,\"char\":%u,\"prob\":%u,\"delay\":%u,\"depth\":%u,\"oct\":%d,\"root\":%u,\"scale\":%u,"
        "\"kroot\":%u,\"kscale\":%u,\"answers\":%d,\"autokey\":%u,\"maxbar\":%u,\"filt\":%u,\"detected\":%d,\"espnow\":%d,\"udp\":%d,\"members\":[",
        s_cfg.on, link_ok(), s_cfg.role, s_cfg.group, s_cfg.prio, s_cfg.mode, s_cfg.send, s_cfg.accept,
        s_id, s_name, ch, wifi_is_ap_mode(), ACT_NAMES[s_act], s_leader,
        s_offset_ok, (long long)s_offset, (long long)s_rtt,
        s_cfg.resp, s_cfg.character, s_cfg.prob, s_cfg.delay, s_cfg.depth, s_cfg.octave, s_cfg.root, s_cfg.scale,
        kr, ks, s_answers_total, s_cfg.autokey, s_cfg.maxbar, s_cfg.filt, s_akey_root < 12, s_espnow_ok, (int)s_udp_ok);
    for (int i = 0; i < s_nmembers && n < cap; i++) {
        const sw_member_t *m = &s_members[i];
        n += (size_t)snprintf(b + n, cap - n,
            "%s{\"id\":\"%08" PRIx32 "\",\"name\":\"%s\",\"platform\":%u,\"fw\":\"%u.%u.%u\",\"role\":%u,\"prio\":%u,"
            "\"free\":%u,\"engine\":%u,\"age\":%lld,\"via\":\"%c\"}",
            i ? "," : "", m->id, m->hello.name, m->hello.platform, m->hello.fw[0], m->hello.fw[1], m->hello.fw[2],
            m->hello.role, m->hello.prio, m->hello.free_voices, m->hello.engine, (long long)((now - m->last_seen) / 1000),
            peer_via(m->id, now));
    }
    if (n < cap) n += (size_t)snprintf(b + n, cap - n, "]}");
    xSemaphoreGive(s_lock);
    return n < cap ? n : 0;
}

bool swarm_poll_changed(void) { return __atomic_exchange_n(&s_changed, false, __ATOMIC_ACQ_REL); }

#endif /* CONFIG_MES_SWARM */
