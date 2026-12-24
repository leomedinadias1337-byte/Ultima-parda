/* Rasterizador por software: triangulos planos, recorte no plano proximo,
   z-buffer (armazena 1/z) e nevoa por distancia. Sem alocacao por quadro. */
#ifndef VIGIA_RENDER_H
#define VIGIA_RENDER_H

#include <stdint.h>
#include "vec.h"

typedef struct {
    V3 pos;
    V3 fwd, right, up;   /* base ortonormal da camera */
    float focal;         /* distancia focal em pixels */
} Camera;

typedef struct {
    int w, h;
    uint32_t *color;     /* 0xRRGGBB */
    float *invz;        /* 1/z por pixel, 0 = vazio */
    uint32_t fog_color;
    float fog_near, fog_far;
    long tris_drawn;     /* estatistica do quadro atual */
} Renderer;

int render_init(Renderer *r, int w, int h);
void render_free(Renderer *r);
void render_clear(Renderer *r, uint32_t sky_color);
/* Monta a camera a partir de posicao, guinada e arfagem (radianos). */
void render_camera_set(Camera *c, V3 pos, float yaw, float pitch, float hfov_rad, int w);
/* Desenha um triangulo em coordenadas de mundo com cor ja iluminada. */
void render_tri(Renderer *r, const Camera *c, V3 a, V3 b, V3 cc, uint32_t color);
void render_quad(Renderer *r, const Camera *c, V3 a, V3 b, V3 cc, V3 d, uint32_t color);
/* Transforma um ponto de mundo para o espaco de vista da camera (x direita, y cima, z frente). */
V3 render_to_view(const Camera *c, V3 p);
/* Como render_tri, mas com vertices ja em espaco de vista (permite reusar transformacoes). */
void render_tri_view(Renderer *r, const Camera *c, V3 a, V3 b, V3 cc, uint32_t color);
/* Caixa alinhada aos eixos, somente faces visiveis pela camera. */
void render_box(Renderer *r, const Camera *c, V3 mn, V3 mx, uint32_t top, uint32_t side);
/* Vinheta e granulado discreto (estetica de fita). frame e o contador do quadro. */
void render_postprocess(Renderer *r, uint32_t frame, int grain_amount);

/* Utilitarios de cor. */
uint32_t rgb(int r, int g, int b);
uint32_t color_scale(uint32_t c, float k);
uint32_t color_mix(uint32_t a, uint32_t b, float t);

#endif
