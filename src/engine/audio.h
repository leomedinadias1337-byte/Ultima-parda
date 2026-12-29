/* Motor de som: PCM 22050 Hz mono s16 sintetizado em memoria (sem arquivos).
   Base: motor do INTERVALO (sino, clique, estatica, vinheta, zumbido), com sons novos. */
#ifndef SP_AUDIO_H
#define SP_AUDIO_H

#include <stdint.h>

#define AUDIO_RATE 22050
#define AUDIO_VOICES 8

/* Ordem fixa: os 7 primeiros vem do INTERVALO. */
enum {
    SFX_NENHUM = 0, SFX_SINO, SFX_CLIQUE, SFX_ESTATICA, SFX_VINHETA, SFX_HUM_ON, SFX_HUM_OFF,
    SFX_TOQUE, SFX_ACERTO, SFX_ERRO, SFX_TIQUE, SFX_PAPEL, SFX_FIM,
    SFX_COUNT
};

typedef struct {
    int kind;
    float t, dur, gain, lp, ph;
} Voice;

typedef struct {
    uint32_t rng;
    int hum;
    float hum_level, hum_ph;
    Voice v[AUDIO_VOICES];
    int next;
} Audio;

void audio_init(Audio *a, uint32_t seed);
void audio_play(Audio *a, int sfx);
void audio_render(Audio *a, int16_t *out, int frames);
/* Nome do som (para o WAV de teste). */
const char *sfx_nome(int sfx);

#endif
