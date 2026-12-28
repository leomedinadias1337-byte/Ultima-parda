#ifndef AUDIO_H
#define AUDIO_H
#include <stdint.h>

/* Síntese dos sons do original (Web Audio), feita em amostras.
   Taxa: 22050 Hz, mono, 16 bits com sinal. */
#define AUDIO_RATE 22050

void audio_init(uint32_t seed);
void audio_play(int sfx);                 /* SFX_* de game.h */
void audio_render(int16_t* out, int n);   /* chamado pela plataforma */

#endif
