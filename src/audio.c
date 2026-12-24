#include "audio.h"
#include <string.h>
#include <math.h>

static float dur_of(Sfx k) {
    switch (k) {
        case SFX_STEP: return 0.22f;
        case SFX_DOOR: return 1.1f;
        case SFX_CREAK: return 1.6f;
        case SFX_STATIC: return 1.8f;
        case SFX_DISTANT: return 2.4f;
        case SFX_CLICK: return 0.05f;
        case SFX_TENSION: return 3.0f;
        default: return 0.1f;
    }
}

void audio_init(Audio *a, uint32_t seed) {
    memset(a, 0, sizeof(*a));
    a->rng.s = seed ? seed : 7u;
    a->master = 0.8f;
}

void audio_set_wind(Audio *a, float level) { a->wind_level = clampf(level, 0.0f, 1.0f); }
void audio_set_drone(Audio *a, float level) { a->drone_level = clampf(level, 0.0f, 1.0f); }

void audio_trigger(Audio *a, Sfx kind, float gain) {
    Voice *slot = NULL;
    for (int i = 0; i < AUDIO_VOICES; i++) {
        if (!a->voices[i].active) { slot = &a->voices[i]; break; }
    }
    if (!slot) {
        /* substitui a voz mais antiga (maior tempo decorrido) */
        float best = -1.0f;
        for (int i = 0; i < AUDIO_VOICES; i++) {
            if (a->voices[i].t > best) { best = a->voices[i].t; slot = &a->voices[i]; }
        }
    }
    memset(slot, 0, sizeof(*slot));
    slot->active = 1;
    slot->kind = kind;
    slot->dur = dur_of(kind);
    slot->gain = gain;
}

static float noise_s(Audio *a) { return rng_f(&a->rng) * 2.0f - 1.0f; }

static float voice_sample(Audio *a, Voice *v) {
    float t = v->t, d = v->dur, n = noise_s(a), out = 0.0f;
    float env = clampf(t / 0.01f, 0.0f, 1.0f) * clampf((d - t) / 0.2f, 0.0f, 1.0f);
    switch (v->kind) {
        case SFX_STEP: {
            /* pisada: estalo de terra com corpo grave */
            float e = expf(-t * 38.0f);
            v->lp += 0.35f * (n - v->lp);
            out = v->lp * 0.9f * e + sinf(6.2831853f * 85.0f * t) * expf(-t * 30.0f) * 0.5f;
            break;
        }
        case SFX_DOOR: {
            /* porta: rangido com frequencia decrescente e batida inicial */
            float f = 210.0f - 90.0f * (t / d);
            float e = expf(-t * 2.2f);
            out = sinf(6.2831853f * f * t) * 0.35f * e;
            v->lp += 0.08f * (n - v->lp);
            out += v->lp * 0.25f * e + n * expf(-t * 60.0f) * 0.6f;
            break;
        }
        case SFX_CREAK: {
            /* madeira sob carga: vibrato sutil e ruido filtrado */
            float vib = 1.0f + 0.02f * sinf(6.2831853f * 4.5f * t);
            float f = (320.0f - 110.0f * (t / d)) * vib;
            v->lp += 0.12f * (n - v->lp);
            out = (sinf(6.2831853f * f * t) * 0.22f + v->lp * 0.12f) * env;
            break;
        }
        case SFX_STATIC: {
            /* chiado de radio: ruido com passa-alta e pulsos */
            float gate = 0.5f + 0.5f * sinf(6.2831853f * 11.0f * t);
            v->lp += 0.45f * (n - v->lp);
            float hp = v->lp - v->hp_prev;
            v->hp_prev = v->lp;
            out = hp * 0.9f * gate * env;
            break;
        }
        case SFX_DISTANT: {
            /* pancada distante: grave abafado, atrasado pelo ar */
            float e = expf(-t * 1.6f) * clampf(t / 0.4f, 0.0f, 1.0f);
            v->lp += 0.04f * (n - v->lp);
            out = (sinf(6.2831853f * 52.0f * t) * 0.6f + v->lp * 0.2f) * e;
            break;
        }
        case SFX_CLICK: {
            out = n * expf(-t * 260.0f) * 0.7f;
            break;
        }
        case SFX_TENSION: {
            /* subida de tensao: tom que sobe e ruido crescente */
            float x = t / d;
            float f = 55.0f + 60.0f * x * x;
            v->lp += 0.05f * (n - v->lp);
            out = (sinf(6.2831853f * f * t) * 0.35f + v->lp * 0.15f * x) * x * env;
            break;
        }
        default: break;
    }
    return out * v->gain;
}

void audio_render(Audio *a, int16_t *out, int frames) {
    const float dt = 1.0f / AUDIO_RATE;
    for (int i = 0; i < frames; i++) {
        /* vento: ruido passa-baixa com rajadas lentas */
        a->wind_phase += dt;
        float gust = 0.55f + 0.45f * sinf(a->wind_phase * 0.37f) * sinf(a->wind_phase * 0.11f + 1.3f);
        float alpha = 0.004f + 0.01f * gust;
        a->wind_lp += alpha * (noise_s(a) - a->wind_lp);
        float wind = a->wind_lp * 2.2f * a->wind_level * gust;

        /* drone grave, bem baixo, com modulacao lenta */
        a->drone_phase += dt;
        float dr = (sinf(6.2831853f * 41.0f * a->drone_phase) * 0.7f
                  + sinf(6.2831853f * 82.0f * a->drone_phase) * 0.15f)
                 * (0.6f + 0.4f * sinf(a->drone_phase * 0.7f));
        float drone = dr * 0.35f * a->drone_level;

        float s = wind + drone;
        for (int v = 0; v < AUDIO_VOICES; v++) {
            Voice *vo = &a->voices[v];
            if (!vo->active) continue;
            s += voice_sample(a, vo);
            vo->t += dt;
            if (vo->t >= vo->dur) vo->active = 0;
        }
        s *= a->master;
        /* limitador suave */
        s = s / (1.0f + fabsf(s));
        out[i] = (int16_t)clampf(s * 32767.0f, -32767.0f, 32767.0f);
    }
}
