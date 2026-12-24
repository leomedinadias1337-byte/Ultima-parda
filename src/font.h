/* Fonte bitmap 5x7 em maiusculas. Usada somente em notas, radio e mapa. */
#ifndef VIGIA_FONT_H
#define VIGIA_FONT_H
#include <stdint.h>

#define FONT_W 5
#define FONT_H 7
#define FONT_ADVANCE 6

/* Desenha um texto no framebuffer 32 bits (0xRRGGBB). Retorna a largura usada. */
int font_draw(uint32_t *fb, int fbw, int fbh, int x, int y, const char *text, uint32_t color);
/* Largura em pixels de um texto com escala 1. */
int font_width(const char *text);

#endif
