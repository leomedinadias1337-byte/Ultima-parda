#include <math.h>
#include <string.h>
#include "audio.h"
#include "game.h"   /* SFX_* */

#define NVOICES 24
#define TWO_PI 6.28318530718f
#define MASTER 0.6f

typedef struct {
    int active, noise, wave;
    float f, vol, dur, delay, t, phase;
} Voice;

static Voice V[NVOICES];
static uint32_t seed = 1;
static float drone_phase = 0, drone_lp = 0;

static float frand(void) {           /* [0, 1) — LCG */
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 8) * (1.0f / 16777216.0f);
}

void audio_init(uint32_t s) {
    seed = s ? s : 1u;
    memset(V, 0, sizeof V);
    drone_phase = 0; drone_lp = 0;
}

/* wave: 0 seno, 1 quadrada, 2 serra, 3 triângulo */
static void add(int noise, int wave, float f, float dur, float vol, float delay) {
    for (int i = 0; i < NVOICES; i++) {
        if (!V[i].active) {
            V[i] = (Voice){1, noise, wave, f, vol, dur, delay, 0, 0};
            return;
        }
    }
}

static void tone(int wave, float f, float dur, float vol, float delay) { add(0, wave, f, dur, vol, delay); }
static void noise(float dur, float vol) { add(1, 0, 0, dur, vol, 0); }

void audio_play(int sfx) {
    switch (sfx) {
        case SFX_BELL:   tone(0, 880, 1.4f, 0.14f, 0); tone(0, 1320, 0.9f, 0.05f, 0); break;
        case SFX_CLICK:  tone(1, 1800, 0.03f, 0.06f, 0); break;
        case SFX_KNOCK:  tone(0, 90, 0.25f, 0.7f, 0); noise(0.05f, 0.25f); break;
        case SFX_STATIC: noise(0.8f, 0.1f); break;
        case SFX_STING:  tone(2, 55, 1.6f, 0.2f, 0); tone(2, 58, 1.6f, 0.15f, 0); break;
        case SFX_HEART:  tone(0, 50, 0.12f, 0.5f, 0); tone(0, 45, 0.14f, 0.4f, 0.18f); break;
        case SFX_CREAK:  tone(3, 160 + frand() * 60, 1.2f, 0.04f, 0); break;
        case SFX_SLIDE:  noise(0.4f, 0.05f); break;
        default: break;
    }
}

static float wave_at(int w, float ph) {
    switch (w) {
        case 1: return ph < 0.5f ? 1.0f : -1.0f;
        case 2: return 2.0f * ph - 1.0f;
        case 3: return ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph;
        default: return sinf(TWO_PI * ph);
    }
}

void audio_render(int16_t* out, int n) {
    const float dt = 1.0f / AUDIO_RATE;
    /* zumbido contínuo: serra 55 Hz, filtro passa-baixa de 180 Hz, ganho 0.02 */
    const float lp_a = 1.0f - expf(-TWO_PI * 180.0f / AUDIO_RATE);
    for (int i = 0; i < n; i++) {
        float s = 0;
        drone_phase += 55.0f * dt;
        if (drone_phase >= 1.0f) drone_phase -= 1.0f;
        float raw = 2.0f * drone_phase - 1.0f;
        drone_lp += lp_a * (raw - drone_lp);
        s += drone_lp * 0.02f;

        for (int v = 0; v < NVOICES; v++) {
            Voice* o = &V[v];
            if (!o->active) continue;
            o->t += dt;
            float local = o->t - o->delay;
            if (local < 0) continue;
            if (local >= o->dur) { o->active = 0; continue; }
            float env = o->vol;
            if (!o->noise) {   /* envelope exponencial até 0.0001, como exponentialRamp */
                env = o->vol * expf(logf(0.0001f / o->vol) * local / o->dur);
                o->phase += o->f * dt;
                o->phase -= floorf(o->phase);
                s += wave_at(o->wave, o->phase) * env;
            } else {
                seed = seed * 1664525u + 1013904223u;
                float r = ((int32_t)seed) * (1.0f / 2147483648.0f);
                s += r * env;
            }
        }
        float y = s * MASTER * 32767.0f;
        if (y > 32767.0f) y = 32767.0f;
        if (y < -32768.0f) y = -32768.0f;
        out[i] = (int16_t)y;
    }
}
