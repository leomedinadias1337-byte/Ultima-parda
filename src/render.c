#include "render.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define NEAR_Z 0.08f
#define POST_COLS_MAX 1024

uint32_t rgb(int r, int g, int b) {
    if (r < 0) r = 0;
    if (r > 255) r = 255;
    if (g < 0) g = 0;
    if (g > 255) g = 255;
    if (b < 0) b = 0;
    if (b > 255) b = 255;
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

uint32_t color_scale(uint32_t c, float k) {
    float r = (float)((c >> 16) & 255) * k;
    float g = (float)((c >> 8) & 255) * k;
    float b = (float)(c & 255) * k;
    return rgb((int)clampf(r, 0, 255), (int)clampf(g, 0, 255), (int)clampf(b, 0, 255));
}

uint32_t color_mix(uint32_t a, uint32_t b, float t) {
    t = clampf(t, 0.0f, 1.0f);
    int ra = (a >> 16) & 255, ga = (a >> 8) & 255, ba = a & 255;
    int rb = (b >> 16) & 255, gb = (b >> 8) & 255, bb = b & 255;
    return rgb((int)lerpf((float)ra, (float)rb, t),
               (int)lerpf((float)ga, (float)gb, t),
               (int)lerpf((float)ba, (float)bb, t));
}

int render_init(Renderer *r, int w, int h) {
    memset(r, 0, sizeof(*r));
    r->w = w; r->h = h;
    r->color = (uint32_t *)calloc((size_t)w * h, sizeof(uint32_t));
    r->invz = (float *)calloc((size_t)w * h, sizeof(float));
    r->fog_color = rgb(20, 24, 30);
    r->fog_near = 18.0f;
    r->fog_far = 60.0f;
    return r->color && r->invz ? 0 : -1;
}

void render_free(Renderer *r) {
    free(r->color);
    free(r->invz);
    memset(r, 0, sizeof(*r));
}

void render_clear(Renderer *r, uint32_t sky_color) {
    size_t n = (size_t)r->w * r->h;
    for (size_t i = 0; i < n; i++) {
        r->color[i] = sky_color;
        r->invz[i] = 0.0f;
    }
    r->tris_drawn = 0;
}

void render_camera_set(Camera *c, V3 pos, float yaw, float pitch, float hfov_rad, int w) {
    float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
    c->pos = pos;
    c->fwd = v3(sy * cp, sp, cy * cp);
    c->right = v3(cy, 0.0f, -sy);
    c->up = v3cross(c->fwd, c->right);
    c->focal = ((float)w * 0.5f) / tanf(hfov_rad * 0.5f);
}

/* Recorte de poligono contra vz >= NEAR_Z. Retorna numero de vertices (0..4). */
static int clip_near(const V3 *in, int n, V3 *out) {
    int m = 0;
    for (int i = 0; i < n; i++) {
        V3 p = in[i], q = in[(i + 1) % n];
        int pin = p.z >= NEAR_Z, qin = q.z >= NEAR_Z;
        if (pin) out[m++] = p;
        if (pin != qin) {
            float t = (NEAR_Z - p.z) / (q.z - p.z);
            out[m++] = v3(lerpf(p.x, q.x, t), lerpf(p.y, q.y, t), NEAR_Z);
        }
    }
    return m;
}

typedef struct { float x, y, iz; } SV;

/* Restringe [*lo,*hi] aos pixels p com v + s*(p - x0) >= 0. Retorna 0 se o intervalo ficou vazio. */
static int span_clip(float v, float s, int x0, int *lo, int *hi) {
    if (s == 0.0f) return v >= 0.0f;
    float t = clampf(-v / s, -1.0e4f, 1.0e4f);
    if (s > 0.0f) {
        int b = (int)ceilf(x0 + t);
        if (b > *lo) *lo = b;
    } else {
        int b = (int)floorf(x0 + t);
        if (b < *hi) *hi = b;
    }
    return *lo <= *hi;
}

static void raster_tri(Renderer *r, SV a, SV b, SV c, uint32_t col) {
    float area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
    if (area == 0.0f) return;
    float minx = clampf(fminf(a.x, fminf(b.x, c.x)), -1.0f, (float)r->w);
    float maxx = clampf(fmaxf(a.x, fmaxf(b.x, c.x)), -1.0f, (float)r->w);
    float miny = clampf(fminf(a.y, fminf(b.y, c.y)), -1.0f, (float)r->h);
    float maxy = clampf(fmaxf(a.y, fmaxf(b.y, c.y)), -1.0f, (float)r->h);
    int x0 = (int)floorf(minx), x1 = (int)ceilf(maxx);
    int y0 = (int)floorf(miny), y1 = (int)ceilf(maxy);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > r->w - 1) x1 = r->w - 1;
    if (y1 > r->h - 1) y1 = r->h - 1;
    if (x0 > x1 || y0 > y1) return;

    /* Baricentricas normalizadas, lineares em x e y:
       w0 = A0*(y-b.y) - B0*(x-b.x),  w1 = A1*(y-c.y) - B1*(x-c.x),  w2 = 1 - w0 - w1 */
    float inv = 1.0f / area;
    float A0 = (c.x - b.x) * inv, B0 = (c.y - b.y) * inv;
    float A1 = (a.x - c.x) * inv, B1 = (a.y - c.y) * inv;
    float s0 = -B0, s1 = -B1, s2 = -(s0 + s1);   /* derivadas por pixel em x */
    float cx = x0 + 0.5f;

    for (int py = y0; py <= y1; py++) {
        float cy = py + 0.5f;
        float v0 = A0 * (cy - b.y) - B0 * (cx - b.x);
        float v1 = A1 * (cy - c.y) - B1 * (cx - c.x);
        float v2 = 1.0f - v0 - v1;
        int lo = x0, hi = x1;
        if (!span_clip(v0, s0, x0, &lo, &hi)) continue;
        if (!span_clip(v1, s1, x0, &lo, &hi)) continue;
        if (!span_clip(v2, s2, x0, &lo, &hi)) continue;
        float w0 = v0 + s0 * (float)(lo - x0);
        float w1 = v1 + s1 * (float)(lo - x0);
        float w2 = v2 + s2 * (float)(lo - x0);
        int rowbase = py * r->w;
        for (int px = lo; px <= hi; px++) {
            if (w0 >= 0.0f && w1 >= 0.0f && w2 >= 0.0f) {
                float iz = w0 * a.iz + w1 * b.iz + w2 * c.iz;
                int idx = rowbase + px;
                if (iz > r->invz[idx]) {
                    r->invz[idx] = iz;
                    r->color[idx] = col;
                }
            }
            w0 += s0; w1 += s1; w2 += s2;
        }
    }
    r->tris_drawn++;
}

static void emit_clipped(Renderer *r, const Camera *cam, V3 *view, int n, uint32_t color) {
    V3 clipped[8];
    int m = clip_near(view, n, clipped);
    if (m < 3) return;
    SV s[8];
    for (int i = 0; i < m; i++) {
        float iz = 1.0f / clipped[i].z;
        s[i].x = r->w * 0.5f + clipped[i].x * cam->focal * iz;
        s[i].y = r->h * 0.5f - clipped[i].y * cam->focal * iz;
        s[i].iz = iz;
    }
    for (int i = 1; i + 1 < m; i++) raster_tri(r, s[0], s[i], s[i + 1], color);
}

static V3 to_view(const Camera *c, V3 p) {
    V3 d = v3sub(p, c->pos);
    return v3(v3dot(d, c->right), v3dot(d, c->up), v3dot(d, c->fwd));
}

/* Nevoa aplicada uma vez por triangulo, pela distancia media. */
static uint32_t fogged(const Renderer *r, uint32_t col, float z) {
    float t = (z - r->fog_near) / (r->fog_far - r->fog_near);
    return color_mix(col, r->fog_color, smoothstepf(t));
}

void render_tri(Renderer *r, const Camera *c, V3 a, V3 b, V3 cc, uint32_t color) {
    V3 v[3] = { to_view(c, a), to_view(c, b), to_view(c, cc) };
    if (v[0].z < NEAR_Z && v[1].z < NEAR_Z && v[2].z < NEAR_Z) return;
    float zavg = (v[0].z + v[1].z + v[2].z) / 3.0f;
    emit_clipped(r, c, v, 3, fogged(r, color, zavg));
}

V3 render_to_view(const Camera *c, V3 p) { return to_view(c, p); }

void render_tri_view(Renderer *r, const Camera *c, V3 a, V3 b, V3 cc, uint32_t color) {
    V3 v[3] = { a, b, cc };
    if (v[0].z < NEAR_Z && v[1].z < NEAR_Z && v[2].z < NEAR_Z) return;
    float zavg = (v[0].z + v[1].z + v[2].z) / 3.0f;
    emit_clipped(r, c, v, 3, fogged(r, color, zavg));
}

void render_quad(Renderer *r, const Camera *c, V3 a, V3 b, V3 cc, V3 d, uint32_t color) {
    render_tri(r, c, a, b, cc, color);
    render_tri(r, c, a, cc, d, color);
}

void render_box(Renderer *r, const Camera *c, V3 mn, V3 mx, uint32_t top, uint32_t side) {
    V3 p[8] = {
        v3(mn.x, mn.y, mn.z), v3(mx.x, mn.y, mn.z), v3(mx.x, mn.y, mx.z), v3(mn.x, mn.y, mx.z),
        v3(mn.x, mx.y, mn.z), v3(mx.x, mx.y, mn.z), v3(mx.x, mx.y, mx.z), v3(mn.x, mx.y, mx.z)
    };
    /* faces: indices em ordem; a cor de topo vale para a face superior, o resto usa side */
    static const int F[6][4] = {
        {4, 5, 6, 7}, /* topo */
        {0, 1, 5, 4}, /* -z */
        {2, 3, 7, 6}, /* +z */
        {1, 2, 6, 5}, /* +x */
        {3, 0, 4, 7}, /* -x */
        {0, 3, 2, 1}  /* base */
    };
    /* normais externas das faces, na mesma ordem */
    static const V3 N[6] = {
        { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 0.0f, 1.0f },
        { 1.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }
    };
    static const float shade[6] = { 1.0f, 0.78f, 0.78f, 0.62f, 0.62f, 0.45f };
    /* Com a camera fora de um solido convexo fechado, faces de tras nunca aparecem:
       pular essas faces preserva a imagem e corta quase metade dos triangulos. */
    int inside = c->pos.x >= mn.x && c->pos.x <= mx.x &&
                 c->pos.y >= mn.y && c->pos.y <= mx.y &&
                 c->pos.z >= mn.z && c->pos.z <= mx.z;
    /* cada vertice e transformado uma vez, e nao uma vez por face */
    V3 vw[8];
    for (int i = 0; i < 8; i++) vw[i] = render_to_view(c, p[i]);
    for (int f = 0; f < 6; f++) {
        if (!inside && v3dot(N[f], v3sub(c->pos, p[F[f][0]])) <= 0.0f) continue;
        uint32_t col = f == 0 ? top : color_scale(side, shade[f]);
        const V3 *q = vw;
        render_tri_view(r, c, q[F[f][0]], q[F[f][1]], q[F[f][2]], col);
        render_tri_view(r, c, q[F[f][0]], q[F[f][2]], q[F[f][3]], col);
    }
}

static inline uint32_t clamp8(int v) { return v < 0 ? 0u : (v > 255 ? 255u : (uint32_t)v); }

void render_postprocess(Renderer *r, uint32_t frame, int grain_amount) {
    int W = r->w, H = r->h;
    int cx = W / 2, cy = H / 2;
    float icx = 1.0f / (float)cx, icy = 1.0f / (float)cy;
    /* granulado: valor por byte do hash, calculado uma vez por quadro */
    int lut[256];
    for (int i = 0; i < 256; i++) {
        lut[i] = grain_amount > 0 ? i % (2 * grain_amount + 1) - grain_amount : 0;
    }
    /* distancia^2 do centro por coluna, uma vez por quadro (separavel em x e y) */
    float dx2[POST_COLS_MAX];
    int cols = W < POST_COLS_MAX ? W : POST_COLS_MAX;
    for (int x = 0; x < cols; x++) {
        float dx = (float)(x - cx) * icx;
        dx2[x] = dx * dx;
    }
    for (int y = 0; y < H; y++) {
        float dy = (float)(y - cy) * icy, dy2 = dy * dy;
        uint32_t *row = r->color + (size_t)y * W;
        for (int x = 0; x < W; x++) {
            uint32_t c = row[x];
            float d2 = (x < cols ? dx2[x] : (float)((x - cx) * (x - cx)) * icx * icx) + dy2;
            float vig = 1.0f - 0.35f * clampf(d2, 0.0f, 1.0f);
            int n = grain_amount > 0 ? lut[hash_u32(x, y, frame) & 0xFF] : 0;
            int rr = (int)(((c >> 16) & 255) * vig) + n;
            int gg = (int)(((c >> 8) & 255) * vig) + n;
            int bb = (int)((c & 255) * vig) + n;
            row[x] = (clamp8(rr) << 16) | (clamp8(gg) << 8) | clamp8(bb);
        }
    }
}
