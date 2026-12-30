#include <string.h>
#include <stdio.h>
#include "engine/engine.h"
#include "engine/font.h"

static int utf8_next(const char **p)
{
    unsigned char c = (unsigned char)**p;
    int cp = '?', n = 1;
    if (c < 0x80) { cp = c; n = 1; }
    else if ((c >> 5) == 6) { cp = ((c & 0x1F) << 6) | ((*p)[1] & 0x3F); n = 2; }
    else if ((c >> 4) == 14) { cp = ((c & 0x0F) << 12) | (((*p)[1] & 0x3F) << 6) | ((*p)[2] & 0x3F); n = 3; }
    *p += n;
    return cp;
}


int font_width(const char *s, int scale)
{
    if (!s || scale <= 0) return 0;
    int n = 0;
    const char *p = s;
    while (*p) { utf8_next(&p); n++; }
    return n * 8 * scale;
}

void font_draw(uint32_t *fb, int x, int y, const char *s, uint32_t color, int scale)
{
    if (!fb || !s || scale <= 0) return;
    const char *p = s;
    int cx = x;
    while (*p) {
        int cp = utf8_next(&p);
        if (cp > 255) cp = '?';
        for (int row = 0; row < 14; row++) {
            uint8_t bits = FONT_GLYPHS[cp][row];
            for (int col = 0; col < 8; col++) {
                if (!(bits & (0x80 >> col))) continue;
                for (int sy = 0; sy < scale; sy++)
                    for (int sx = 0; sx < scale; sx++) {
                        int px = cx + col * scale + sx, py = y + row * scale + sy;
                        if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H)
                            fb[py * SCREEN_W + px] = color;
                    }
            }
        }
        cx += 8 * scale;
    }
}

/* Quebra o texto em palavras e em '\n'. Devolve o numero de linhas desenhadas. */
int font_wrap(uint32_t *fb, int x, int y, int maxw, int lh, const char *s, uint32_t color, int scale)
{
    if (!fb || !s || scale <= 0 || maxw <= 0 || lh <= 0) return 0;
    int nl = 0;
    const char *p = s;
    while (1) {
        const char *nlp = strchr(p, '\n');
        size_t plen = nlp ? (size_t)(nlp - p) : strlen(p);
        char para[TEXT_MAX];
        if (plen >= sizeof para) plen = sizeof para - 1;
        memcpy(para, p, plen);
        para[plen] = 0;
        char line[TEXT_MAX * 2] = "";
        char *q = para;
        if (plen == 0) nl++;
        while (*q) {
            while (*q == ' ') q++;
            if (!*q) break;
            char *e = strchr(q, ' ');
            char word[TEXT_MAX];
            size_t wl = e ? (size_t)(e - q) : strlen(q);
            if (wl >= sizeof word) wl = sizeof word - 1;
            memcpy(word, q, wl);
            word[wl] = 0;
            char trial[TEXT_MAX * 2];
            /* junta sem join_text: no PowerPC a copia inlinada passava origem NULL (segfault no Novo Jogo) */
            if (line[0]) snprintf(trial, sizeof trial, "%s %s", line, word);
            else snprintf(trial, sizeof trial, "%s", word);
            if (line[0] && font_width(trial, scale) > maxw) {
                font_draw(fb, x, y + nl * lh, line, color, scale);
                nl++;
                snprintf(line, sizeof line, "%s", word);
            } else {
                snprintf(line, sizeof line, "%s", trial);
            }
            q = e ? e + 1 : q + strlen(q);
        }
        if (line[0]) { font_draw(fb, x, y + nl * lh, line, color, scale); nl++; }
        if (!nlp) break;
        p = nlp + 1;
    }
    return nl;
}
