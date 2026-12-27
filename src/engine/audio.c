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
        case SFX_PASS: {                       /* dois tons: "e a sua vez" */
            float f = t < 0.14f ? 660.0f : 440.0f, tk = t < 0.14f ? t : t - 0.14f;
            v = 0.30f * tone(f, tk) * env_exp(tk, 18.0f);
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

/* ---- musica de fundo: loop sintetizado (Am - F - C - G), sem arquivos ---- */
static bool music_on = false;                 /* desligada: o jogador quer so os efeitos */
static uint32_t mpos;                         /* posicao em amostras desde o inicio */
static float mpad_f[3] = {220.0f, 261.63f, 329.63f}, mpad_ph[3];
static float mbass_ph;

void audio_music(bool on) { music_on = on; }

static float music_sample(void) {
    static const float pad_tgt[4][3] = {
        {220.0f, 261.63f, 329.63f}, {174.61f, 220.0f, 261.63f},
        {130.81f, 164.81f, 196.00f}, {196.00f, 246.94f, 293.66f}};
    static const float bass_f[4] = {110.0f, 87.31f, 65.41f, 98.0f};
    const uint32_t chord_len = AUDIO_RATE * 2u;          /* 2 s por acorde, 120 BPM */
    int idx = (int)((mpos / chord_len) & 3u);
    float tc = (float)(mpos % chord_len) / AUDIO_RATE;   /* tempo dentro do acorde */
    float env = sg_clampf(tc * 1.5f, 0.0f, 1.0f) * sg_clampf((2.0f - tc) * 1.5f, 0.0f, 1.0f);
    float s = 0.0f;
    for (int v = 0; v < 3; v++) {                        /* pad: tres notas do acorde, deslizando */
        mpad_f[v] += (pad_tgt[idx][v] - mpad_f[v]) * 0.0004f;
        mpad_ph[v] += 2.0f * PI_F * mpad_f[v] / AUDIO_RATE;
        if (mpad_ph[v] > 2.0f * PI_F) mpad_ph[v] -= 2.0f * PI_F;
        s += 0.035f * env * sinf(mpad_ph[v]);
    }
    float bt = fmodf(tc, 0.5f);                          /* baixo: pulsa em cada batida */
    mbass_ph += 2.0f * PI_F * bass_f[idx] / AUDIO_RATE;
    if (mbass_ph > 2.0f * PI_F) mbass_ph -= 2.0f * PI_F;
    s += 0.14f * expf(-bt * 5.0f) * sinf(mbass_ph);
    mpos++;
    return s;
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
        if (music_on) acc += music_sample();
        out[i] = (int16_t)(sg_clampf(acc * 0.8f, -1.0f, 1.0f) * 32000.0f);
    }
    return frames;
}
