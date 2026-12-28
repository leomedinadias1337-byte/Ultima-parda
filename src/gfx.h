/* Primitivas de desenho sobre framebuffer 0xRRGGBB. Sem dependencia de plataforma. */
#ifndef INTERVALO_GFX_H
#define INTERVALO_GFX_H

#include <stdint.h>

#define SCR_W 320
#define SCR_H 200

typedef struct {
    uint32_t *px;
    int w, h;
} Canvas;

void gfx_clear(Canvas *c, uint32_t col);
void gfx_rect(Canvas *c, int x, int y, int w, int h, uint32_t col);
/* Retangulo mesclado com o fundo; alpha 0..255. */
void gfx_blend_rect(Canvas *c, int x, int y, int w, int h, uint32_t col, int alpha);
/* Escurece a regiao mesclando com preto; amount 0..255. */
void gfx_darken(Canvas *c, int x, int y, int w, int h, int amount);
void gfx_frame(Canvas *c, int x, int y, int w, int h, uint32_t col);
void gfx_ellipse(Canvas *c, int cx, int cy, int rx, int ry, uint32_t col);
void gfx_line(Canvas *c, int x0, int y0, int x1, int y1, uint32_t col);

/* Desenha um glifo (codepoint Latin-1) com escala inteira. Retorna a largura. */
int gfx_glyph(Canvas *c, int x, int y, uint32_t cp, uint32_t col, int scale);
/* Desenha texto UTF-8 (apenas Latin-1 e a partir dele). Retorna a largura. */
int gfx_text(Canvas *c, int x, int y, const char *utf8, uint32_t col, int scale);
int gfx_text_width(const char *utf8, int scale);

/* Decodifica UTF-8 em codepoints Latin-1. Fora do alcance vira '?'. Retorna a quantidade. */
int utf8_decode(const char *s, uint16_t *out, int max);
/* Quantidade de caracteres (codepoints) de uma string UTF-8. */
int utf8_len(const char *s);

#endif
