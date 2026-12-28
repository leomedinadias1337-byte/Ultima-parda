#include "gfx.h"
#include "font.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static void put(Canvas *c, int x, int y, uint32_t col) {
    if ((unsigned)x < (unsigned)c->w && (unsigned)y < (unsigned)c->h)
        c->px[y * c->w + x] = col;
}

static uint32_t mistura(uint32_t d, uint32_t s, int a) {
    int dr = (int)((d >> 16) & 255), dg = (int)((d >> 8) & 255), db = (int)(d & 255);
    int sr = (int)((s >> 16) & 255), sg = (int)((s >> 8) & 255), sb = (int)(s & 255);
    int r = (dr * (255 - a) + sr * a) / 255;
    int g = (dg * (255 - a) + sg * a) / 255;
    int b = (db * (255 - a) + sb * a) / 255;
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

void gfx_clear(Canvas *c, uint32_t col) {
    for (int i = 0; i < c->w * c->h; i++) c->px[i] = col;
}

void gfx_rect(Canvas *c, int x, int y, int w, int h, uint32_t col) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) put(c, x + i, y + j, col);
}

void gfx_blend_rect(Canvas *c, int x, int y, int w, int h, uint32_t col, int alpha) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            int px = x + i, py = y + j;
            if ((unsigned)px < (unsigned)c->w && (unsigned)py < (unsigned)c->h)
                c->px[py * c->w + px] = mistura(c->px[py * c->w + px], col, alpha);
        }
}

void gfx_darken(Canvas *c, int x, int y, int w, int h, int amount) {
    gfx_blend_rect(c, x, y, w, h, 0, amount);
}

void gfx_frame(Canvas *c, int x, int y, int w, int h, uint32_t col) {
    gfx_rect(c, x, y, w, 1, col);
    gfx_rect(c, x, y + h - 1, w, 1, col);
    gfx_rect(c, x, y, 1, h, col);
    gfx_rect(c, x + w - 1, y, 1, h, col);
}

void gfx_ellipse(Canvas *c, int cx, int cy, int rx, int ry, uint32_t col) {
    if (rx <= 0 || ry <= 0) return;
    for (int dy = -ry; dy <= ry; dy++) {
        double t = 1.0 - (double)(dy * dy) / ((double)ry * (double)ry);
        if (t < 0.0) continue;
        int hx = (int)(rx * sqrt(t) + 0.5);
        gfx_rect(c, cx - hx, cy + dy, 2 * hx + 1, 1, col);
    }
}

void gfx_line(Canvas *c, int x0, int y0, int x1, int y1, uint32_t col) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        put(c, x0, y0, col);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

int gfx_glyph(Canvas *c, int x, int y, uint32_t cp, uint32_t col, int scale) {
    if (cp < FONT_FIRST || cp >= FONT_FIRST + FONT_COUNT) cp = '?';
    const uint8_t *g = FONT_GLYPHS[cp - FONT_FIRST];
    for (int ry = 0; ry < FONT_H; ry++)
        for (int rx = 0; rx < FONT_W; rx++)
            if ((g[ry] >> (5 - rx)) & 1)
                gfx_rect(c, x + rx * scale, y + ry * scale, scale, scale, col);
    return FONT_W * scale;
}

int utf8_decode(const char *s, uint16_t *out, int max) {
    const unsigned char *p = (const unsigned char *)s;
    int n = 0;
    while (*p && n < max) {
        uint32_t cp;
        if (p[0] < 0x80) {
            cp = p[0];
            p++;
        } else if ((p[0] & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
            cp = ((uint32_t)(p[0] & 0x1F) << 6) | (uint32_t)(p[1] & 0x3F);
            p += 2;
        } else {
            cp = '?';
            p++;
            while ((*p & 0xC0) == 0x80) p++;
        }
        out[n++] = (uint16_t)(cp <= 255 ? cp : '?');
    }
    return n;
}

int utf8_len(const char *s) {
    int n = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if ((*p & 0xC0) != 0x80) n++;
    return n;
}

int gfx_text_width(const char *utf8, int scale) {
    return utf8_len(utf8) * FONT_W * scale;
}

int gfx_text(Canvas *c, int x, int y, const char *utf8, uint32_t col, int scale) {
    uint16_t buf[256];
    int n = utf8_decode(utf8, buf, 256);
    int cx = x;
    for (int i = 0; i < n; i++) {
        gfx_glyph(c, cx, y, buf[i], col, scale);
        cx += FONT_W * scale;
    }
    return cx - x;
}
