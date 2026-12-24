/* Rasterizador por software com iluminacao adiada (por pixel) e ACES. */
#include "engine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RGB(r,g,b) (((uint32_t)(r)<<16) | ((uint32_t)(g)<<8) | (uint32_t)(b))
#define CR(c) (((c)>>16)&255u)
#define CG(c) (((c)>>8)&255u)
#define CB(c) ((c)&255u)
#define NEAR_Z 0.18f
#define MAX_TRIS 24000
#define LUT_SIZE 1024
/* Perfis: normal (padrao) e SETE_FAST (extremo: blocos 8x8 e sem oclusao por raio). */
#ifdef SETE_FAST
#define BLOCK_SHIFT 3
#define RT_ON 0
#else
#define BLOCK_SHIFT 2
#define RT_ON 1
#endif


typedef struct { float x[3], y[3], iz[3]; Vec3 n[3]; int minx, maxx, miny, maxy, mat; uint32_t color; } ScreenTri;
typedef struct { Vec3 p, n; } Vert;
static ScreenTri tris[MAX_TRIS];
static int tri_count;
static Renderer *job_r;
static bool pending;
static float cy_, sy_, cp_, sp_;
static unsigned char tone[LUT_SIZE];
static Vec3 lcam[MAX_LIGHTS], lcam_dir[MAX_LIGHTS], occ[32];
static float occr[32], occinv[32];
static bool has_sel;
static int sx0, sy0, sx1, sy1;   /* caixa do que esta selecionado */
static int nocc;
void renderer_occluder(Renderer *r, Vec3 p, float radius) { (void)r; if (nocc < 32) { occ[nocc] = p; occinv[nocc] = 1.0f/(radius*radius); occr[nocc++] = radius*radius; } }

static void run_serial(RenderJob job) { for (int k = 0; k < RENDER_STRIPES; k++) job(k); }
void (*renderer_parallel)(RenderJob job) = run_serial;
/* percorre so as linhas da faixa k (blocos de 8 linhas) entre y0 e y1 */
#define FOR_ROWS(y,k,y0,y1) \
    for (int b_ = ((y0)>>3) + ((k) - ((y0)>>3)%RENDER_STRIPES + RENDER_STRIPES)%RENDER_STRIPES; b_*8 <= (y1); b_ += RENDER_STRIPES) \
        for (int y = b_*8 < (y0) ? (y0) : b_*8; y <= (y1) && y < b_*8+8; y++)

/* 1/sqrt(x): no Xenon, sqrt e divisao param o pipeline; usa estimativa + Newton */
static inline float rsqrt_(float x) {
#ifdef SETE_XENON
    double e; __asm__("frsqrte %0,%1" : "=f"(e) : "f"((double)x));
    float y = (float)e;
    return y * (1.5f - 0.5f*x*y*y);
#else
    return 1.0f / sqrtf(x);
#endif
}
static float snorm[256];

static void build_vignette(Renderer *r) {
    for (int y = 0; y < r->ph; y++) for (int x = 0; x < r->pw; x++) {
        float vx = (float)x/r->pw - 0.5f, vy = (float)y/r->ph - 0.5f, q = vx*vx + vy*vy;
        r->vig[(size_t)y*r->pw+x] = ((uint32_t)(256.0f*(1.0f - q*q*1.5f - q*0.35f)) << 16) | (uint32_t)(q*512.0f);
    }
}

bool renderer_init(Renderer *r, int width, int height) {
    if (!r || width < 64 || height < 48 || width > 640 || height > 400) return false;
    memset(r, 0, sizeof(*r));
    r->width = width; r->height = height; r->ss = RENDER_SS;
    r->pw = width * RENDER_SS; r->ph = height * RENDER_SS;
    size_t n = (size_t)r->pw * (size_t)r->ph;
    r->pixels = calloc(n, sizeof(uint32_t));
    r->depth = malloc(n * sizeof(float));
    r->normals = malloc(n * sizeof(uint32_t));
    r->vig = malloc(n * sizeof(uint32_t));
    if (!r->vig || !r->pixels || !r->depth || !r->normals) { renderer_destroy(r); return false; }
    for (int i = 0; i < LUT_SIZE; i++) {
        float v = (float)i / 256.0f;
        float a = v * (2.51f * v + 0.03f) / (v * (2.43f * v + 0.59f) + 0.14f);
        tone[i] = (unsigned char)(255.0f * sg_clampf(a, 0.0f, 1.0f));
    }
    for (int i = 0; i < 256; i++) { snorm[i] = (i-128)*(1.0f/127.0f); }
    build_vignette(r);
    return true;
}

void renderer_destroy(Renderer *r) {
    if (!r) return;
    free(r->pixels); free(r->depth); free(r->normals); free(r->vig);
    memset(r, 0, sizeof(*r));
    tri_count = 0; pending = false;
}

void renderer_set_scale(Renderer *r, int ss) {
    if (ss < 1 || ss > RENDER_SS || ss == r->ss) return;
    r->ss = ss; r->pw = r->width * ss; r->ph = r->height * ss;
    build_vignette(r);
}


static Vec3 rotate(Vec3 d) {
    float lx = d.x * cy_ - d.z * sy_, lz = d.x * sy_ + d.z * cy_;
    return sg_v3(lx, d.y * cp_ - lz * sp_, d.y * sp_ + lz * cp_);
}
static Vec3 to_camera(const Renderer *r, Vec3 p) {
    return rotate(sg_v3(p.x - r->camera.x, p.y - r->camera.y, p.z - r->camera.z));
}

void renderer_begin(Renderer *r, Vec3 camera, float yaw, float pitch) {
    r->camera = camera; r->yaw = yaw; r->pitch = pitch;
    cy_ = cosf(yaw); sy_ = sinf(yaw); cp_ = cosf(pitch); sp_ = sinf(pitch);
    r->light_count = r->shadow_count = 0;
    r->material = MAT_MATTE; r->shadow_y = -1000.0f;
    r->damage = r->flash = 0.0f;
    r->frame++;
    tri_count = 0; nocc = 0; pending = true; has_sel = false; sx0 = sy0 = 1<<20; sx1 = sy1 = -(1<<20);
}

void renderer_light(Renderer *r, Vec3 pos, float cr, float cg, float cb, float falloff) {
    if (r->light_count >= MAX_LIGHTS) return;
    Light l;
    memset(&l, 0, sizeof(l));
    l.pos = pos; l.r = cr; l.g = cg; l.b = cb; l.falloff = falloff;
    r->lights[r->light_count++] = l;
}

void renderer_spot(Renderer *r, Vec3 pos, Vec3 direction, float cr, float cg, float cb,
                   float falloff, float inner_cos, float outer_cos) {
    if (r->light_count >= MAX_LIGHTS) return;
    float len = sqrtf(direction.x*direction.x + direction.y*direction.y + direction.z*direction.z);
    if (len < 1e-6f) return;
    Light l;
    memset(&l, 0, sizeof(l));
    l.pos = pos;
    l.direction = sg_v3(direction.x/len, direction.y/len, direction.z/len);
    l.r = cr; l.g = cg; l.b = cb; l.falloff = falloff;
    l.inner_cos = sg_clampf(inner_cos, -1.0f, 1.0f);
    l.outer_cos = sg_clampf(outer_cos, -1.0f, l.inner_cos);
    l.spot = true;
    r->lights[r->light_count++] = l;
}

void renderer_shadow(Renderer *r, float x, float z, float rx, float rz, float strength) {
    if (r->shadow_count >= MAX_SHADOWS) return;
    Shadow s = { x, z, 1.0f/rx, 1.0f/rz, strength };  /* rx/rz guardam o inverso */
    r->shadows[r->shadow_count++] = s;
}

/* ---- geometria ---- */
static void push(Renderer *r, const Vert *a, const Vert *b, const Vert *c, uint32_t color) {
    if (tri_count >= MAX_TRIS) return;
    ScreenTri *t = &tris[tri_count];
    const Vert *v[3] = { a, b, c };
    /* Slightly wider first-person field of view (previously 0.82f). */
    const float focal = (float)r->ph * 0.74f;
    for (int i = 0; i < 3; i++) {
        float iz = 1.0f / v[i]->p.z;
        t->x[i] = (float)r->pw * 0.5f + v[i]->p.x * focal * iz;
        t->y[i] = (float)r->ph * 0.52f - v[i]->p.y * focal * iz;
        t->iz[i] = iz; t->n[i] = v[i]->n;
    }
    float area = (t->x[2]-t->x[0])*(t->y[1]-t->y[0]) - (t->y[2]-t->y[0])*(t->x[1]-t->x[0]);
    if (fabsf(area) < 0.001f) return;
    float lx = fminf(t->x[0], fminf(t->x[1], t->x[2])), hx = fmaxf(t->x[0], fmaxf(t->x[1], t->x[2]));
    float ly = fminf(t->y[0], fminf(t->y[1], t->y[2])), hy = fmaxf(t->y[0], fmaxf(t->y[1], t->y[2]));
    if (hx < 0 || hy < 0 || lx >= (float)r->pw || ly >= (float)r->ph) return;
    t->minx = lx < 0 ? 0 : (int)lx;  t->miny = ly < 0 ? 0 : (int)ly;
    t->maxx = hx >= (float)(r->pw-1) ? r->pw-1 : (int)hx + 1;
    t->maxy = hy >= (float)(r->ph-1) ? r->ph-1 : (int)hy + 1;
    t->color = color; t->mat = r->material;
    if (r->material & MAT_SELECT) {
        has_sel = true;
        if (t->minx < sx0) sx0 = t->minx;
        if (t->miny < sy0) sy0 = t->miny;
        if (t->maxx > sx1) sx1 = t->maxx;
        if (t->maxy > sy1) sy1 = t->maxy;
    }
    tri_count++;
}

/* recorte no plano proximo */
static void emit(Renderer *r, const Vert in[3], uint32_t color) {
    Vert poly[5];
    int n = 0;
    for (int i = 0; i < 3; i++) {
        Vert cur = in[i], prev = in[(i+2)%3];
        bool ci = cur.p.z >= NEAR_Z, pi = prev.p.z >= NEAR_Z;
        if (ci != pi) {
            float t = (NEAR_Z - prev.p.z) / (cur.p.z - prev.p.z);
            Vert m;
            m.p = sg_v3(sg_lerp(prev.p.x,cur.p.x,t), sg_lerp(prev.p.y,cur.p.y,t), NEAR_Z);
            m.n = cur.n;
            poly[n++] = m;
        }
        if (ci) poly[n++] = cur;
    }
    for (int i = 1; i < n - 1; i++) push(r, &poly[0], &poly[i], &poly[i+1], color);
}

void renderer_triangle_n(Renderer *r, const Vec3 p[3], const Vec3 n[3], uint32_t color) {
    Vert v[3];
    for (int i = 0; i < 3; i++) { v[i].p = to_camera(r, p[i]); v[i].n = rotate(n[i]); }
    int back = 0;
    for (int i = 0; i < 3; i++) back += v[i].n.x*v[i].p.x + v[i].n.y*v[i].p.y + v[i].n.z*v[i].p.z > 0.0f;
    if (back == 3) return;
    emit(r, v, color);
}

void renderer_triangle(Renderer *r, Vec3 a, Vec3 b, Vec3 c, uint32_t color) {
    Vert v[3];
    v[0].p = to_camera(r, a); v[1].p = to_camera(r, b); v[2].p = to_camera(r, c);
    Vec3 u = sg_v3(v[1].p.x-v[0].p.x, v[1].p.y-v[0].p.y, v[1].p.z-v[0].p.z);
    Vec3 w = sg_v3(v[2].p.x-v[0].p.x, v[2].p.y-v[0].p.y, v[2].p.z-v[0].p.z);
    Vec3 n = sg_v3(u.y*w.z-u.z*w.y, u.z*w.x-u.x*w.z, u.x*w.y-u.y*w.x);
    float l = sqrtf(n.x*n.x + n.y*n.y + n.z*n.z);
    if (l < 1e-9f) return;
    if (n.x*v[0].p.x + n.y*v[0].p.y + n.z*v[0].p.z > 0) l = -l;  /* vira para a camera */
    n.x /= l; n.y /= l; n.z /= l;
    v[0].n = v[1].n = v[2].n = n;
    emit(r, v, color);
}

void renderer_quad(Renderer *r, Vec3 a, Vec3 b, Vec3 c, Vec3 d, uint32_t color) {
    renderer_triangle(r, a, b, c, color);
    renderer_triangle(r, a, c, d, color);
}

void renderer_box(Renderer *r, Vec3 c, Vec3 s, uint32_t color) {
    float x0=c.x-s.x*.5f, x1=c.x+s.x*.5f, y0=c.y-s.y*.5f, y1=c.y+s.y*.5f, z0=c.z-s.z*.5f, z1=c.z+s.z*.5f;
    Vec3 p[8] = {{x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}};
    static const int f[6][4] = {{0,1,2,3},{5,4,7,6},{4,0,3,7},{1,5,6,2},{3,2,6,7},{4,5,1,0}};
    const Vec3 e = r->camera;
    const bool see[6] = { e.z < z0, e.z > z1, e.x < x0, e.x > x1, e.y > y1, e.y < y0 };
    for (int i = 0; i < 6; i++) if (see[i]) renderer_quad(r, p[f[i][0]], p[f[i][1]], p[f[i][2]], p[f[i][3]], color);
}

/* cilindro/cone entre dois pontos quaisquer, com normais suaves e tampas */
/* Tabela cos/sin pre-calculada uma vez para todas as contagens de lados (3..32).
   Antes, o cache de uma unica contagem era recalculado a cada alternancia de lados. */
static float cyl_c[33][33], cyl_s[33][33];
static bool cyl_ready;
static void cyl_init(void) {
    if (cyl_ready) return;
    cyl_ready = true;
    for (int n = 3; n <= 32; n++)
        for (int j = 1; j <= n; j++) {
            float g = j * 2.0f * PI_F / n;
            cyl_c[n][j] = cosf(g); cyl_s[n][j] = sinf(g);
        }
}

void renderer_cylinder(Renderer *r, Vec3 a, Vec3 b, float ra, float rb, uint32_t color, int sides) {
    Vec3 d = sg_v3(b.x-a.x, b.y-a.y, b.z-a.z);
    float l = sqrtf(d.x*d.x + d.y*d.y + d.z*d.z);
    if (l < 1e-5f) return;
    d.x/=l; d.y/=l; d.z/=l;
    Vec3 h = fabsf(d.y) < 0.9f ? sg_v3(0,1,0) : sg_v3(1,0,0);
    Vec3 u = sg_v3(h.y*d.z-h.z*d.y, h.z*d.x-h.x*d.z, h.x*d.y-h.y*d.x);
    float ul = sqrtf(u.x*u.x + u.y*u.y + u.z*u.z);
    u.x/=ul; u.y/=ul; u.z/=ul;
    Vec3 v = sg_v3(d.y*u.z-d.z*u.y, d.z*u.x-d.x*u.z, d.x*u.y-d.y*u.x);
    if (sides < 3 || sides > 32) return;
    cyl_init();
    Vec3 n0 = u;
    for (int i = 1; i <= sides; i++) {
        float c = cyl_c[sides][i], s = cyl_s[sides][i];
        Vec3 n1 = sg_v3(u.x*c+v.x*s, u.y*c+v.y*s, u.z*c+v.z*s);
        Vec3 a0 = sg_v3(a.x+n0.x*ra, a.y+n0.y*ra, a.z+n0.z*ra), a1 = sg_v3(a.x+n1.x*ra, a.y+n1.y*ra, a.z+n1.z*ra);
        Vec3 b0 = sg_v3(b.x+n0.x*rb, b.y+n0.y*rb, b.z+n0.z*rb), b1 = sg_v3(b.x+n1.x*rb, b.y+n1.y*rb, b.z+n1.z*rb);
        Vec3 p1[3] = {a0,b0,b1}, q1[3] = {n0,n0,n1}, p2[3] = {a0,b1,a1}, q2[3] = {n0,n1,n1};
        renderer_triangle_n(r, p1, q1, color);
        renderer_triangle_n(r, p2, q2, color);
        if ((r->camera.x-b.x)*d.x + (r->camera.y-b.y)*d.y + (r->camera.z-b.z)*d.z > 0.0f) renderer_triangle(r, b, b0, b1, color);
        if ((r->camera.x-a.x)*d.x + (r->camera.y-a.y)*d.y + (r->camera.z-a.z)*d.z < 0.0f) renderer_triangle(r, a, a1, a0, color);
        n0 = n1;
    }
}

/* esfera unitaria pre-calculada: [0] normal, [1] pequena */
static Vec3 unit[2][8][13];
static void unit_init(void) {
    static bool done;
    if (done) return;
    done = true;
    for (int t = 0; t < 2; t++) {
        int st = t ? 4 : 7, sl = t ? 6 : 12;
        for (int i = 0; i <= st; i++) for (int j = 0; j <= sl; j++) {
            float th = PI_F*i/st, ph = 2.0f*PI_F*j/sl;
            unit[t][i][j] = sg_v3(sinf(th)*cosf(ph), cosf(th), sinf(th)*sinf(ph));
        }
    }
}

void renderer_ellipsoid(Renderer *r, Vec3 c, Vec3 rad, uint32_t color) {
    unit_init();
    int t = rad.x < 0.1f && rad.y < 0.1f && rad.z < 0.1f;
    const int ST = t ? 4 : 7, SL = t ? 6 : 12;
    float ix = 1.0f/rad.x, iy = 1.0f/rad.y, iz = 1.0f/rad.z;
    for (int i = 0; i < ST; i++) for (int j = 0; j < SL; j++) {
        Vec3 p[4], n[4];
        for (int k = 0; k < 4; k++) {
            Vec3 u = unit[t][i + (k>>1)][j + (k==1||k==2)];
            p[k] = sg_v3(c.x+u.x*rad.x, c.y+u.y*rad.y, c.z+u.z*rad.z);
            Vec3 m = sg_v3(u.x*ix, u.y*iy, u.z*iz);
            float l = rsqrt_(m.x*m.x + m.y*m.y + m.z*m.z);
            n[k] = sg_v3(m.x*l, m.y*l, m.z*l);
        }
        Vec3 pa[3] = {p[0],p[1],p[2]}, na[3] = {n[0],n[1],n[2]}, pb[3] = {p[0],p[2],p[3]}, nb[3] = {n[0],n[2],n[3]};
        renderer_triangle_n(r, pa, na, color);
        renderer_triangle_n(r, pb, nb, color);
    }
}

/* ---- passes paralelos ---- */
static inline uint32_t pack_n(float x, float y, float z, int mat) {
    int a = (int)(x*127.0f)+128, b = (int)(y*127.0f)+128, c = (int)(z*127.0f)+128;
    return (uint32_t)(a&255) | ((uint32_t)(b&255)<<8) | ((uint32_t)(c&255)<<16) | ((uint32_t)mat<<24);
}

static void raster(Renderer *r, const ScreenTri *t, int k) {
    float ax=t->x[0], ay=t->y[0], bx=t->x[1], by=t->y[1], cx=t->x[2], cy=t->y[2];
    float inv = 1.0f / ((cx-ax)*(by-ay) - (cy-ay)*(bx-ax));
    float d0 = (cy-by)*inv, d1 = (ay-cy)*inv, d2 = -d0 - d1;
    float id0 = d0 != 0.0f ? 1.0f/d0 : 0.0f, id1 = d1 != 0.0f ? 1.0f/d1 : 0.0f, id2 = d2 != 0.0f ? 1.0f/d2 : 0.0f;
    float diz = d0*t->iz[0] + d1*t->iz[1] + d2*t->iz[2];
    bool flat = t->n[0].x==t->n[1].x && t->n[0].y==t->n[1].y && t->n[1].x==t->n[2].x && t->n[1].y==t->n[2].y;
    uint32_t fn = pack_n(t->n[0].x, t->n[0].y, t->n[0].z, t->mat), color = t->color;
    float px = (float)t->minx + 0.5f;
    int width = t->maxx - t->minx;
    FOR_ROWS(y, k, t->miny, t->maxy) {
        float py = (float)y + 0.5f;
        float w0 = ((px-bx)*(cy-by) - (py-by)*(cx-bx))*inv;
        float w1 = ((px-cx)*(ay-cy) - (py-cy)*(ax-cx))*inv;
        float w2 = 1.0f - w0 - w1;
        /* trecho da linha que esta dentro do triangulo */
        float lo = 0.0f, hi = (float)width;
#define EDGE(w,d,id) \
        if (d > 0.0f) { float e = (-0.0001f - w)*id; if (e > lo) lo = e; } \
        else if (d < 0.0f) { float e = (-0.0001f - w)*id; if (e < hi) hi = e; } \
        else if (w < -0.0001f) continue;
        EDGE(w0,d0,id0) EDGE(w1,d1,id1) EDGE(w2,d2,id2)
#undef EDGE
        if (lo > hi) continue;
        int i0 = (int)lo, i1 = (int)hi;
        if ((float)i0 < lo) i0++;
        if (i0 > i1) continue;
        size_t o = (size_t)y * r->pw + t->minx;
        float *dp = r->depth + o;
        uint32_t *cp = r->pixels + o, *np = r->normals + o;
        float iz = w0*t->iz[0] + w1*t->iz[1] + w2*t->iz[2] + diz*(float)i0;
        if (flat) {
            for (int i = i0; i <= i1; i++, iz += diz)
                if (iz > dp[i]) { dp[i] = iz; cp[i] = color; np[i] = fn; }
        } else {
            /* a luz e calculada a cada 2 pixels, entao a normal tambem */
            uint32_t pn = 0; int last = -9;
            for (int i = i0; i <= i1; i++, iz += diz) {
                if (iz <= dp[i]) continue;
                if (i - last >= 2) {
                    float u = w0 + d0*(float)i, v = w1 + d1*(float)i, w = 1.0f - u - v;
                    pn = pack_n(u*t->n[0].x + v*t->n[1].x + w*t->n[2].x,
                                u*t->n[0].y + v*t->n[1].y + w*t->n[2].y,
                                u*t->n[0].z + v*t->n[1].z + w*t->n[2].z, t->mat);
                    last = i;
                }
                dp[i] = iz; cp[i] = color; np[i] = pn;
            }
        }
    }
}

/* ordem de frente para tras: pixels escondidos sao rejeitados cedo */
#define BUCKETS 256
static uint16_t order[MAX_TRIS];
static void sort_tris(void) {
    static int start[BUCKETS];
    static uint8_t key[MAX_TRIS];
    memset(start, 0, sizeof(start));
    for (int i = 0; i < tri_count; i++) {
        float m = fmaxf(tris[i].iz[0], fmaxf(tris[i].iz[1], tris[i].iz[2]));
        int q = (int)(m * 600.0f);
        key[i] = (uint8_t)(255 - (q > 255 ? 255 : q));
        start[key[i]]++;
    }
    for (int i = 0, sum = 0; i < BUCKETS; i++) { int n = start[i]; start[i] = sum; sum += n; }
    for (int i = 0; i < tri_count; i++) order[start[key[i]]++] = (uint16_t)i;
}

typedef struct { uint32_t pn; float iz; int l[3], s[3]; } LightSample;
static inline int fix8(float v) { return v > 8.0f ? 2056 : (int)(v*257.0f); }
static inline uint32_t tone_at(int i) { return tone[i < LUT_SIZE ? i : LUT_SIZE-1]; }

/* A luz (parte cara) e calculada uma vez por bloco 2x2 e reaproveitada nos vizinhos
   da mesma superficie. A cor continua por pixel, entao as bordas ficam nitidas. */
static inline uint32_t post_px(uint32_t c, int fl) {
    int cr = (int)CR(c), cg = (int)CG(c), cb = (int)CB(c);
    cr = cr + ((cr-96)*8 >> 8);
    cg = cg + ((cg-96)*4 >> 8);
    cb = cb + ((cb-96)*2 >> 8);
    if (fl) { cr += (255-cr)*fl >> 8; cg += (235-cg)*fl >> 8; cb += (190-cb)*fl >> 8; }
    return RGB(cr<0?0:cr>255?255:cr, cg<0?0:cg>255?255:cg, cb<0?0:cb>255?255:cb);
}
static void shade_rows(Renderer *r, int k) {
    const float focal = (float)r->ph*0.74f, ifo = 1.0f/focal;
    const float hx = r->pw*0.5f, hy = r->ph*0.52f;
    const int fl = (int)(r->flash*256.0f);
    LightSample cache[((GAME_W*RENDER_SS)>>BLOCK_SHIFT) + 2];
    FOR_ROWS(y, k, 0, r->ph-1) {
        size_t o = (size_t)y*r->pw;
        float rt = 1.0f, rtz = -1.0f;
        if (!(y & ((1<<BLOCK_SHIFT)-1))) for (int i = 0; i <= (r->pw>>BLOCK_SHIFT); i++) cache[i].iz = -1.0f;
        for (int x = 0; x < r->pw; x++) {
            float iz = r->depth[o+x];
            if (iz <= 0.0f) { r->pixels[o+x] = post_px(RGB(3,3,3), fl); r->normals[o+x] = 0; continue; }
            uint32_t c = r->pixels[o+x], pn = r->normals[o+x];
            int mat = (int)(pn >> 24) & 3;
            if (mat == MAT_GLOW) {
                r->pixels[o+x] = post_px(RGB(tone_at(CR(c)*565>>8), tone_at(CG(c)*565>>8), tone_at(CB(c)*565>>8)), fl);
                continue;
            }
            LightSample *q = &cache[x>>BLOCK_SHIFT];
            /* mesma superficie: material igual, normal e profundidade proximas */
            if (((pn ^ q->pn) & 0xfff0f0f0u) || fabsf(iz - q->iz) > 0.012f*iz) {
                float z = 1.0f/iz;
float X = ((float)x+0.5f-hx)*z*ifo, Y = (hy-(float)y-0.5f)*z*ifo;
                float nx = snorm[pn&255], ny = snorm[(pn>>8)&255], nz = snorm[(pn>>16)&255];
                float lr = 0.23f, lg = 0.24f, lb = 0.25f, spec_r = 0, spec_g = 0, spec_b = 0;
                for (int i = 0; i < r->light_count; i++) {
                    const Light *l = &r->lights[i];
                    float dx = lcam[i].x-X, dy = lcam[i].y-Y, dz = lcam[i].z-z;
                    float d2 = dx*dx + dy*dy + dz*dz + 1e-4f, id = rsqrt_(d2);
                    float nd = (nx*dx + ny*dy + nz*dz)*id;
                    if (nd <= 0) continue;
                    float att = 1.0f/(1.0f + l->falloff*d2);
                    if (l->spot) {
                        /* Cone is measured from the lamp toward the shaded point. */
                        float vx = -dx*id, vy = -dy*id, vz = -dz*id;
                        float cone = lcam_dir[i].x*vx + lcam_dir[i].y*vy + lcam_dir[i].z*vz;
                        if (cone <= l->outer_cos) continue;
                        float t = sg_clampf((cone-l->outer_cos) /
                                            (l->inner_cos-l->outer_cos+1e-6f), 0.0f, 1.0f);
                        t = t*t*(3.0f-2.0f*t);
                        att *= t;
                    }
                    /* ray tracing: raio de sombra do pixel ate a lampada */
                    if (RT_ON && i == 0 && (!(x & 3) || fabsf(z - rtz) > 0.05f)) { rt = 1.0f; rtz = z; for (int j = 0; j < nocc; j++) {
                        float ox = occ[j].x-X, oy = occ[j].y-Y, oz = occ[j].z-z, R2 = occr[j];
                        float tr = (ox*dx + oy*dy + oz*dz)*id*id;
                        if (tr <= 0.02f || tr >= 0.95f || ox*ox+oy*oy+oz*oz < R2*1.6f) continue;
                        float qx = ox-dx*tr, qy = oy-dy*tr, qz = oz-dz*tr, q = (qx*qx+qy*qy+qz*qz)*occinv[j];
                        if (q < 1.6f) rt *= 0.25f + 0.75f*sg_clampf((q-0.4f)*0.833f, 0, 1);
                    } }
                    if (i == 0) att *= rt;
                    float e = nd*att;
                    lr += l->r*e; lg += l->g*e; lb += l->b*e;
                    if (mat == MAT_METAL) {
                        float iv = rsqrt_(X*X + Y*Y + z*z);
                        float Hx = dx*id - X*iv, Hy = dy*id - Y*iv, Hz = dz*id - z*iv;
                        float s = (nx*Hx + ny*Hy + nz*Hz)*rsqrt_(Hx*Hx + Hy*Hy + Hz*Hz + 1e-6f);
                        if (s > 0) { s*=s; s*=s; s*=s; s*=s; s*=att*1.4f; spec_r += l->r*s; spec_g += l->g*s; spec_b += l->b*s; }
                    }
                }
                /* sombras de contato no tampo */
                float wdy = Y*cp_ + z*sp_, wlz = -Y*sp_ + z*cp_;
                float wy = r->camera.y + wdy;
                if (fabsf(wy - r->shadow_y) < 0.03f) {
                    float wx = r->camera.x + X*cy_ + wlz*sy_, wz = r->camera.z - X*sy_ + wlz*cy_;
                    float occ = 1.0f;
                    for (int i = 0; i < r->shadow_count; i++) {
                        const Shadow *s = &r->shadows[i];
                        float u = (wx-s->x)*s->rx, v = (wz-s->z)*s->rz, q = u*u + v*v;
                        if (q < 1.0f) occ *= 1.0f - s->strength*(1.0f-q);
                    }
                    lr*=occ; lg*=occ; lb*=occ; spec_r*=occ; spec_g*=occ; spec_b*=occ;
                }
                                q->pn = pn; q->iz = iz;
                q->l[0] = fix8(lr); q->l[1] = fix8(lg); q->l[2] = fix8(lb);
                q->s[0] = fix8(spec_r); q->s[1] = fix8(spec_g); q->s[2] = fix8(spec_b);
            }
            r->pixels[o+x] = post_px(RGB(tone_at((CR(c)*q->l[0]>>8) + q->s[0]), tone_at((CG(c)*q->l[1]>>8) + q->s[1]), tone_at((CB(c)*q->l[2]>>8) + q->s[2])), fl);
        }
    }
}

static void frame_job(int k) {
    Renderer *r = job_r;
    FOR_ROWS(y, k, 0, r->ph-1) {
        float *d = r->depth + (size_t)y*r->pw;
        memset(d, 0, sizeof(float) * (size_t)r->pw);
    }
    for (int i = 0; i < tri_count; i++) raster(r, &tris[order[i]], k);
    shade_rows(r, k);
}

/* Pos-processamento leve: preserva as cores naturais e evita granulado/vinheta caros. */
static void post_job(int k) {
    Renderer *r = job_r;
    int fl = (int)(r->flash*256.0f);
    FOR_ROWS(y, k, 0, r->ph-1) {
        uint32_t *row = r->pixels + (size_t)y*r->pw;
        for (int x = 0; x < r->pw; x++) {
            uint32_t c = row[x];
            int cr = (int)CR(c), cg = (int)CG(c), cb = (int)CB(c);
            /* subtle warm film response; no monochrome conversion or animated grain */
            cr = cr + ((cr-96)*8 >> 8);
            cg = cg + ((cg-96)*4 >> 8);
            cb = cb + ((cb-96)*2 >> 8);
            if (fl) { cr += (255-cr)*fl >> 8; cg += (235-cg)*fl >> 8; cb += (190-cb)*fl >> 8; }
            row[x] = RGB(cr<0?0:cr>255?255:cr, cg<0?0:cg>255?255:cg, cb<0?0:cb>255?255:cb);
        }
    }
}

void renderer_flush(Renderer *r) {
    if (!r || !r->pixels || !pending) return;
    pending = false;
    job_r = r;
    for (int i = 0; i < r->light_count; i++) {
        lcam[i] = to_camera(r, r->lights[i].pos);
        if (r->lights[i].spot) lcam_dir[i] = rotate(r->lights[i].direction);
    }
    for (int i = 0; i < nocc; i++) occ[i] = to_camera(r, occ[i]);
    sort_tris();
    renderer_parallel(frame_job);
    /* pos-processamento ja aplicado em shade_rows (fusao) */
    tri_count = 0;
}

/* ---- 2D (coordenadas 320x200) ---- */
void renderer_blend(Renderer *r, int x, int y, int w, int h, uint32_t color, int alpha) {
    if (!r || !r->pixels || w <= 0 || h <= 0) return;
    renderer_flush(r);
    int x1 = x+w > r->width ? r->width : x+w, y1 = y+h > r->height ? r->height : y+h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    for (int yy = y*r->ss; yy < y1*r->ss; yy++) {
        uint32_t *row = r->pixels + (size_t)yy*r->pw;
        for (int xx = x*r->ss; xx < x1*r->ss; xx++) {
            if (alpha >= 256) { row[xx] = color; continue; }
            uint32_t c = row[xx];
            row[xx] = RGB((CR(c)*(256-alpha) + CR(color)*alpha)>>8, (CG(c)*(256-alpha) + CG(color)*alpha)>>8, (CB(c)*(256-alpha) + CB(color)*alpha)>>8);
        }
    }
}
void renderer_rect(Renderer *r, int x, int y, int w, int h, uint32_t color) { renderer_blend(r, x, y, w, h, color, 256); }

bool renderer_write_ppm(const Renderer *r, const char *path) {
    if (!r || !r->pixels || !path) return false;
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    fprintf(f, "P6\n%d %d\n255\n", r->pw, r->ph);
    for (size_t i = 0, n = (size_t)r->pw*r->ph; i < n; i++) {
        unsigned char c[3] = { (unsigned char)CR(r->pixels[i]), (unsigned char)CG(r->pixels[i]), (unsigned char)CB(r->pixels[i]) };
        if (fwrite(c, 1, 3, f) != 3) { fclose(f); return false; }
    }
    return fclose(f) == 0;
}
