/* Cenarios e sprites de meio corpo desenhados por primitivas (sem imagens externas). */
#ifndef INTERVALO_SCENES_H
#define INTERVALO_SCENES_H

#include "gfx.h"

enum { BG_VAZIO = 0, BG_RADIO, BG_CORREDOR, BG_LAB, BG_SECRETARIA, BG_PORTAO, BG_CANTINA, BG_COUNT };

int bg_by_name(const char *nome);
void scene_draw_bg(Canvas *c, int bg);
/* cx: centro horizontal; by: linha dos pes. dim = 1 escurece (quem nao esta falando). */
void scene_draw_char(Canvas *c, int cx, int by, int who, int expr, int dim);

#endif
