/* Vetores, utilitarios numericos e ruido deterministico. C99 puro. */
#ifndef VIGIA_VEC_H
#define VIGIA_VEC_H

#include <math.h>
#include <stdint.h>

typedef struct { float x, y, z; } V3;

static inline V3 v3(float x, float y, float z) { V3 r = { x, y, z }; return r; }
static inline V3 v3add(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 v3sub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 v3mul(V3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static inline float v3dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 v3cross(V3 a, V3 b) {
    return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline float v3len(V3 a) { return sqrtf(v3dot(a, a)); }
static inline V3 v3norm(V3 a) {
    float l = v3len(a);
    return l > 1e-9f ? v3mul(a, 1.0f / l) : v3(0.0f, 0.0f, 1.0f);
}
static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smoothstepf(float t) { t = clampf(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }

/* Hash inteiro deterministico (sem estado global). */
static inline uint32_t hash_u32(int32_t x, int32_t y, uint32_t seed) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
/* Valor em [0,1). */
static inline float hash_f(int32_t x, int32_t y, uint32_t seed) {
    return (float)(hash_u32(x, y, seed) & 0xFFFFFFu) / 16777216.0f;
}
/* Ruido de valor suave em 2D, [0,1]. */
static inline float value_noise(float x, float y, uint32_t seed) {
    int32_t xi = (int32_t)floorf(x), yi = (int32_t)floorf(y);
    float tx = smoothstepf(x - floorf(x)), ty = smoothstepf(y - floorf(y));
    float a = hash_f(xi, yi, seed), b = hash_f(xi + 1, yi, seed);
    float c = hash_f(xi, yi + 1, seed), d = hash_f(xi + 1, yi + 1, seed);
    return lerpf(lerpf(a, b, tx), lerpf(c, d, tx), ty);
}

/* Gerador pseudoaleatorio pequeno (xorshift) para uso no jogo e nos testes. */
typedef struct { uint32_t s; } Rng;
static inline uint32_t rng_next(Rng *r) {
    uint32_t x = r->s ? r->s : 0x9E3779B9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    r->s = x;
    return x;
}
static inline float rng_f(Rng *r) { return (float)(rng_next(r) & 0xFFFFFFu) / 16777216.0f; }

#endif
