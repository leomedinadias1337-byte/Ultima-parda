#include <stddef.h>
#include "engine/scale.h"

/* Mistura bilinear de dois pixels (w de 0 a 256). Vermelho e azul juntos e verde a parte:
   duas multiplicacoes por pixel em vez de seis (mesmo resultado, sem perda). */
static inline uint32_t mix(uint32_t p, uint32_t q, uint32_t w)
{
    uint32_t iw = 256u - w;
    uint32_t rb = (((p & 0xFF00FFu) * iw + (q & 0xFF00FFu) * w) >> 8) & 0xFF00FFu;
    uint32_t g  = (((p & 0x00FF00u) * iw + (q & 0x00FF00u) * w) >> 8) & 0x00FF00u;
    return 0xFF000000u | rb | g;
}

static void axis(int n_out, int n_in, int *a, int *b, uint32_t *w)
{
    for (int i = 0; i < n_out; i++) {
        /* centro do pixel de destino levado para a origem */
        double f = ((i + 0.5) * n_in / (double)n_out) - 0.5;
        if (f < 0) f = 0;
        if (f > n_in - 1) f = n_in - 1;
        int i0 = (int)f;
        int i1 = i0 + 1 < n_in ? i0 + 1 : i0;
        a[i] = i0;
        b[i] = i1;
        w[i] = (uint32_t)((f - i0) * 256.0 + 0.5);
        if (w[i] > 256) w[i] = 256;
    }
}

void scaler_init(Scaler *s, int sw, int sh, int ow, int oh)
{
    s->sw = sw; s->sh = sh; s->ow = ow; s->oh = oh;
    s->fast = 0;
    axis(ow, sw, s->x0, s->x1, s->wx);
    axis(oh, sh, s->y0, s->y1, s->wy);
    scaler_begin(s);
}

void scaler_begin(Scaler *s)
{
    s->hs[0].row = -1;
    s->hs[1].row = -1;
}

/* filtra a linha r da origem na horizontal (uma vez por quadro) */
static const uint32_t *hrow(Scaler *s, const uint32_t *src, int r)
{
    for (int i = 0; i < 2; i++)
        if (s->hs[i].row == r) return s->hs[i].px;
    HSlot *slot = s->hs[0].row < 0 ? &s->hs[0] : (s->hs[1].row < 0 ? &s->hs[1] : &s->hs[0]);
    if (s->hs[0].row >= 0 && s->hs[1].row >= 0) slot = (s->hs[0].row < s->hs[1].row) ? &s->hs[0] : &s->hs[1];
    const uint32_t *in = src + (size_t)r * s->sw;
    for (int x = 0; x < s->ow; x++) {
        int a = s->x0[x], b = s->x1[x];
        slot->px[x] = mix(in[a], in[b], s->wx[x]);
    }
    slot->row = r;
    return slot->px;
}

void scaler_row(Scaler *s, const uint32_t *src, int y, uint32_t *out)
{
    if (s->fast) {                    /* sem filtro: uma leitura por pixel */
        const uint32_t *r = src + (size_t)s->y0[y] * s->sw;
        for (int x = 0; x < s->ow; x++) out[x] = r[s->x0[x]] | 0xFF000000u;
        return;
    }
    const uint32_t *top = hrow(s, src, s->y0[y]);
    const uint32_t *bot = hrow(s, src, s->y1[y]);
    uint32_t wy = s->wy[y];
    for (int x = 0; x < s->ow; x++)
        out[x] = mix(top[x], bot[x], wy);
}
