/* Camada de plataforma: janela, entrada e apresentacao. Trocar este arquivo porta o jogo. */
#ifndef VIGIA_PLATFORM_H
#define VIGIA_PLATFORM_H

#include <stdint.h>
#include "game.h"

/* Abre uma janela de w*scale por h*scale. Retorna 0 em sucesso. */
int platform_open(const char *title, int w, int h, int scale);
void platform_close(void);
/* Preenche in->held e in->pressed; retorna 0 quando a janela foi fechada. */
int platform_poll(Input *in, unsigned prev_held);
/* Envia o framebuffer w*h 0xRRGGBB, ampliado pelo fator de escala. */
void platform_present(const uint32_t *pixels, int w, int h);
double platform_now(void);
void platform_sleep(double seconds);

#endif
