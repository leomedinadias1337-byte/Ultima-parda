/* Recursos carregados do disco: cenario da cabine e sprites dos itens. */
#ifndef SP_ASSETS_H
#define SP_ASSETS_H
#include <stdint.h>
#include <stdbool.h>

typedef struct { int w, h; uint8_t *px; } Sprite;  /* RGBA 8 bits */

typedef enum {
    AS_RADIO, AS_RADIO_SEL, AS_NOTEBOOK, AS_NOTEBOOK_SEL,
    AS_MAP, AS_MAP_SEL, AS_LETTER, AS_LETTER_SEL, AS_BTN_A, AS_BTN_B, AS_COUNT
} AssetId;

#define SCENE_W 960
#define SCENE_H 540

bool assets_load(const char *dir);
const Sprite *asset(AssetId id);
const uint32_t *assets_background(void);   /* 960x540, ARGB: cena atual (clara ou escura) */
void assets_set_escuro(bool escuro);        /* troca entre cabine clara e escura */
const uint32_t *assets_fundo(int view, bool escuro); /* fundo de uma vista; NULL = arte ainda nao existe */

#endif
