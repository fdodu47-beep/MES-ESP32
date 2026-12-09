#include <stdlib.h>
#include "gfx.h"

void gfx_fill(gfx_t *g, uint16_t c)
{
    for (int i = 0; i < g->w * g->h; i++) g->px[i] = c;
}

void gfx_rect(gfx_t *g, int x, int y, int w, int h, uint16_t c)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > g->w) w = g->w - x;
    if (y + h > g->h) h = g->h - y;
    for (int j = 0; j < h; j++) {
        uint16_t *p = g->px + (y + j) * g->w + x;
        for (int i = 0; i < w; i++) p[i] = c;
    }
}

void gfx_frame(gfx_t *g, int x, int y, int w, int h, uint16_t c)
{
    gfx_rect(g, x, y, w, 1, c);
    gfx_rect(g, x, y + h - 1, w, 1, c);
    gfx_rect(g, x, y, 1, h, c);
    gfx_rect(g, x + w - 1, y, 1, h, c);
}

void gfx_rrect(gfx_t *g, int x, int y, int w, int h, int r, uint16_t c)
{
    if (2 * r > w) r = w / 2;
    if (2 * r > h) r = h / 2;
    for (int j = 0; j < h; j++) {
        int py = y + j;
        if (py < 0 || py >= g->h) continue;
        for (int i = 0; i < w; i++) {
            int px = x + i;
            if (px < 0 || px >= g->w) continue;
            /* Eckfelder: Abdeckung mit 4x4 Abtastpunkten je Pixel (Koordinaten in 1/8 Pixel) */
            int cx = i < r ? r : (i >= w - r ? w - r : -1);
            int cy = j < r ? r : (j >= h - r ? h - r : -1);
            if (cx < 0 || cy < 0) { g->px[py * g->w + px] = c; continue; }
            int in = 0;
            for (int sy = 0; sy < 4; sy++) for (int sx = 0; sx < 4; sx++) {
                int dx = 8 * i + 2 * sx + 1 - 8 * cx, dy = 8 * j + 2 * sy + 1 - 8 * cy;
                if (dx * dx + dy * dy <= 64 * r * r) in++;
            }
            if (in == 16) g->px[py * g->w + px] = c;
            else if (in) g->px[py * g->w + px] = gfx_mix(g->px[py * g->w + px], c, in * 15 / 16);
        }
    }
}

static inline void put(gfx_t *g, int x, int y, uint16_t c)
{
    if (x >= 0 && y >= 0 && x < g->w && y < g->h) g->px[y * g->w + x] = c;
}

void gfx_line(gfx_t *g, int x0, int y0, int x1, int y1, uint16_t c)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        put(g, x0, y0, c);
        put(g, x0, y0 + 1, c);        /* 2 px dick */
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

uint16_t gfx_mix(uint16_t a, uint16_t b, int al)
{
    int ra = a >> 11, ga = (a >> 5) & 63, ba = a & 31;
    int rb = b >> 11, gb = (b >> 5) & 63, bb = b & 31;
    int r = ra + (rb - ra) * al / 15, gg = ga + (gb - ga) * al / 15, bl = ba + (bb - ba) * al / 15;
    return (uint16_t)((r << 11) | (gg << 5) | bl);
}

static uint32_t utf8_next(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    uint32_t cp = *p;
    int n = 0;
    if (cp < 0x80) n = 0;
    else if ((cp & 0xE0) == 0xC0) { cp &= 0x1F; n = 1; }
    else if ((cp & 0xF0) == 0xE0) { cp &= 0x0F; n = 2; }
    else { cp &= 0x07; n = 3; }
    p++;
    while (n-- && (*p & 0xC0) == 0x80) cp = (cp << 6) | (*p++ & 0x3F);
    *s = (const char *)p;
    return cp;
}

static const gfx_glyph_t *find(const gfx_font_t *f, uint32_t cp)
{
    if (cp >= 32 && cp < 127) return &f->glyphs[cp - 32];      /* ASCII liegt vorn */
    for (int i = 95; i < f->count; i++) if (f->glyphs[i].cp == cp) return &f->glyphs[i];
    return &f->glyphs['?' - 32];
}

int gfx_text_width(const gfx_font_t *f, const char *s)
{
    int w = 0;
    while (*s) w += find(f, utf8_next(&s))->adv;
    return w;
}

int gfx_text(gfx_t *g, const gfx_font_t *f, int x, int y, const char *s, uint16_t fg, int align)
{
    int w = gfx_text_width(f, s);
    if (align == ALIGN_CENTER) x -= w / 2;
    else if (align == ALIGN_RIGHT) x -= w;
    while (*s) {
        const gfx_glyph_t *gl = find(f, utf8_next(&s));
        const uint8_t *bits = f->bits + gl->off;
        for (int j = 0; j < gl->h; j++) {
            int py = y + gl->yo + j;
            if (py < 0 || py >= g->h) continue;
            for (int i = 0; i < gl->w; i++) {
                int px = x + gl->xo + i;
                if (px < 0 || px >= g->w) continue;
                int k = j * gl->w + i;
                int a = (k & 1) ? (bits[k >> 1] & 15) : (bits[k >> 1] >> 4);
                if (!a) continue;
                uint16_t *d = &g->px[py * g->w + px];
                *d = (a == 15) ? fg : gfx_mix(*d, fg, a);
            }
        }
        x += gl->adv;
    }
    return w;
}
