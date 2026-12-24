/* Motor de audio: sintetiza PCM 22050 Hz mono 16 bits em memoria.
   Nao ha saida de dispositivo nesta versao (sem ALSA/OSS disponivel no ambiente de build). */
#ifndef VIGIA_AUDIO_H
#define VIGIA_AUDIO_H

#include <stdint.h>
#include "vec.h"

#define AUDIO_RATE 22050
#define AUDIO_VOICES 8

typedef enum {
    SFX_STEP = 0,
    SFX_DOOR,
    SFX_CREAK,
    SFX_STATIC,
    SFX_DISTANT,
    SFX_CLICK,
    SFX_TENSION,
    SFX_COUNT
} Sfx;

typedef struct {
    int active;
    Sfx kind;
    float t;        /* tempo decorrido (s) */
    float dur;      /* duracao (s) */
    float gain;
    float lp;       /* estado do filtro passa-baixa */
    float hp_prev;  /* estado do filtro passa-alta */
} Voice;

typedef struct {
    Rng rng;
    float wind_level;   /* 0..1 */
    float drone_level;  /* 0..1 */
    float wind_lp;
    float drone_phase;
    float wind_phase;
    float master;
    Voice voices[AUDIO_VOICES];
} Audio;

void audio_init(Audio *a, uint32_t seed);
void audio_set_wind(Audio *a, float level);
void audio_set_drone(Audio *a, float level);
/* Dispara um efeito. Se nao houver voz livre, substitui a mais antiga. */
void audio_trigger(Audio *a, Sfx kind, float gain);
/* Mistura frames amostras em out. */
void audio_render(Audio *a, int16_t *out, int frames);

#endif
