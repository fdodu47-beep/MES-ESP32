/*
 * Bedienoberfläche am Gerät: 8 Drehregler + Display (plattformunabhängig).
 *
 * 5 Seiten mit je 8 Reglern. Regler drücken: 1-5 = Seite wählen,
 * 6/7 = Preset zurück/vor, 8 = Sequencer Start/Stop.
 * Kippschalter = Feineinstellung (Shift).
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "gfx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PANEL_KNOBS 8
#define PANEL_PAGES 5

/* Rückrufe in die Firmware (Presets/Patterns liegen im NVS) */
typedef struct {
    bool (*load_preset)(int slot);
    int  (*current_preset)(void);
    bool (*preset_name)(int slot, char *buf, int len);   /* false = Platz leer */
    bool (*load_pattern)(int slot);
    int  (*current_pattern)(void);
    bool (*pattern_name)(int slot, char *buf, int len);
    int  preset_slots, pattern_slots;
} panel_hooks_t;

void panel_init(const panel_hooks_t *hooks);
void panel_tick(uint32_t now_ms);                /* regelmäßig aufrufen */
void panel_encoder(int knob, int detents);       /* knob 0..7 */
void panel_button(int knob);                     /* Druck auf Regler */
void panel_set_fine(bool fine);                  /* Kippschalter */
int  panel_page(void);

/* Für eigene Oberflächen (Touch-UI des ESP32-P4): Zustand der aktuellen Seite abfragen.
 * Regler werden weiter über panel_encoder()/panel_button() bedient, damit 8Encoder und Touch gleich wirken. */
void        panel_set_page(int page);                  /* 0..PANEL_PAGES-1 */
bool        panel_fine(void);
const char *panel_page_title(int page);
uint32_t    panel_page_color(int page);                /* 0xRRGGBB */
int         panel_knob_param(int knob);                /* Parameter-Nummer, >= NUM_PARAMS = Sonderfunktion */
bool        panel_knob_stepped(int knob);              /* true = Auswahl/Stufen (Preset, Wellenform ...) */
/* Bezeichnung, Wert als Text und Stellung 0..1 (-1 = ohne Balken) eines Reglers der aktuellen Seite */
void        panel_knob_info(int knob, char *label, int llen, char *val, int vlen, float *norm);
int         panel_active_knob(void);                   /* zuletzt gedrehter Regler (2,5 s), sonst -1 */
const char *panel_message(void);                       /* kurze Meldung (Preset geladen ...), sonst NULL */

/* Zeichnet den aktuellen Zustand. Rückgabe: Prüfsumme des Bildes */
uint32_t panel_render(gfx_t *g);

/* DoeKlong-Logo: Quadrat size x size Pixel ab (x, y); ink = Quadrat, hole = Balken (der unterste ist orange) */
void panel_draw_logo(gfx_t *g, int x, int y, int size, uint16_t ink, uint16_t hole);

/* Startbild: Logo, Wortmarke, Gerätename und Firmware-Version */
void panel_render_splash(gfx_t *g, const char *version);

/* Wunschfarben der 9 LEDs (8 Regler + Schalter) als 0xRRGGBB */
void panel_leds(uint32_t rgb[9]);

#ifdef __cplusplus
}
#endif
