/* Quadros de animacao (menu, transicao cabine-mapa, mapa) em 960x540, carregados de assets/anim. */
#ifndef SP_ANIM_H
#define SP_ANIM_H
#include <stdbool.h>
#include <stdint.h>

typedef enum { AN_MENU_CLARO, AN_MENU_ESCURO, AN_CABINE0, AN_CABINE1, AN_CABINE2, AN_CABINE3, AN_MAPA, AN_MAPA_ESCURO, AN_COUNT } AnimId;

bool anim_load(const char *assets_dir);
const uint32_t *anim_frame(AnimId id);   /* 960x540, 0xFFRRGGBB */

#endif
