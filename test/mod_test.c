/* PC-Test der Modular-Engine: jeder Modultyp an jedem Platz, alle Quellen, Rückkopplung.
 * Prüft gültige Werte, Pegel, dass Stimmen nach dem Loslassen frei werden, und misst die Rechenzeit. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "synth.h"
#include "synth_dsp.h"

unsigned synth_host_bad(void);
static double render(float sec, double *peak)
{
    static int16_t b[256 * 2];
    double e = 0; int blocks = (int)(sec * SR / 256);
    if (peak) *peak = 0;
    for (int i = 0; i < blocks; i++) {
        synth_render(b, 256);
        for (int k = 0; k < 512; k++) { e += (double)b[k] * b[k]; if (peak && fabs(b[k] / 32768.0) > *peak) *peak = fabs(b[k] / 32768.0); }
    }
    return sqrt(e / (blocks * 512.0)) / 32768.0;
}
static void patch(int slot, int type, int a, int b, float k1, float k2, float k3)
{
    synth_set_param(MOD_P(slot, MOD_TYPE), type); synth_set_param(MOD_P(slot, MOD_INA), a); synth_set_param(MOD_P(slot, MOD_INB), b);
    synth_set_param(MOD_P(slot, MOD_K1), k1); synth_set_param(MOD_P(slot, MOD_K2), k2); synth_set_param(MOD_P(slot, MOD_K3), k3);
}
static void clear(void) { for (int s = 0; s < MOD_SLOTS; s++) patch(s, MT_OFF, 0, 0, 0.5f, 0.5f, 0.5f); }

int main(void)
{
    int fail = 0;
    synth_init();
    synth_set_param(P_ENGINE, ENG_MOD);
    synth_set_param(P_REV_MIX, 0); synth_set_param(P_DLY_MIX, 0);
    render(0.05f, NULL);
    /* Standard-Patch: VCO -> Tiefpass -> VCA <- ADSR */
    double pk; synth_midi(0x90, 60, 100); double r = render(0.5f, &pk); synth_midi(0x80, 60, 0); render(1.5f, NULL);
    printf("Init-Patch: RMS %.3f, Spitze %.3f, Stimmen danach %d\n", r, pk, synth_active_voices());
    if (r < 0.02 || synth_active_voices()) { printf("  FEHLER\n"); fail++; }
    /* jeder Typ als Ausgang, gespeist von VCO (M1) und LFO (M2) */
    const char *tn[] = {"Aus","VCO","Rauschen","Tiefpass","Hochpass","Bandpass","VCA","ADSR","LFO","Mixer","S&H","Slew","Quantizer","Folder","Comb","Ringmod","Clock","Abschw."};
    for (int t = 1; t < MT_COUNT; t++)
        for (int src = MS_NONE; src < MS_COUNT; src += 3) {
            clear();
            patch(0, MT_VCO, 0, 0, 0.66f, 0.5f, 0.f);
            patch(1, MT_LFO, 0, 0, 0.5f, 0.f, 1.f);
            patch(2, t, MS_M1, src, 0.6f, 0.7f, 0.5f);
            patch(3, MT_MIX, MS_M1 + 2, MS_M1 + 3, 0.5f, 0.2f, 0.5f);
            synth_set_param(MOD_OUT, 4);
            synth_set_param(MOD_REL, 0.2f);
            synth_midi(0x90, 48, 110); synth_midi(0x90, 67, 90);
            double rr = render(0.4f, &pk);
            synth_midi(0x80, 48, 0); synth_midi(0x80, 67, 0);
            render(1.5f, NULL);
            int left = synth_active_voices();
            unsigned bad = synth_host_bad();
            if (bad || left || pk > 1.0) { printf("FEHLER %s mit Quelle %d: RMS %.3f Spitze %.3f, %u ungültig, %d Stimmen hängen\n", tn[t], src, rr, pk, bad, left); fail++; }
            synth_midi(0xB0, 120, 0); render(0.02f, NULL);
        }
    /* Patch ohne ADSR: Ausgangs-Release beendet die Stimme */
    clear(); patch(0, MT_VCO, 0, 0, 0.66f, 0.5f, 0.f); synth_set_param(MOD_OUT, 1); synth_set_param(MOD_REL, 0.5f);
    synth_midi(0x90, 60, 100); render(0.3f, NULL); synth_midi(0x80, 60, 0); render(1.0f, NULL);
    printf("Ohne Hüllkurve: Stimmen nach Release %d\n", synth_active_voices());
    if (synth_active_voices()) fail++;
    /* Karplus: Comb ohne Eingang wird angezupft */
    clear(); patch(0, MT_COMB, 0, 0, 0.5f, 0.98f, 0.6f); synth_set_param(MOD_OUT, 1); synth_set_param(MOD_REL, 2.f);
    synth_midi(0x90, 57, 100); double rc = render(0.3f, &pk); synth_midi(0x80, 57, 0); render(3.f, NULL);
    printf("Karplus: RMS %.3f\n", rc);
    if (rc < 0.01) { printf("  FEHLER\n"); fail++; }
    /* Quantisierte Zufallsmelodie im Takt: S&H(Rauschen, Takt) -> Quantizer -> VCO */
    clear();
    patch(0, MT_SH, 0, MS_CLOCK, 0.5f, 0.f, 0.f);
    patch(1, MT_QUANT, MS_M1, 0, 0.4f, 0.5f, 0.f);
    patch(2, MT_VCO, MS_M1 + 1, 0, 0.66f, 0.5f, 0.5f);
    patch(3, MT_LPF, MS_M1 + 2, 0, 0.6f, 0.4f, 0.5f);
    synth_set_param(MOD_OUT, 4);
    synth_midi(0x90, 60, 100); double rq = render(2.f, &pk); synth_midi(0x80, 60, 0); render(1.f, NULL);
    printf("Zufallsmelodie: RMS %.3f\n", rq);
    if (rq < 0.01) fail++;
    /* Rechenzeit: 6 Stimmen, 8 Audio-Module */
    clear();
    for (int s = 0; s < 8; s++) patch(s, s % 2 ? MT_LPF : MT_VCO, s ? MS_M1 + s - 1 : 0, MS_M1 + (s + 3) % 8, 0.5f, 0.5f, 0.5f);
    for (int n = 0; n < 6; n++) synth_midi(0x90, 48 + n * 3, 100);
    clock_t c0 = clock(); render(5.f, NULL); double cpu = (double)(clock() - c0) / CLOCKS_PER_SEC;
    printf("PC-Rechenzeit 5 s, 6 Stimmen x 8 Audio-Module: %.3f s (%.1f %% Echtzeit)\n", cpu, cpu / 5 * 100);
    synth_midi(0xB0, 120, 0); render(0.1f, NULL);
    unsigned bad = synth_host_bad();
    if (bad) { printf("FEHLER: %u ungültige Werte\n", bad); fail++; }
    printf(fail ? "%d Fehler\n" : "Modular OK\n", fail);
    return fail ? 1 : 0;
}
