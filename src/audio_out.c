#include "audio_out.h"

#define RATE_IN 22050.0
#define RATE_OUT 48000.0

void resampler_reset(Resampler* r) {
    r->pos = 0; r->prev = 0; r->started = 0;
}

static void put_le16(uint8_t* p, int16_t v) {
    uint16_t u = (uint16_t)v;
    p[0] = u & 255;          /* little endian: byte baixo primeiro */
    p[1] = (u >> 8) & 255;
}

int resampler_run(Resampler* r, const int16_t* in, int n_in, uint8_t* out, int cap_bytes) {
    /* sequência de entrada: r->prev (última amostra anterior), in[0..n_in-1] */
    double step = RATE_IN / RATE_OUT;   /* quanto avança na entrada a cada saída */
    int written = 0;
    if (!r->started) { r->started = 1; r->prev = n_in > 0 ? in[0] : 0; }
    for (;;) {
        int idx = (int)r->pos;               /* índice em in[] */
        if (idx + 1 >= n_in) break;          /* precisa de in[idx] e in[idx+1] */
        if (written + 4 > cap_bytes) break;
        double frac = r->pos - idx;
        int16_t a = idx < 0 ? r->prev : in[idx];
        int16_t b = in[idx + 1];
        double v = a + (b - a) * frac;
        int16_t s = (int16_t)(v < -32768 ? -32768 : v > 32767 ? 32767 : v);
        put_le16(out + written, s);       /* esquerda */
        put_le16(out + written + 2, s);   /* direita */
        written += 4;
        r->pos += step;
    }
    /* desloca a referência para a próxima chamada */
    int consumed = (int)r->pos;
    if (consumed > 0 && consumed <= n_in) {
        r->prev = in[consumed - 1];
        r->pos -= consumed;
    }
    return written;
}
