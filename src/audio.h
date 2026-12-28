/* Motor de som: sintetiza PCM 22050 Hz mono s16 em memoria. Sem dependencia de dispositivo. */
#ifndef INTERVALO_AUDIO_H
#define INTERVALO_AUDIO_H

#include <stdint.h>

#define AUDIO_RATE 22050
#define AUDIO_VOICES 8

/* Os valores devem coincidir com NOMES_SFX em audio.c. */
enum { SFX_NENHUM = 0, SFX_SINO, SFX_CLIQUE, SFX_ESTATICA, SFX_VINHETA, SFX_HUM_ON, SFX_HUM_OFF };

typedef struct {
    int kind;
    float t, dur, gain, lp;
} Voice;

typedef struct {
    uint32_t rng;
    int hum;
    float hum_level, hum_ph;
    Voice v[AUDIO_VOICES];
    int next;
} Audio;

void audio_init(Audio *a, uint32_t seed);
/* Nomes do roteiro: nenhum, sino, clique, estatica, vinheta, hum_on, hum_off. -1 se desconhecido. */
int sfx_by_name(const char *nome);
void audio_play(Audio *a, int sfx);
void audio_render(Audio *a, int16_t *out, int frames);

#endif
