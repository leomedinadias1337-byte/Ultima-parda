#include "audio.h"

#include <math.h>
#include <string.h>

#define PI2 6.28318530718f

static const char *NOMES_SFX[] = { "nenhum", "sino", "clique", "estatica", "vinheta", "hum_on", "hum_off" };

int sfx_by_name(const char *nome) {
    for (int i = 0; i < (int)(sizeof NOMES_SFX / sizeof NOMES_SFX[0]); i++)
        if (!strcmp(NOMES_SFX[i], nome)) return i;
    return -1;
}

void audio_init(Audio *a, uint32_t seed) {
    memset(a, 0, sizeof *a);
    a->rng = seed ? seed : 2463534242u;
}

static float rnd(Audio *a) {
    uint32_t x = a->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    a->rng = x;
    return (float)(x & 0xFFFFu) / 32768.0f - 1.0f;
}

void audio_play(Audio *a, int sfx) {
    if (sfx == SFX_HUM_ON) { a->hum = 1; return; }
    if (sfx == SFX_HUM_OFF) { a->hum = 0; return; }
    if (sfx <= SFX_NENHUM || sfx > SFX_VINHETA) return;
    Voice *v = &a->v[a->next];
    a->next = (a->next + 1) % AUDIO_VOICES;
    memset(v, 0, sizeof *v);
    v->kind = sfx;
    v->dur = sfx == SFX_SINO ? 2.5f : sfx == SFX_CLIQUE ? 0.03f : sfx == SFX_ESTATICA ? 0.9f : 0.7f;
    v->gain = sfx == SFX_SINO ? 0.5f : sfx == SFX_CLIQUE ? 0.35f : 0.4f;
}

void audio_render(Audio *a, int16_t *out, int frames) {
    static const float NOTAS[3] = { 523.25f, 659.25f, 783.99f };
    const float rate = (float)AUDIO_RATE;
    for (int i = 0; i < frames; i++) {
        float s = 0.0f;
        /* zumbido de fundo da sala: 55 Hz com harmonico, entra e sai devagar */
        a->hum_level += ((a->hum ? 1.0f : 0.0f) - a->hum_level) * 0.0002f;
        a->hum_ph += 55.0f / rate;
        if (a->hum_ph >= 1.0f) a->hum_ph -= 1.0f;
        s += a->hum_level * 0.035f * (sinf(PI2 * a->hum_ph) + 0.5f * sinf(2.0f * PI2 * a->hum_ph));

        for (int k = 0; k < AUDIO_VOICES; k++) {
            Voice *v = &a->v[k];
            if (v->dur <= 0.0f || v->t >= v->dur) continue;
            float t = v->t;
            switch (v->kind) {
            case SFX_SINO:
                s += v->gain * (sinf(PI2 * 880.0f * t) * expf(-3.0f * t) +
                                0.5f * sinf(PI2 * 1320.0f * t) * expf(-4.0f * t));
                break;
            case SFX_CLIQUE:
                s += v->gain * rnd(a) * expf(-t * 400.0f);
                break;
            case SFX_ESTATICA: {
                v->lp += 0.25f * (rnd(a) - v->lp);
                float env = (t < 0.02f ? t / 0.02f : 1.0f) * (1.0f - t / v->dur);
                s += v->gain * 0.8f * v->lp * env;
                break;
            }
            case SFX_VINHETA: {
                int nota = (int)(t / 0.18f);
                float tt = t - nota * 0.18f;
                if (nota < 3 && tt < 0.16f) {
                    float onda = sinf(PI2 * NOTAS[nota] * tt) >= 0.0f ? 1.0f : -1.0f;
                    s += v->gain * 0.25f * onda * (1.0f - tt / 0.16f);
                }
                break;
            }
            default:
                break;
            }
            v->t += 1.0f / rate;
        }

        float o = s * 0.8f;
        if (o > 1.0f) o = 1.0f;
        if (o < -1.0f) o = -1.0f;
        out[i] = (int16_t)(o * 30000.0f);
    }
}
