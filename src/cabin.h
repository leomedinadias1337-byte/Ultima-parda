#ifndef CABIN_H
#define CABIN_H
#include <stdint.h>

/* Objetos da cabine. Os valores de LETTER0/LETTER1 são também bits da máscara de visibilidade. */
enum {
    OBJ_RADIO = 0, OBJ_MURAL, OBJ_CARD, OBJ_SWITCH, OBJ_DOOR, OBJ_CABINET,
    OBJ_LETTER0, OBJ_LETTER1,
    OBJ_BULB = 20            /* só ilumina; não é interativo */
};
#define OBJ_NONE (-1)

typedef struct {
    float px, pz, yaw, pitch;   /* câmera: posição no chão, yaw e pitch em radianos */
    int lampOn;
    float lampAngle;            /* balanço da lâmpada */
    float flick;                /* 1 normal, 0.2 durante a piscada */
    uint32_t mask;              /* bits de objetos visíveis/interativos */
    int hov;                    /* objeto com borda branca, ou OBJ_NONE */
    int crosshair;              /* desenhar mira */
} CabinView;

/* Renderização por software: raio por pixel contra caixas, sombreamento plano, névoa.
   fb usa formato 0x00RRGGBB, tamanho w*h. */
void cabin_render(uint32_t* fb, int w, int h, const CabinView* v);

/* Objeto interativo sob a mira (alcance 2.4), considerando só os bits de mask. */
int cabin_pick(const CabinView* v, uint32_t mask);

/* Movimento com colisão (mesma lógica de walk() do original). */
void cabin_move(float* px, float* pz, float dx, float dz);
int cabin_blocked(float x, float z);

#endif
