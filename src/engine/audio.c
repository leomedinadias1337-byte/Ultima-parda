#include "engine/audio.h"

#include <math.h>
#include <string.h>

#define PI2 6.28318530718f

static const char *NOMES[SFX_COUNT] = {
    "nenhum", "sino", "clique", "estatica", "vinheta", "hum_on", "hum_off",
    "toque", "acerto", "erro", "tique", "papel", "fim"
};

const char *sfx_nome(int sfx) { return (sfx >= 0 && sfx < SFX_COUNT) ? NOMES[sfx] : "?"; }

void audio_init(Audio *a, uint32_t seed)
{
    memset(a, 0, sizeof *a);
    a->rng = seed ? seed : 2463534242u;
}

static float rnd(Audio *a)
{
    uint32_t x = a->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    a->rng = x;
    return (float)(x & 0xFFFFu) / 32768.0f - 1.0f;
}

void audio_play(Audio *a, int sfx)
{
    if (sfx == SFX_HUM_ON) { a->hum = 1; return; }
    if (sfx == SFX_HUM_OFF) { a->hum = 0; return; }
    if (sfx <= SFX_NENHUM || sfx >= SFX_COUNT) return;
    Voice *v = &a->v[a->next];
    a->next = (a->next + 1) % AUDIO_VOICES;
    memset(v, 0, sizeof *v);
    v->kind = sfx;
    switch (sfx) {
    case SFX_SINO:     v->dur = 2.5f;  v->gain = 0.5f;  break;
    case SFX_CLIQUE:   v->dur = 0.03f; v->gain = 0.35f; break;
    case SFX_ESTATICA: v->dur = 0.9f;  v->gain = 0.4f;  break;
    case SFX_VINHETA:  v->dur = 0.7f;  v->gain = 0.4f;  break;
    case SFX_TOQUE:    v->dur = 1.0f;  v->gain = 0.22f; break;
    case SFX_ACERTO:   v->dur = 0.3f;  v->gain = 0.3f;  break;
    case SFX_ERRO:     v->dur = 0.35f; v->gain = 0.3f;  break;
    case SFX_TIQUE:    v->dur = 0.02f; v->gain = 0.25f; break;
    case SFX_PAPEL:    v->dur = 0.25f; v->gain = 0.35f; break;
    case SFX_FIM:      v->dur = 1.8f;  v->gain = 0.35f; break;
    default:           v->dur = 0.5f;  v->gain = 0.3f;  break;
    }
}

void audio_render(Audio *a, int16_t *out, int frames)
{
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
            case SFX_CLIQUE:                       /* o clique de digitacao do INTERVALO */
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
            case SFX_TOQUE: {                      /* telefone: dois tons, toque de 0,4 s com pausa */
                float ciclo = fmodf(t, 1.0f);
                if (ciclo < 0.4f || (ciclo > 0.6f && ciclo < 0.95f)) {
                    float env = (t > v->dur - 0.05f) ? (v->dur - t) / 0.05f : 1.0f;
                    s += v->gain * 0.5f * (sinf(PI2 * 440.0f * t) + sinf(PI2 * 480.0f * t)) * env;
                }
                break;
            }
            case SFX_ACERTO: {                     /* duas notas subindo, rapidas */
                float f = t < 0.08f ? 660.0f : 880.0f;
                float tt = t < 0.08f ? t : t - 0.08f;
                s += v->gain * sinf(PI2 * f * tt) * expf(-tt * 12.0f);
                break;
            }
            case SFX_ERRO:                         /* onda quadrada grave, caindo */
                s += v->gain * 0.5f * (sinf(PI2 * 110.0f * t) >= 0.0f ? 1.0f : -1.0f) * expf(-t * 5.0f);
                break;
            case SFX_TIQUE:
                s += v->gain * sinf(PI2 * 1800.0f * t) * expf(-t * 200.0f);
                break;
            case SFX_PAPEL: {                      /* ruido filtrado com envelope de folha */
                v->lp += 0.12f * (rnd(a) - v->lp);
                float env = sinf(3.14159f * t / v->dur);
                s += v->gain * 0.9f * v->lp * env * env;
                break;
            }
            case SFX_FIM: {                        /* tom caindo de 440 a 110 Hz, com chiado */
                float f = 440.0f * powf(0.25f, t / v->dur);
                v->ph += f / rate;
                if (v->ph >= 1.0f) v->ph -= 1.0f;
                v->lp += 0.2f * (rnd(a) - v->lp);
                float env = (1.0f - t / v->dur);
                s += v->gain * env * (0.7f * sinf(PI2 * v->ph) + 0.25f * v->lp);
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
