#include <math.h>
#include <stdint.h>
#include <string.h>
#include "cabin.h"

/* Caixas: transcritas de js/game.js (posição central + tamanho -> extremos). */
typedef struct { float x0, x1, y0, y1, z0, z1; uint32_t c; int obj; } Box;

static const Box BOXES[] = {
    /* chão e teto (y = 0 e 2.6) */
    {-2.0f, 2.0f, -0.02f, 0.0f, -2.5f, 2.5f, 0x2a1d12, OBJ_NONE},
    {-2.0f, 2.0f, 2.6f, 2.62f, -2.5f, 2.5f, 0x0a0a0c, OBJ_NONE},
    /* paredes */
    {-2.0f, 2.0f, 0.0f, 2.6f, -2.6f, -2.5f, 0x14130f, OBJ_NONE},   /* fundo */
    {-2.1f, -2.0f, 0.0f, 2.6f, -2.5f, 2.5f, 0x14130f, OBJ_NONE},   /* esquerda */
    { 2.0f,  2.1f, 0.0f, 2.6f, -2.5f, 2.5f, 0x14130f, OBJ_NONE},   /* direita */
    {-2.0f, -0.45f, 0.0f, 2.6f, 2.5f, 2.6f, 0x14130f, OBJ_NONE},   /* frente, esq. */
    { 0.45f, 2.0f, 0.0f, 2.6f, 2.5f, 2.6f, 0x14130f, OBJ_NONE},    /* frente, dir. */
    {-0.45f, 0.45f, 1.9f, 2.6f, 2.5f, 2.6f, 0x14130f, OBJ_NONE},   /* verga */
    /* porta (na abertura da frente) */
    {-0.45f, 0.45f, 0.0f, 2.0f, 2.44f, 2.5f, 0x3b2516, OBJ_DOOR},
    /* quadro na parede esquerda e mural na direita */
    {-1.96f, -1.94f, 1.0f, 2.0f, -1.35f, -0.25f, 0x31507a, OBJ_NONE},
    { 1.94f,  1.96f, 1.05f, 1.95f, -0.2f, 1.0f, 0xd8d2c0, OBJ_MURAL},
    /* interruptor */
    {-1.99f, -1.95f, 1.14f, 1.26f, 1.86f, 1.94f, 0x888888, OBJ_SWITCH},
    /* mesa, rádio, cartilha, caixa, armário */
    {-0.6f, 0.6f, 0.0f, 0.8f, -1.55f, -0.85f, 0x3a2a1c, OBJ_NONE},
    {-0.2f, 0.2f, 0.8f, 1.02f, -1.31f, -1.09f, 0x1a1410, OBJ_RADIO},
    {-0.425f, -0.175f, 0.8f, 0.82f, -1.09f, -0.91f, 0xb8ab86, OBJ_CARD},
    { 0.175f, 0.625f, 0.0f, 0.5f, -0.325f, 0.125f, 0x2a1d12, OBJ_NONE},
    { 1.45f, 1.95f, 0.0f, 1.7f, -2.3f, -1.3f, 0x2a1d12, OBJ_CABINET},
    /* marcas no chão (sem colisão) */
    {-0.5f, 0.7f, 0.0f, 0.02f, 0.99f, 1.01f, 0x050505, OBJ_NONE},
    {-0.85f, 0.05f, 0.0f, 0.02f, 1.59f, 1.61f, 0x050505, OBJ_NONE},
    { 0.25f, 0.95f, 0.0f, 0.02f, -0.21f, -0.19f, 0x050505, OBJ_NONE},
    /* cartas (ficam invisíveis até chegarem por baixo da porta) */
    {-0.36f, -0.14f, 0.01f, 0.02f, 2.025f, 2.175f, 0xe6dfc8, OBJ_LETTER0},
    { 0.09f,  0.31f, 0.01f, 0.02f, 2.025f, 2.175f, 0xe6dfc8, OBJ_LETTER1},
};
#define NBOX ((int)(sizeof(BOXES) / sizeof(BOXES[0])))
#define MAXSCENE (NBOX + 3)   /* + abajur: sombra, lâmpada, cabo */

/* Colisão: paredes internas e móveis (x0, x1, z0, z1), raio 0.2. */
static const float SOLIDS[3][4] = {
    {-0.6f, 0.6f, -1.55f, -0.85f},
    {0.175f, 0.625f, -0.325f, 0.125f},
    {1.45f, 1.95f, -2.3f, -1.3f},
};

int cabin_blocked(float x, float z) {
    const float r = 0.2f;
    if (x - r < -1.9f || x + r > 1.9f || z - r < -2.4f || z + r > 2.4f) return 1;
    for (int i = 0; i < 3; i++) {
        const float* b = SOLIDS[i];
        if (x + r > b[0] && x - r < b[1] && z + r > b[2] && z - r < b[3]) return 1;
    }
    return 0;
}

void cabin_move(float* px, float* pz, float dx, float dz) {
    if (!cabin_blocked(*px + dx, *pz)) *px += dx;
    if (!cabin_blocked(*px, *pz + dz)) *pz += dz;
}

typedef struct { float x, y, z; } V3;

/* Interseção raio x caixa (slab). Retorna 1 e t > 0, e a normal de entrada. */
static int hit_box(const Box* b, V3 o, V3 d, float* tout, V3* nout) {
    float lo[3] = {b->x0, b->y0, b->z0}, hi[3] = {b->x1, b->y1, b->z1};
    float oo[3] = {o.x, o.y, o.z}, dd[3] = {d.x, d.y, d.z};
    float tmin = -1e30f, tmax = 1e30f;
    int ax = -1;
    for (int a = 0; a < 3; a++) {
        if (fabsf(dd[a]) < 1e-8f) {
            if (oo[a] < lo[a] || oo[a] > hi[a]) return 0;
            continue;
        }
        float inv = 1.0f / dd[a];
        float t1 = (lo[a] - oo[a]) * inv, t2 = (hi[a] - oo[a]) * inv;
        float tn = t1 < t2 ? t1 : t2, tf = t1 < t2 ? t2 : t1;
        if (tn > tmin) { tmin = tn; ax = a; }
        if (tf < tmax) tmax = tf;
        if (tmin > tmax) return 0;
    }
    if (ax < 0 || tmin <= 0.0005f) return 0;
    *tout = tmin;
    float n[3] = {0, 0, 0};
    n[ax] = dd[ax] > 0 ? -1.0f : 1.0f;
    nout->x = n[0]; nout->y = n[1]; nout->z = n[2];
    return 1;
}

/* Converte direção da câmera (antes de yaw/pitch) para o mundo.
   Ordem YXZ do three.js: primeiro X (pitch), depois Y (yaw). */
static V3 to_world(float dx, float dy, float dz, float cp, float sp, float cy, float sy) {
    float y1 = dy * cp - dz * sp, z1 = dy * sp + dz * cp, x1 = dx;
    V3 r = {x1 * cy + z1 * sy, y1, -x1 * sy + z1 * cy};
    return r;
}

/* Cena = caixas fixas + abajur (balança com lampAngle). Pivô no teto (0, 2.6, -0.6). */
static int build_scene(const CabinView* v, Box* out, V3* bulb) {
    int n = NBOX;
    memcpy(out, BOXES, sizeof(BOXES));
    const float L = 0.42f, a = v->lampAngle;
    const float cx = L * sinf(a), cy = 2.6f - L * cosf(a), cz = -0.6f;
    Box shade = {cx - 0.16f, cx + 0.16f, cy - 0.10f, cy + 0.10f, cz - 0.16f, cz + 0.16f, 0x2a2a2a, OBJ_NONE};
    Box lamp  = {cx - 0.05f, cx + 0.05f, cy - 0.14f, cy - 0.04f, cz - 0.05f, cz + 0.05f, 0xffd9a0, OBJ_BULB};
    Box cable = {cx * 0.5f - 0.005f, cx * 0.5f + 0.005f, cy + 0.10f, 2.6f,
                 cz - 0.005f, cz + 0.005f, 0x000000, OBJ_NONE};
    out[n++] = shade;
    out[n++] = lamp;
    out[n++] = cable;
    bulb->x = cx; bulb->y = cy - 0.09f; bulb->z = cz;
    return n;
}

static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

static int on_edge(const Box* b, V3 n, V3 p) {
    const float e = 0.012f;
    float q[3] = {p.x, p.y, p.z}, lo[3] = {b->x0, b->y0, b->z0}, hi[3] = {b->x1, b->y1, b->z1};
    float nn[3] = {n.x, n.y, n.z};
    for (int a = 0; a < 3; a++) {
        if (fabsf(nn[a]) > 0.5f) continue;   /* eixo da normal: a face */
        if (fabsf(q[a] - lo[a]) < e || fabsf(q[a] - hi[a]) < e) return 1;
    }
    return 0;
}

#define BG 0x020203u
#define TAN_HALF 0.70020754f   /* tan(35°): fov vertical de 70° do original */

void cabin_render(uint32_t* fb, int w, int h, const CabinView* v) {
    static Box scene[MAXSCENE];
    V3 bulb;
    int n = build_scene(v, scene, &bulb);
    float cp = cosf(v->pitch), sp = sinf(v->pitch), cy = cosf(v->yaw), sy = sinf(v->yaw);
    V3 o = {v->px, 1.6f, v->pz};
    /* luz da lua: direção para (-4, 3, -1) a partir do alvo (0, 0, -0.8) */
    float lx = -4.0f, ly = 3.0f, lz = -0.2f, ll = sqrtf(lx * lx + ly * ly + lz * lz);
    lx /= ll; ly /= ll; lz /= ll;
    float aspect = (float)w / (float)h;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float u = ((x + 0.5f) / w) * 2.0f - 1.0f;
            float vv = 1.0f - ((y + 0.5f) / h) * 2.0f;
            float dx = u * TAN_HALF * aspect, dy = vv * TAN_HALF, dz = -1.0f;
            float dl = sqrtf(dx * dx + dy * dy + dz * dz);
            V3 d = to_world(dx / dl, dy / dl, dz / dl, cp, sp, cy, sy);

            float best = 1e30f; int bi = -1; V3 bn = {0, 0, 0};
            for (int i = 0; i < n; i++) {
                const Box* b = &scene[i];
                if ((b->obj == OBJ_LETTER0 || b->obj == OBJ_LETTER1) &&
                    !((v->mask >> b->obj) & 1u)) continue;
                float t; V3 nn;
                if (hit_box(b, o, d, &t, &nn) && t < best) { best = t; bi = i; bn = nn; }
            }
            uint32_t col = BG;
            if (bi >= 0) {
                const Box* b = &scene[bi];
                V3 p = {o.x + d.x * best, o.y + d.y * best, o.z + d.z * best};
                float r = ((b->c >> 16) & 255) / 255.0f, g = ((b->c >> 8) & 255) / 255.0f,
                      bl = (b->c & 255) / 255.0f;
                if (b->obj == v->hov && v->hov >= 0 && on_edge(b, bn, p)) {
                    col = 0xffffffu;
                } else if (b->obj == OBJ_BULB && v->lampOn) {
                    col = 0xffd9a0u;
                } else {
                    float ndlm = bn.x * lx + bn.y * ly + bn.z * lz;
                    if (ndlm < 0) ndlm = 0;
                    float k = 0.10f + 0.25f * ndlm;         /* ambiente + lua */
                    float R = r * k, G = g * k, B = bl * k;
                    if (v->lampOn) {
                        float dvx = bulb.x - p.x, dvy = bulb.y - p.y, dvz = bulb.z - p.z;
                        float dd = sqrtf(dvx * dvx + dvy * dvy + dvz * dvz);
                        if (dd < 7.0f) {
                            float ndb = (bn.x * dvx + bn.y * dvy + bn.z * dvz) / (dd > 1e-6f ? dd : 1e-6f);
                            if (ndb < 0) ndb = 0;
                            float att = (1.0f - dd / 7.0f) * (1.0f - dd / 7.0f);
                            float kb = 1.2f * v->flick * ndb * att;
                            R += r * kb;
                            G += g * kb * 0.69f;
                            B += bl * kb * 0.38f;
                        }
                    }
                    float f = clampf((best - 3.0f) / 6.0f, 0.0f, 1.0f);   /* névoa 3..9 */
                    float br = 2.0f / 255.0f, bg2 = 2.0f / 255.0f, bb = 3.0f / 255.0f;
                    R = R * (1 - f) + br * f; G = G * (1 - f) + bg2 * f; B = B * (1 - f) + bb * f;
                    uint32_t ri = (uint32_t)(clampf(R, 0, 1) * 255.0f + 0.5f);
                    uint32_t gi = (uint32_t)(clampf(G, 0, 1) * 255.0f + 0.5f);
                    uint32_t bi2 = (uint32_t)(clampf(B, 0, 1) * 255.0f + 0.5f);
                    col = (ri << 16) | (gi << 8) | bi2;
                }
            }
            fb[y * w + x] = col;
        }
    }
    if (v->crosshair) {
        int cx = w / 2, cyy = h / 2, rad = v->hov >= 0 ? 3 : 2;
        for (int y = cyy - rad; y <= cyy + rad; y++)
            for (int x = cx - rad; x <= cx + rad; x++) {
                if (x < 0 || y < 0 || x >= w || y >= h) continue;
                uint32_t p = fb[y * w + x];
                float a = v->hov >= 0 ? 1.0f : 0.55f;
                uint32_t pr = (p >> 16) & 255, pg = (p >> 8) & 255, pb = p & 255;
                pr = (uint32_t)(pr * (1 - a) + 255 * a);
                pg = (uint32_t)(pg * (1 - a) + 255 * a);
                pb = (uint32_t)(pb * (1 - a) + 255 * a);
                fb[y * w + x] = (pr << 16) | (pg << 8) | pb;
            }
    }
}

int cabin_pick(const CabinView* v, uint32_t mask) {
    static Box scene[MAXSCENE];
    V3 bulb;
    int n = build_scene(v, scene, &bulb);
    float cp = cosf(v->pitch), sp = sinf(v->pitch), cy = cosf(v->yaw), sy = sinf(v->yaw);
    V3 o = {v->px, 1.6f, v->pz};
    V3 d = to_world(0.0f, 0.0f, -1.0f, cp, sp, cy, sy);
    float best = 2.4f; int bobj = OBJ_NONE;
    for (int i = 0; i < n; i++) {
        const Box* b = &scene[i];
        if (b->obj < 0 || !((mask >> b->obj) & 1u)) continue;
        float t; V3 nn;
        if (hit_box(b, o, d, &t, &nn) && t < best) { best = t; bobj = b->obj; }
    }
    return bobj;
}
