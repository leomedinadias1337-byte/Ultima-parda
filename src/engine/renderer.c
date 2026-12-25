/* Rasterizador por software com iluminacao adiada (por pixel), bloom e ACES. */
#include "engine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RGB(r,g,b) (((uint32_t)(r)<<16) | ((uint32_t)(g)<<8) | (uint32_t)(b))
#define CR(c) (((c)>>16)&255u)
#define CG(c) (((c)>>8)&255u)
#define CB(c) ((c)&255u)
#define SKY_Z 1.0e9f
#define NEAR_Z 0.18f
#define MAX_TRIS 24000
#define LUT_SIZE 1024

typedef struct { float x[3], y[3], iz[3]; Vec3 n[3]; int minx, maxx, miny, maxy, mat; uint32_t color; } ScreenTri;
typedef struct { Vec3 p, n; } Vert;
static ScreenTri tris[MAX_TRIS];
static int tri_count;
static Renderer *job_r;
static bool pending;
static float cy_, sy_, cp_, sp_;
static unsigned char tone[LUT_SIZE];
static Vec3 lcam[MAX_LIGHTS], occ[32];
static float occr[32];
static int nocc;
void renderer_occluder(Renderer *r, Vec3 p, float radius) { (void)r; if (nocc < 32) { occ[nocc] = p; occr[nocc++] = radius*radius; } }

static void run_serial(RenderJob job) { for (int k = 0; k < RENDER_STRIPES; k++) job(k); }
void (*renderer_parallel)(RenderJob job) = run_serial;
#define OWNS(y,k) ((((y)>>3) % RENDER_STRIPES) == (k))

bool renderer_init(Renderer *r, int width, int height) {
    if (!r || width < 64 || height < 48 || width > 640 || height > 400) return false;
    memset(r, 0, sizeof(*r));
    r->width = width; r->height = height; r->ss = RENDER_SS;
    r->pw = width * RENDER_SS; r->ph = height * RENDER_SS;
    size_t n = (size_t)r->pw * (size_t)r->ph;
    r->pixels = calloc(n, sizeof(uint32_t));
    r->depth = malloc(n * sizeof(float));
    r->normals = malloc(n * sizeof(uint32_t));
    r->bloom = malloc(n / 16 * sizeof(uint32_t) + 64);
    r->bloom_tmp = malloc(n / 16 * sizeof(uint32_t) + 64);
    if (!r->pixels || !r->depth || !r->normals || !r->bloom || !r->bloom_tmp) { renderer_destroy(r); return false; }
    for (int i = 0; i < LUT_SIZE; i++) {
        float v = (float)i / 256.0f;
        float a = v * (2.51f * v + 0.03f) / (v * (2.43f * v + 0.59f) + 0.14f);
        tone[i] = (unsigned char)(255.0f * sg_clampf(a, 0.0f, 1.0f));
    }
    return true;
}

void renderer_destroy(Renderer *r) {
    if (!r) return;
    free(r->pixels); free(r->depth); free(r->normals); free(r->bloom); free(r->bloom_tmp);
    memset(r, 0, sizeof(*r));
    tri_count = 0; pending = false;
}

void renderer_set_scale(Renderer *r, int ss) {
    if (ss < 1 || ss > RENDER_SS) return;
    r->ss = ss; r->pw = r->width * ss; r->ph = r->height * ss;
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
    tri_count = 0; nocc = 0; pending = true;
}

void renderer_light(Renderer *r, Vec3 pos, float cr, float cg, float cb, float falloff) {
    if (r->light_count >= MAX_LIGHTS) return;
    Light l = { pos, cr, cg, cb, falloff };
    r->lights[r->light_count++] = l;
}

void renderer_shadow(Renderer *r, float x, float z, float rx, float rz, float strength) {
    if (r->shadow_count >= MAX_SHADOWS) return;
    Shadow s = { x, z, rx, rz, strength };
    r->shadows[r->shadow_count++] = s;
}

/* ---- geometria ---- */
static void push(Renderer *r, const Vert *a, const Vert *b, const Vert *c, uint32_t color) {
    if (tri_count >= MAX_TRIS) return;
    ScreenTri *t = &tris[tri_count];
    const Vert *v[3] = { a, b, c };
    const float focal = (float)r->ph * 0.82f;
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
    for (int i = 0; i < 6; i++) renderer_quad(r, p[f[i][0]], p[f[i][1]], p[f[i][2]], p[f[i][3]], color);
}

/* cilindro/cone entre dois pontos quaisquer, com normais suaves e tampas */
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
    Vec3 n0 = u;
    for (int i = 1; i <= sides; i++) {
        float ang = (float)i * 2.0f * PI_F / (float)sides, c = cosf(ang), s = sinf(ang);
        Vec3 n1 = sg_v3(u.x*c+v.x*s, u.y*c+v.y*s, u.z*c+v.z*s);
        Vec3 a0 = sg_v3(a.x+n0.x*ra, a.y+n0.y*ra, a.z+n0.z*ra), a1 = sg_v3(a.x+n1.x*ra, a.y+n1.y*ra, a.z+n1.z*ra);
        Vec3 b0 = sg_v3(b.x+n0.x*rb, b.y+n0.y*rb, b.z+n0.z*rb), b1 = sg_v3(b.x+n1.x*rb, b.y+n1.y*rb, b.z+n1.z*rb);
        Vec3 p1[3] = {a0,b0,b1}, q1[3] = {n0,n0,n1}, p2[3] = {a0,b1,a1}, q2[3] = {n0,n1,n1};
        renderer_triangle_n(r, p1, q1, color);
        renderer_triangle_n(r, p2, q2, color);
        renderer_triangle(r, b, b0, b1, color);
        renderer_triangle(r, a, a1, a0, color);
        n0 = n1;
    }
}

void renderer_ellipsoid(Renderer *r, Vec3 c, Vec3 rad, uint32_t color) {
    bool tiny = rad.x < 0.1f && rad.y < 0.1f && rad.z < 0.1f;
    const int ST = tiny ? 5 : 9, SL = tiny ? 8 : 16;
    for (int i = 0; i < ST; i++) for (int j = 0; j < SL; j++) {
        Vec3 p[4], n[4];
        for (int k = 0; k < 4; k++) {
            float th = PI_F * (float)(i + (k>>1)) / ST;
            float ph = 2.0f * PI_F * (float)(j + (k==1||k==2)) / SL;
            Vec3 u = sg_v3(sinf(th)*cosf(ph), cosf(th), sinf(th)*sinf(ph));
            p[k] = sg_v3(c.x+u.x*rad.x, c.y+u.y*rad.y, c.z+u.z*rad.z);
            Vec3 m = sg_v3(u.x/rad.x, u.y/rad.y, u.z/rad.z);
            float l = sqrtf(m.x*m.x + m.y*m.y + m.z*m.z);
            n[k] = sg_v3(m.x/l, m.y/l, m.z/l);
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
    float d0 = (cy-by)*inv, d1 = (ay-cy)*inv;
    bool flat = t->n[0].x==t->n[1].x && t->n[0].y==t->n[1].y && t->n[1].x==t->n[2].x && t->n[1].y==t->n[2].y;
    uint32_t fn = pack_n(t->n[0].x, t->n[0].y, t->n[0].z, t->mat);
    for (int y = t->miny; y <= t->maxy; y++) {
        if (!OWNS(y,k)) continue;
        float px = (float)t->minx + 0.5f, py = (float)y + 0.5f;
        float w0 = ((px-bx)*(cy-by) - (py-by)*(cx-bx))*inv;
        float w1 = ((px-cx)*(ay-cy) - (py-cy)*(ax-cx))*inv;
        size_t o = (size_t)y * r->pw;
        bool hit = false;
        for (int x = t->minx; x <= t->maxx; x++, w0 += d0, w1 += d1) {
            float w2 = 1.0f - w0 - w1;
            if (w0 < -0.0001f || w1 < -0.0001f || w2 < -0.0001f) { if (hit) break; continue; }
            hit = true;
            float z = 1.0f / (w0*t->iz[0] + w1*t->iz[1] + w2*t->iz[2]);
            if (z >= r->depth[o+x]) continue;
            r->depth[o+x] = z;
            r->pixels[o+x] = t->color;
            r->normals[o+x] = flat ? fn : pack_n(w0*t->n[0].x + w1*t->n[1].x + w2*t->n[2].x,
                                                 w0*t->n[0].y + w1*t->n[1].y + w2*t->n[2].y,
                                                 w0*t->n[0].z + w1*t->n[1].z + w2*t->n[2].z, t->mat);
        }
    }
}

static inline int tmap(float v) { int i = (int)(v*256.0f); return tone[i < 0 ? 0 : i >= LUT_SIZE ? LUT_SIZE-1 : i]; }

static void shade_rows(Renderer *r, int k) {
    const float focal = (float)r->ph*0.82f, ifo = 1.0f/focal;
    const float hx = r->pw*0.5f, hy = r->ph*0.52f;
    for (int y = 0; y < r->ph; y++) {
        if (!OWNS(y,k)) continue;
        size_t o = (size_t)y*r->pw;
        float rt = 1.0f, rtz = -1.0f;
        for (int x = 0; x < r->pw; x++) {
            float z = r->depth[o+x];
            if (z >= SKY_Z) { r->pixels[o+x] = RGB(3,3,3); r->normals[o+x] = 0; continue; }
            uint32_t c = r->pixels[o+x], pn = r->normals[o+x];
            int mat = (int)(pn >> 24) & 3;
            float ar = CR(c)*(1.0f/255.0f), ag = CG(c)*(1.0f/255.0f), ab = CB(c)*(1.0f/255.0f);
            float or_, og, ob;
            if (mat == MAT_GLOW) { or_ = ar*2.2f; og = ag*2.2f; ob = ab*2.2f; }
            else {
                float X = ((float)x+0.5f-hx)*z*ifo, Y = (hy-(float)y-0.5f)*z*ifo;
                float nx = ((int)(pn&255)-128)*(1.0f/127.0f), ny = ((int)((pn>>8)&255)-128)*(1.0f/127.0f), nz = ((int)((pn>>16)&255)-128)*(1.0f/127.0f);
                float lr = 0.075f, lg = 0.08f, lb = 0.095f, spec_r = 0, spec_g = 0, spec_b = 0;
                for (int i = 0; i < r->light_count; i++) {
                    const Light *l = &r->lights[i];
                    float dx = lcam[i].x-X, dy = lcam[i].y-Y, dz = lcam[i].z-z;
                    float d2 = dx*dx + dy*dy + dz*dz + 1e-4f, id = 1.0f/sqrtf(d2);
                    float nd = (nx*dx + ny*dy + nz*dz)*id;
                    if (nd <= 0) continue;
                    float att = 1.0f/(1.0f + l->falloff*d2);
                    /* ray tracing: raio de sombra do pixel ate a lampada */
                    if (i == 0 && (!(x & 1) || fabsf(z - rtz) > 0.05f)) { rt = 1.0f; rtz = z; for (int j = 0; j < nocc; j++) {
                        float ox = occ[j].x-X, oy = occ[j].y-Y, oz = occ[j].z-z, R2 = occr[j];
                        float tr = (ox*dx + oy*dy + oz*dz)*id*id;
                        if (tr <= 0.02f || tr >= 0.95f || ox*ox+oy*oy+oz*oz < R2*1.6f) continue;
                        float qx = ox-dx*tr, qy = oy-dy*tr, qz = oz-dz*tr, q = (qx*qx+qy*qy+qz*qz)/R2;
                        if (q < 1.6f) rt *= 0.25f + 0.75f*sg_clampf((q-0.4f)*0.833f, 0, 1);
                    } }
                    if (i == 0) att *= rt;
                    float e = nd*att;
                    lr += l->r*e; lg += l->g*e; lb += l->b*e;
                    if (mat == MAT_METAL) {
                        float iv = 1.0f/sqrtf(X*X + Y*Y + z*z);
                        float Hx = dx*id - X*iv, Hy = dy*id - Y*iv, Hz = dz*id - z*iv;
                        float s = (nx*Hx + ny*Hy + nz*Hz)/sqrtf(Hx*Hx + Hy*Hy + Hz*Hz + 1e-6f);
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
                        float u = (wx-s->x)/s->rx, v = (wz-s->z)/s->rz, q = u*u + v*v;
                        if (q < 1.0f) occ *= 1.0f - s->strength*(1.0f-q);
                    }
                    lr*=occ; lg*=occ; lb*=occ; spec_r*=occ; spec_g*=occ; spec_b*=occ;
                }
                or_ = ar*lr + spec_r; og = ag*lg + spec_g; ob = ab*lb + spec_b;
            }
            r->pixels[o+x] = RGB(tmap(or_), tmap(og), tmap(ob));
        }
    }
}

static void frame_job(int k) {
    Renderer *r = job_r;
    for (int y = 0; y < r->ph; y++) {
        if (!OWNS(y,k)) continue;
        float *d = r->depth + (size_t)y*r->pw;
        for (int x = 0; x < r->pw; x++) d[x] = SKY_Z;
    }
    for (int i = 0; i < tri_count; i++) raster(r, &tris[i], k);
    shade_rows(r, k);
}

/* bloom (1/4 da resolucao), vinheta, granulado e efeitos de tela */
static void post_job(int k) {
    Renderer *r = job_r;
    int bw = r->pw/4;
    int dmg = (int)(r->damage*256), fl = (int)(r->flash*256);
    for (int y = 0; y < r->ph; y++) {
        if (!OWNS(y,k)) continue;
        uint32_t *row = r->pixels + (size_t)y*r->pw;
        const uint32_t *b = r->bloom + (size_t)(y/4 < r->ph/4 ? y/4 : r->ph/4-1)*bw;
        float vy = ((float)y/r->ph - 0.5f);
        for (int x = 0; x < r->pw; x++) {
            float vx = ((float)x/r->pw - 0.5f);
            float q = vx*vx + vy*vy;
            int v = (int)(256.0f*(1.0f - q*q*1.5f - q*0.35f));
            uint32_t c = row[x], g = b[x/4 < bw ? x/4 : bw-1];
            unsigned int h = ((unsigned)x*1973u + (unsigned)y*9277u + r->frame*26699u);
            int n = (int)(((h ^ (h>>7))*0x45d9f3bu)>>13 & 7) - 3;
            int cr = (((int)CR(c) + (int)CR(g))*v >> 8) + n;
            int cg = (((int)CG(c) + (int)CG(g))*v >> 8) + n;
            int cb = (((int)CB(c) + (int)CB(g))*v >> 8) + n;
            /* Grade hospitalar: dessaturacao moderada, mantendo o verde-azulado. */
            int lum = (cr*77 + cg*150 + cb*29) >> 8;
            cr = (cr*176 + lum*80) >> 8;
            cg = (cg*190 + lum*66) >> 8;
            cb = (cb*180 + lum*76) >> 8;
            cr = (cr*94) >> 7; cg = (cg*96) >> 7; cb = (cb*94) >> 7;
            { int s = r->ss, w = 2*s - 1;
#define SEL(X,Y) ((X) >= 0 && (Y) >= 0 && (X) < r->pw && (Y) < r->ph && (r->normals[(size_t)(Y)*r->pw+(X)] >> 26 & 1))
              if (!SEL(x,y)) {
                  if (SEL(x-w,y) || SEL(x+w,y) || SEL(x,y-w) || SEL(x,y+w)) cr = cg = cb = 245;
                  else if (SEL(x-2*w,y-2*w)) { cr /= 4; cg /= 4; cb /= 4; }
              } }
            if (dmg) { int e = (int)(q*2.0f*dmg); if (e > 256) e = 256; cr += (200-cr)*e >> 8; cg -= cg*e >> 8; cb -= cb*e >> 8; }
            if (fl) { cr += (255-cr)*fl >> 8; cg += (235-cg)*fl >> 8; cb += (190-cb)*fl >> 8; }
            row[x] = RGB(cr<0?0:cr>255?255:cr, cg<0?0:cg>255?255:cg, cb<0?0:cb>255?255:cb);
        }
    }
}

static void blur(uint32_t *dst, const uint32_t *src, int w, int h, int sx, int sy) {
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        unsigned int cr = 0, cg = 0, cb = 0;
        for (int i = -3; i <= 3; i++) {
            int xx = x + i*sx, yy = y + i*sy;
            if (xx < 0 || yy < 0 || xx >= w || yy >= h) continue;
            uint32_t c = src[(size_t)yy*w+xx]; unsigned int wt = 4u - (unsigned)abs(i);
            cr += CR(c)*wt; cg += CG(c)*wt; cb += CB(c)*wt;
        }
        dst[(size_t)y*w+x] = RGB(cr>>4, cg>>4, cb>>4);
    }
}

void renderer_flush(Renderer *r) {
    if (!r || !r->pixels || !pending) return;
    pending = false;
    job_r = r;
    for (int i = 0; i < r->light_count; i++) lcam[i] = to_camera(r, r->lights[i].pos);
    for (int i = 0; i < nocc; i++) occ[i] = to_camera(r, occ[i]);
    renderer_parallel(frame_job);
    int bw = r->pw/4, bh = r->ph/4;
    for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
        uint32_t c = r->pixels[(size_t)(y*4+1)*r->pw + x*4+1];
        int cr = (int)CR(c)-170, cg = (int)CG(c)-170, cb = (int)CB(c)-170;
        r->bloom[(size_t)y*bw+x] = RGB(cr>0?cr*2:0, cg>0?cg*2:0, cb>0?cb*2:0);
    }
    blur(r->bloom_tmp, r->bloom, bw, bh, 1, 0);
    blur(r->bloom, r->bloom_tmp, bw, bh, 0, 1);
    renderer_parallel(post_job);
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
