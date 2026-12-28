/* Quebra de linha monoespacada e desenho com revelacao progressiva (digitacao). */
#ifndef INTERVALO_TEXT_H
#define INTERVALO_TEXT_H

#include <stdint.h>
#include "gfx.h"

#define TEXT_MAX 512
#define DIALOGO_LINHAS 4
#define DIALOGO_COLS 46

typedef struct {
    int start, len;
} TextLine;

/* Divide cps[0..n) em linhas de no maximo cols caracteres. Retorna o numero de linhas. */
int text_layout(const uint16_t *cps, int n, int cols, TextLine *lines, int max_lines);
/* Desenha ate 'reveal' caracteres. Retorna quantos foram desenhados. */
int text_draw(Canvas *c, int x, int y, const uint16_t *cps, const TextLine *lines, int nlines,
              int reveal, uint32_t col, int line_h);

#endif
