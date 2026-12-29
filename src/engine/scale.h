/* Ampliacao suave (bilinear) da tela logica 960x540 para o tamanho do display.
   Substitui o vizinho mais proximo, que deixava blocos (pixelado). */
#ifndef SP_SCALE_H
#define SP_SCALE_H
#include <stdint.h>

#define SCALE_MAX_W 3840
#define SCALE_MAX_H 2160

typedef struct {
    int row;                          /* linha da origem guardada (-1 = vazia) */
    uint32_t px[SCALE_MAX_W];         /* linha da origem ja filtrada na horizontal */
} HSlot;

typedef struct {
    HSlot hs[2];                      /* cache de duas linhas da origem */
    int fast;                         /* 1 = vizinho mais proximo (pixelado, mais rapido) */
    int sw, sh;                       /* tamanho da origem (logico) */
    int ow, oh;                       /* tamanho do destino (regiao ampliada) */
    int x0[SCALE_MAX_W], x1[SCALE_MAX_W];
    uint32_t wx[SCALE_MAX_W];         /* peso 0..256 da coluna x1 */
    int y0[SCALE_MAX_H], y1[SCALE_MAX_H];
    uint32_t wy[SCALE_MAX_H];         /* peso 0..256 da linha y1 */
} Scaler;

/* prepara as tabelas. ow/oh devem ser <= SCALE_MAX_W x SCALE_MAX_H. */
void scaler_init(Scaler *s, int sw, int sh, int ow, int oh);
/* chamar antes de cada quadro novo (o conteudo da origem mudou) */
void scaler_begin(Scaler *s);
/* gera a linha y (0..oh-1) do destino em out[0..ow-1], formato 0xFFRRGGBB.
   Linhas em ordem crescente reaproveitam o filtro horizontal. */
void scaler_row(Scaler *s, const uint32_t *src, int y, uint32_t *out);
#endif
