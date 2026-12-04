/* PC-Test der Spielhilfen: Arpeggiator (alle Modi), Layer/Split mit zweiter Engine, MIDI-Learn.
 * Prüft, dass Noten im richtigen Takt kommen, nichts hängen bleibt und der Ausgang gültig ist. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "synth.h"
#include "synth_dsp.h"

unsigned synth_host_bad(void);
static int s_on, s_off, s_last[64], s_nlast;

static void out(uint8_t st, uint8_t n, uint8_t v)
{
    (void)v;
    if ((st & 0xF0) == 0x90) { s_on++; if (s_nlast < 64) s_last[s_nlast++] = n; }
    else s_off++;
}

static double render(float sec)
{
    static int16_t b[256 * 2];
    double e = 0; int blocks = (int)(sec * SR / 256);
    for (int i = 0; i < blocks; i++) {
        synth_render(b, 256);
        for (int k = 0; k < 512; k++) e += (double)b[k] * b[k];
    }
    return sqrt(e / (blocks * 512.0)) / 32768.0;
}

int main(void)
{
    int fail = 0;
    synth_init();
    synth_set_note_out(out);
    synth_set_tempo(120);
    synth_perf_t pf;
    synth_perf_defaults(&pf);

    /* Arpeggiator: C-E-G, 1/16 bei 120 BPM = 8 Schritte pro Sekunde */
    const char *mn[] = {"auf", "ab", "auf/ab", "zufall", "reihenfolge", "akkord"};
    for (int m = 0; m < ARP_MODES; m++) {
        pf.arp_on = 1; pf.arp_mode = (uint8_t)m; pf.arp_oct = 2; pf.arp_rate = ARP_R16; pf.arp_gate = 0.5f;
        synth_set_perf(&pf);
        render(0.01f);
        s_on = s_off = s_nlast = 0;
        synth_midi(0x90, 64, 100); synth_midi(0x90, 60, 100); synth_midi(0x90, 67, 100);
        render(1.0f);
        synth_midi(0x80, 60, 0); synth_midi(0x80, 64, 0); synth_midi(0x80, 67, 0);
        render(0.3f);
        int steps = m == ARP_CHORD ? s_on / 3 : s_on;
        printf("Arp %-12s %2d Schritte, an %d / aus %d, Folge:", mn[m], steps, s_on, s_off);
        for (int i = 0; i < s_nlast && i < 12; i++) printf(" %d", s_last[i]);
        printf("\n");
        if (steps < 7 || steps > 10 || s_on != s_off) { printf("  FEHLER\n"); fail++; }
        if (m == ARP_UP && (s_last[0] != 60 || s_last[1] != 64 || s_last[2] != 67 || s_last[3] != 72)) { printf("  FEHLER Reihenfolge\n"); fail++; }
        if (m == ARP_DOWN && s_last[0] != 79) { printf("  FEHLER Reihenfolge\n"); fail++; }
        if (m == ARP_ORDER && (s_last[0] != 64 || s_last[1] != 60)) { printf("  FEHLER Reihenfolge\n"); fail++; }
    }
    /* Latch: Noten laufen nach dem Loslassen weiter */
    pf.arp_mode = ARP_UP; pf.arp_latch = 1; synth_set_perf(&pf); render(0.01f);
    synth_midi(0x90, 60, 100); synth_midi(0x80, 60, 0);
    s_on = s_off = 0; render(1.0f);
    printf("Latch: %d Schritte nach dem Loslassen\n", s_on);
    if (s_on < 7) { printf("  FEHLER\n"); fail++; }
    pf.arp_on = 0; pf.arp_latch = 0; synth_set_perf(&pf); render(0.5f);
    if (synth_active_voices() != 0 && render(0.5f) > 0.02) { printf("  FEHLER: Noten hängen nach Arp aus\n"); fail++; }

    /* Layer: Sound A = Poly VA (0), Sound B = FM (4) */
    synth_set_param(P_ENGINE, 0);
    float vb[NUM_PARAMS];
    for (int i = 0; i < NUM_PARAMS; i++) vb[i] = synth_param_def_for(4, i)->def;
    vb[P_ENGINE] = 4;
    synth_set_layer_params(vb);
    pf.layer_mode = LAYER_LAYER; pf.layer_level = 1.f; synth_set_perf(&pf);
    render(0.01f);
    synth_midi(0x90, 60, 110);
    double lay = render(0.5f);
    int v = synth_active_voices();
    synth_midi(0x80, 60, 0); render(3.f);
    printf("Layer: Pegel %.3f, Stimmen %d (A+B), Engine B %d\n", lay, v, synth_layer_engine());
    if (synth_layer_engine() != 4 || v < 2 || lay < 0.005) { printf("  FEHLER\n"); fail++; }
    /* Split: unter C4 nur B */
    pf.layer_mode = LAYER_SPLIT; pf.split = 60; pf.layer_oct = -1; synth_set_perf(&pf); render(0.01f);
    synth_midi(0x90, 48, 110); render(0.3f); int vs = synth_active_voices();
    synth_midi(0x80, 48, 0); render(3.f);
    printf("Split: tiefe Note -> %d Stimme(n)\n", vs);
    if (vs != 1) { printf("  FEHLER\n"); fail++; }
    /* gleiche Engine für A und B: B aus */
    synth_set_param(P_ENGINE, 4); render(0.02f);
    printf("A=B (FM): Engine B %d (erwartet -1)\n", synth_layer_engine());
    if (synth_layer_engine() != -1) { printf("  FEHLER\n"); fail++; }
    synth_set_param(P_ENGINE, 0); render(0.02f);
    if (synth_layer_engine() != 4) { printf("  FEHLER: B kommt nicht zurück\n"); fail++; }
    pf.layer_mode = LAYER_OFF; synth_set_perf(&pf); render(0.02f);

    /* MIDI-Learn: CC 21 → Cutoff-Parameter (erster Engine-Parameter) */
    int prm = P_ENGINE_BASE;
    synth_learn_arm(prm);
    synth_midi(0xB0, 21, 0); render(0.01f);
    int ev = synth_learn_take_event();
    synth_midi(0xB0, 21, 127); render(0.01f);
    float hi = synth_get_param(prm);
    synth_midi(0xB0, 21, 0); render(0.01f);
    float lo = synth_get_param(prm);
    printf("Learn: Ereignis CC %d → Parameter %d, Wert %g .. %g\n", ev & 255, ev >> 8, lo, hi);
    if ((ev & 255) != 21 || (ev >> 8) != prm || !(hi > lo)) { printf("  FEHLER\n"); fail++; }

    unsigned bad = synth_host_bad();
    if (bad) { printf("FEHLER: %u ungültige Ausgangswerte\n", bad); fail++; }
    printf(fail ? "%d Fehler\n" : "Spielhilfen OK\n", fail);
    return fail ? 1 : 0;
}
