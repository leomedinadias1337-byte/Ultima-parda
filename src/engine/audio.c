/* Som: efeitos sintetizados em memoria (sem arquivos), mistura de ate 8 vozes.
   Nao chama nada de plataforma: quem toca o buffer e platform_audio_write. */
#include "engine.h"
#include <math.h>
#include <string.h>

#define MAX_VOICES 8
#define MAX_SAMPLES (AUDIO_RATE * 9 / 10)    /* o efeito mais longo tem 0,9 s */

static int16_t wave[SFX_COUNT][MAX_SAMPLES];
static int wave_len[SFX_COUNT];
static bool ready;

typedef struct { int sfx, pos; bool on; } Voice;
static Voice voices[MAX_VOICES];
static uint32_t seed = 0x2545F491u;

static float noise(void) {                    /* ruido branco deterministico */
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return (float)(seed & 0xffffu) / 32768.0f - 1.0f;
}
static float tone(float f, float t) { return sinf(2.0f * PI_F * f * t); }
static float env_exp(float t, float k) { return expf(-t * k); }

/* cada efeito e escrito num buffer float e depois convertido para 16 bits */
static int synth(Sfx s, float *b, int cap) {
    float sec;
    switch (s) {
    case SFX_UI:    sec = 0.06f; break;
    case SFX_CLICK: sec = 0.04f; break;
    case SFX_BANG:  sec = 0.85f; break;
    case SFX_BLANK: sec = 0.30f; break;
    case SFX_ITEM:  sec = 0.36f; break;
    case SFX_HURT:  sec = 0.55f; break;
    case SFX_WIN:   sec = 0.90f; break;
    case SFX_LOSE:  sec = 0.90f; break;
    case SFX_PASS:  sec = 0.28f; break;
    case SFX_WIND:  sec = 0.88f; break;
    case SFX_RADIO: sec = 0.58f; break;
    case SFX_STEP:  sec = 0.13f; break;
    default: return 0;
    }
    int n = (int)(sec * AUDIO_RATE);
    if (n > cap) n = cap;
    float prev = 0.0f;
    for (int i = 0; i < n; i++) {
        float t = (float)i / AUDIO_RATE, v = 0.0f;
        switch (s) {
        case SFX_UI:
            v = 0.30f * tone(880.0f, t) * env_exp(t, 60.0f);
            break;
        case SFX_CLICK: {                      /* estalo seco: ruido sem graves */
            float x = noise();
            v = 0.35f * (x - prev) * env_exp(t, 180.0f);
            prev = x;
        } break;
        case SFX_BANG: {                       /* pancada grave + ruido do disparo */
            float f = 110.0f * expf(-t * 9.0f) + 40.0f;
            float x = noise();
            v = 0.85f * env_exp(t, 6.5f) * (0.6f * x + 0.4f * prev);
            v += 0.8f * sinf(2.0f * PI_F * f * t) * env_exp(t, 4.0f);
            prev = x;
        } break;
        case SFX_BLANK:                        /* so o martelo batendo */
            v = 0.45f * noise() * env_exp(t, 90.0f) + 0.30f * tone(150.0f, t) * env_exp(t, 25.0f);
            break;
        case SFX_ITEM: {                       /* tres notas subindo */
            int k = (int)(t / 0.12f); if (k > 2) k = 2;
            static const float nota[3] = {523.25f, 659.25f, 783.99f};
            float tk = t - 0.12f * k;
            v = 0.30f * tone(nota[k], tk) * env_exp(tk, 14.0f);
        } break;
        case SFX_HURT: {                       /* queda de tom + chiado */
            float f = 240.0f - 170.0f * (t / sec);
            v = 0.65f * sinf(2.0f * PI_F * f * t) * env_exp(t, 5.0f) + 0.20f * noise() * env_exp(t, 12.0f);
        } break;
        case SFX_WIN: {                        /* arpejo de vitoria */
            static const float nota[4] = {523.25f, 659.25f, 783.99f, 1046.5f};
            int k = (int)(t / 0.16f); if (k > 3) k = 3;
            float tk = t - 0.16f * k;
            v = 0.28f * (tone(nota[k], tk) + 0.3f * tone(nota[k] * 2.0f, tk)) * env_exp(tk, 6.0f);
        } break;
        case SFX_LOSE: {                       /* descida lenta e grave */
            float f = 392.0f * powf(0.5f, t / sec);
            v = 0.45f * sinf(2.0f * PI_F * f * t) * (1.0f - t / sec);
        } break;
        case SFX_PASS: {                       /* dois tons discretos */
            float f = t < 0.14f ? 660.0f : 440.0f, tk = t < 0.14f ? t : t - 0.14f;
            v = 0.18f * tone(f, tk) * env_exp(tk, 18.0f);
        } break;
        case SFX_WIND: {
            float x=noise();
            v=0.18f*(x-prev)+0.055f*tone(43.0f,t)+0.035f*tone(67.0f,t+0.13f);
            prev=x;
            v*=0.5f+0.5f*sinf(PI_F*t/sec);
        } break;
        case SFX_RADIO: {
            float x=noise();
            float carrier=tone(740.0f,t)+0.45f*tone(1180.0f,t);
            v=0.23f*(x-prev)+0.10f*carrier*env_exp(t,1.3f);
            if(t>0.12f && t<0.18f) v+=0.23f*tone(960.0f,t);
            prev=x;
        } break;
        case SFX_STEP: {
            float x=noise();
            v=0.42f*x*env_exp(t,32.0f)+0.30f*tone(72.0f,t)*env_exp(t,24.0f);
        } break;
        default: break;
        }
        float a = i < 64 ? (float)i / 64.0f : 1.0f;     /* ataque de 3 ms: sem estalo */
        b[i] = v * a;
    }
    return n;
}

static void build(void) {
    static float tmp[MAX_SAMPLES];
    for (int s = 0; s < SFX_COUNT; s++) {
        int n = synth((Sfx)s, tmp, MAX_SAMPLES);
        for (int i = 0; i < n; i++) {
            float v = sg_clampf(tmp[i], -1.0f, 1.0f) * 30000.0f;
            wave[s][i] = (int16_t)v;
        }
        wave_len[s] = n;
    }
    ready = true;
}

void audio_trigger(Sfx s) {
    if (!ready) build();
    if ((int)s < 0 || s >= SFX_COUNT) return;
    int slot = -1;
    for (int i = 0; i < MAX_VOICES && slot < 0; i++) if (!voices[i].on) slot = i;
    if (slot < 0) slot = 0;                  /* sem vaga: corta a voz mais antiga */
    voices[slot].sfx = s; voices[slot].pos = 0; voices[slot].on = true;
}

int audio_pull(int16_t *out, int frames) {
    if (!out || frames <= 0) return 0;
    if (!ready) build();
    for (int i = 0; i < frames; i++) {
        float acc = 0.0f;
        for (int v = 0; v < MAX_VOICES; v++) {
            Voice *c = &voices[v];
            if (!c->on) continue;
            acc += wave[c->sfx][c->pos];
            if (++c->pos >= wave_len[c->sfx]) c->on = false;
        }
        acc *= 1.0f / 32768.0f;
        out[i] = (int16_t)(sg_clampf(acc * 0.8f, -1.0f, 1.0f) * 32000.0f);
    }
    return frames;
}
