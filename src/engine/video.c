#include "engine/video.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#define PIXELS (VIDEO_W * VIDEO_H)

static uint8_t *dados;
static size_t tamanho;
static uint32_t nquadros, chave, fps;
static const uint8_t *indice;           /* 8 bytes por quadro: offset, tamanho */
static uint16_t cur[PIXELS];            /* estado atual, RGB565 */
static uint16_t tmp[PIXELS];
static uint32_t saida[PIXELS];          /* 0xRRGGBB */
static int cur_idx = -1;

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

bool video_load(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 4 + 20) { fclose(f); return false; }
    dados = malloc((size_t)n);
    bool ok = dados && fread(dados, 1, (size_t)n, f) == (size_t)n;
    fclose(f);
    if (!ok) { free(dados); dados = NULL; return false; }
    tamanho = (size_t)n;
    if (memcmp(dados, "CVD1", 4) != 0) { free(dados); dados = NULL; return false; }
    uint32_t w = le32(dados + 4), h = le32(dados + 8);
    if (w != VIDEO_W || h != VIDEO_H) { free(dados); dados = NULL; return false; }
    nquadros = le32(dados + 12);
    chave = le32(dados + 16);
    fps = le32(dados + 20);
    indice = dados + 24;
    if (nquadros == 0 || chave == 0 || fps == 0 || 24 + (size_t)nquadros * 8 > tamanho) {
        free(dados); dados = NULL; return false;
    }
    cur_idx = -1;
    return true;
}

bool video_ready(void) {
    return dados != NULL;
}

/* Descomprime o bloco do quadro i em dst (RGB565 cru ou delta). */
static bool bloco(uint32_t i, uint16_t *dst) {
    uint32_t off = le32(indice + i * 8), len = le32(indice + i * 8 + 4);
    if ((size_t)off + len > tamanho) return false;
    uLongf destlen = (uLongf)(PIXELS * 2);
    return uncompress((Bytef *)dst, &destlen, dados + off, (uLong)len) == Z_OK && destlen == PIXELS * 2;
}

static void aplica_delta(uint16_t *base, const uint16_t *d) {
    for (int k = 0; k < PIXELS; k++) base[k] = (uint16_t)(base[k] + d[k]);
}

/* Traz o estado para o quadro alvo: quadro-chave mais deltas, ou avanco incremental. */
static bool posiciona(uint32_t alvo) {
    if (cur_idx < 0 || (int)alvo < cur_idx) {
        uint32_t k = (alvo / chave) * chave;
        if (!bloco(k, cur)) return false;
        cur_idx = (int)k;
    }
    while (cur_idx < (int)alvo) {
        cur_idx++;
        if ((uint32_t)cur_idx % chave == 0) {
            if (!bloco((uint32_t)cur_idx, cur)) return false;
        } else {
            if (!bloco((uint32_t)cur_idx, tmp)) return false;
            aplica_delta(cur, tmp);
        }
    }
    return true;
}

const uint32_t *video_frame_at(float t) {
    if (!dados) return NULL;
    if (t < 0.0f) t = 0.0f;
    uint32_t alvo = (uint32_t)(t * (float)fps) % nquadros;
    if (!posiciona(alvo)) return NULL;
    for (int k = 0; k < PIXELS; k++) {
        uint16_t v = cur[k];
        uint32_t r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31;
        r = (r << 3) | (r >> 2);
        g = (g << 2) | (g >> 4);
        b = (b << 3) | (b >> 2);
        saida[k] = 0xFF000000u | (r << 16) | (g << 8) | b;
    }
    return saida;
}
