/*
 * Minimale Grafikbibliothek für das Display (plattformunabhängig).
 * Framebuffer RGB565, Text mit kantengeglätteten 4-Bit-Schriften (UTF-8).
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct { uint16_t cp; uint8_t w, h; int8_t xo, yo; uint8_t adv; uint32_t off; } gfx_glyph_t;
typedef struct { const gfx_glyph_t *glyphs; uint16_t count; const uint8_t *bits; uint8_t height, ascent; } gfx_font_t;

extern const gfx_font_t font_small, font_bold, font_big, font_huge;

typedef struct { uint16_t *px; int w, h; } gfx_t;

#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

enum { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT };

void gfx_fill(gfx_t *g, uint16_t c);
void gfx_rect(gfx_t *g, int x, int y, int w, int h, uint16_t c);
void gfx_frame(gfx_t *g, int x, int y, int w, int h, uint16_t c);
/* gefülltes Rechteck mit abgerundeten, kantengeglätteten Ecken */
void gfx_rrect(gfx_t *g, int x, int y, int w, int h, int r, uint16_t c);
void gfx_line(gfx_t *g, int x0, int y0, int x1, int y1, uint16_t c);
int  gfx_text_width(const gfx_font_t *f, const char *s);
/* y = Oberkante der Textzeile. Gibt die Breite zurück. */
int  gfx_text(gfx_t *g, const gfx_font_t *f, int x, int y, const char *s, uint16_t fg, int align);
uint16_t gfx_mix(uint16_t a, uint16_t b, int alpha /* 0..15, 15 = b */);

#ifdef __cplusplus
}
#endif
