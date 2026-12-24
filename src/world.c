#include "world.h"
#include <string.h>

#define GROUND_CELL 2.0f
#define GROUND_CELLS 16          /* raio em celulas ao redor da camera */
#define ROAD_HALF 1.25f

/* Posicoes fixas de elementos do cenario. */
#define TRUCK_X 4.5f
#define TRUCK_Z 9.2f
#define GENERATOR_X (-2.6f)
#define GENERATOR_Z 3.4f

/* Estrada: polilinha da cabana ate o caminhao (plano XZ). */
static const float ROAD_PTS[4][2] = { {7.5f, 17.0f}, {4.5f, 12.0f}, {4.5f, 6.0f}, {0.0f, 3.2f} };

static const uint32_t C_MOSS = 0x3E4A30;   /* musgo */
static const uint32_t C_DIRT = 0x4E4030;   /* terra */
static const uint32_t C_ROAD = 0x5C4E38;   /* estrada de terra */
static const uint32_t C_NEEDLE = 0x3A2E20; /* agulhas secas */
static const uint32_t C_BARK = 0x3C2A1C;
static const uint32_t C_PINE_A = 0x1F3A22;
static const uint32_t C_PINE_B = 0x274A2A;
static const uint32_t C_WALL = 0x6E4E33;
static const uint32_t C_WALL_DARK = 0x5A3E28;
static const uint32_t C_FLOOR = 0x5E4431;
static const uint32_t C_ROOF = 0x3B2A1E;
static const uint32_t C_METAL = 0x4D5256;
static const uint32_t C_RUST = 0x5E3B25;
static const uint32_t C_PAINT = 0x7A2E24;
static const uint32_t C_FURN = 0x6A4A30;
static const uint32_t C_BED = 0x5C5A4E;

/* Terreno: ruido em duas escalas, com plataformas planas nas construcoes. */
static float raw_height(float x, float z) {
    return 3.2f * (value_noise(x * 0.035f, z * 0.035f, 11u) - 0.5f)
         + 1.1f * (value_noise(x * 0.13f, z * 0.13f, 29u) - 0.5f)
         + 0.3f * (value_noise(x * 0.5f, z * 0.5f, 53u) - 0.5f);
}

static float flat_blend(float x, float z, float ax, float az, float r, float h, float base) {
    float dx = x - ax, dz = z - az;
    float d = sqrtf(dx * dx + dz * dz);
    return lerpf(base, h, smoothstepf((d - r) / 4.0f));
}

float world_height(float x, float z) {
    float base0 = raw_height(0.0f, 0.0f);
    float h = raw_height(x, z) - base0;
    h = flat_blend(x, z, CABIN_X, CABIN_Z, 7.0f, h, 0.0f);
    float tb = raw_height(TOWER_X, TOWER_Z) - base0;
    h = flat_blend(x, z, TOWER_X, TOWER_Z, 6.5f, h, tb);
    return h;
}

static float seg_dist(float px, float pz, float ax, float az, float bx, float bz) {
    float vx = bx - ax, vz = bz - az;
    float wx = px - ax, wz = pz - az;
    float t = (vx * wx + vz * wz) / (vx * vx + vz * vz + 1e-9f);
    t = clampf(t, 0.0f, 1.0f);
    float dx = px - (ax + vx * t), dz = pz - (az + vz * t);
    return sqrtf(dx * dx + dz * dz);
}

static float road_distance(float x, float z) {
    float best = 1e9f;
    for (int i = 0; i < 3; i++) {
        float d = seg_dist(x, z, ROAD_PTS[i][0], ROAD_PTS[i][1], ROAD_PTS[i + 1][0], ROAD_PTS[i + 1][1]);
        if (d < best) best = d;
    }
    return best;
}

static int add_solid(World *w, V3 mn, V3 mx, uint32_t top, uint32_t side) {
    if (w->n_solids >= SOLID_MAX) return -1;
    Solid *s = &w->solids[w->n_solids];
    s->mn = mn; s->mx = mx; s->top = top; s->side = side;
    return w->n_solids++;
}

static void add_box(World *w, float x0, float y0, float z0, float x1, float y1, float z1, uint32_t side) {
    add_solid(w, v3(x0, y0, z0), v3(x1, y1, z1), color_scale(side, 1.15f), side);
}

static int near_anchor(float x, float z) {
    float dc = sqrtf(x * x + z * z);
    if (dc < 7.5f) return 1;
    if (sqrtf((x - TRUCK_X) * (x - TRUCK_X) + (z - TRUCK_Z) * (z - TRUCK_Z)) < 4.5f) return 1;
    if (sqrtf((x - GENERATOR_X) * (x - GENERATOR_X) + (z - GENERATOR_Z) * (z - GENERATOR_Z)) < 3.0f) return 1;
    if (sqrtf((x - TOWER_X) * (x - TOWER_X) + (z - TOWER_Z) * (z - TOWER_Z)) < 8.0f) return 1;
    if (road_distance(x, z) < 2.8f) return 1;
    return 0;
}

static void build_cabin(World *w) {
    /* paredes: x em [-3.4,3.4], z em [-2.6,2.6], espessura 0.2, altura 2.8 */
    add_box(w, -3.4f, 0.0f, -2.6f, 3.4f, 2.8f, -2.4f, C_WALL);       /* norte */
    add_box(w, 3.2f, 0.0f, -2.6f, 3.4f, 2.8f, 2.6f, C_WALL_DARK);    /* leste */
    add_box(w, -3.4f, 0.0f, -2.6f, -3.2f, 2.8f, 2.6f, C_WALL_DARK);  /* oeste */
    add_box(w, -3.4f, 0.0f, 2.4f, -0.8f, 2.8f, 2.6f, C_WALL);        /* sul, esquerda */
    add_box(w, 0.8f, 0.0f, 2.4f, 3.4f, 2.8f, 2.6f, C_WALL);          /* sul, direita */
    add_box(w, -0.8f, 2.2f, 2.4f, 0.8f, 2.8f, 2.6f, C_WALL_DARK);    /* verga da porta */
    /* porta: painel unico; posicao muda somente em world_set_door */
    w->door_solid = add_solid(w, v3(-0.78f, 0.0f, 2.38f), v3(0.78f, 2.2f, 2.44f), color_scale(C_PAINT, 0.9f), C_ROOF);
    w->door_open = 0;

    /* mobilia interna */
    add_box(w, -3.1f, 0.0f, -2.0f, -1.8f, 0.45f, -0.4f, C_BED);      /* beliche: base */
    add_box(w, -3.1f, 0.45f, -2.0f, -2.9f, 0.7f, -1.2f, C_BED);      /* colchao */
    add_box(w, 0.5f, 0.0f, -1.0f, 1.9f, 0.8f, 0.2f, C_FURN);         /* mesa */
    add_box(w, 0.9f, 0.8f, -0.7f, 1.3f, 1.0f, -0.3f, C_METAL);       /* radio */
    add_box(w, 1.5f, 0.8f, -0.2f, 1.8f, 0.84f, 0.1f, C_PAINT);       /* caderno de registro */
    add_box(w, 0.9f, 0.0f, 0.7f, 1.5f, 0.45f, 1.3f, C_FURN);         /* cadeira: assento */
    add_box(w, 0.9f, 0.45f, 1.2f, 1.5f, 1.0f, 1.3f, C_FURN);         /* cadeira: encosto */
    add_box(w, 2.7f, 0.0f, -1.8f, 3.0f, 2.0f, -0.6f, C_FURN);        /* prateleira */
    add_box(w, 2.75f, 2.0f, -1.45f, 2.95f, 2.2f, -1.0f, C_METAL);    /* lamparina */
    /* solo interno, levemente acima do terreno para evitar z-fighting */
}

static void build_tower(World *w) {
    float x = TOWER_X, z = TOWER_Z;
    /* quatro pernas e escada */
    float lg = 1.45f;
    add_box(w, x - lg - 0.14f, 0.0f, z - lg - 0.14f, x - lg + 0.14f, TOWER_FLOOR_Y, z - lg + 0.14f, C_METAL);
    add_box(w, x + lg - 0.14f, 0.0f, z - lg - 0.14f, x + lg + 0.14f, TOWER_FLOOR_Y, z - lg + 0.14f, C_METAL);
    add_box(w, x - lg - 0.14f, 0.0f, z + lg - 0.14f, x - lg + 0.14f, TOWER_FLOOR_Y, z + lg + 0.14f, C_METAL);
    add_box(w, x + lg - 0.14f, 0.0f, z + lg - 0.14f, x + lg + 0.14f, TOWER_FLOOR_Y, z + lg + 0.14f, C_METAL);
    add_box(w, x - 0.55f, 0.0f, z + 2.3f, x - 0.45f, TOWER_FLOOR_Y, z + 2.4f, C_RUST);  /* escada: trilho A */
    add_box(w, x + 0.45f, 0.0f, z + 2.3f, x + 0.55f, TOWER_FLOOR_Y, z + 2.4f, C_RUST);  /* escada: trilho B */
    /* plataforma */
    add_box(w, x - 1.8f, TOWER_FLOOR_Y, z - 1.8f, x + 1.8f, TOWER_ROOM_Y, z + 1.8f, C_METAL);
    /* sala de observacao: 2.7 m, paredes 2.2 m, abertura ao sul */
    float h0 = TOWER_ROOM_Y, h1 = TOWER_ROOM_Y + 2.2f, o = 1.35f, t = 0.18f;
    add_box(w, x - o, h0, z - o, x + o, h1, z - o + t, C_WALL_DARK);   /* norte */
    add_box(w, x + o - t, h0, z - o, x + o, h1, z + o, C_WALL_DARK);   /* leste */
    add_box(w, x - o, h0, z - o, x - o + t, h1, z + o, C_WALL_DARK);   /* oeste */
    add_box(w, x - o, h0, z + o - t, x - 0.45f, h1, z + o, C_WALL);    /* sul, esquerda */
    add_box(w, x + 0.45f, h0, z + o - t, x + o, h1, z + o, C_WALL);    /* sul, direita */
    /* radio e mesa da torre */
    add_box(w, x - 0.9f, TOWER_ROOM_Y, z - 0.7f, x - 0.3f, TOWER_ROOM_Y + 0.42f, z - 0.2f, C_METAL);
}

static void build_truck(World *w) {
    /* caminhao de servico, orientado no eixo Z */
    add_box(w, TRUCK_X - 1.1f, 0.3f, TRUCK_Z - 1.6f, TRUCK_X + 1.1f, 1.8f, TRUCK_Z + 1.8f, C_PAINT);
    add_box(w, TRUCK_X - 1.0f, 0.3f, TRUCK_Z + 1.8f, TRUCK_X + 1.0f, 1.7f, TRUCK_Z + 3.3f, C_RUST);
}

static void build_extras(World *w, Rng *rng) {
    add_box(w, GENERATOR_X - 0.5f, 0.0f, GENERATOR_Z - 0.4f, GENERATOR_X + 0.5f, 0.85f, GENERATOR_Z + 0.4f, C_METAL);
    for (int i = 0; i < 26; i++) {
        float x = -40.0f + 80.0f * rng_f(rng), z = -28.0f + 56.0f * rng_f(rng);
        if (near_anchor(x, z)) continue;
        float s = 0.35f + 0.5f * rng_f(rng), y = world_height(x, z);
        add_box(w, x - s, y, z - s * 0.8f, x + s, y + s * 0.6f, z + s * 0.8f, 0x555048);
    }
}

static void place_trees(World *w, Rng *rng) {
    w->n_trees = 0;
    for (int i = 0; i < 2600 && w->n_trees < TREE_MAX; i++) {
        float x = -62.0f + 124.0f * rng_f(rng);
        float z = -62.0f + 124.0f * rng_f(rng);
        if (near_anchor(x, z)) continue;
        Tree *t = &w->trees[w->n_trees++];
        t->p = v3(x, world_height(x, z), z);
        t->s = 0.9f + 1.2f * rng_f(rng);
        t->kind = rng_f(rng) < 0.35f;
        t->seed = rng_next(rng);
    }
}

static void place_footprints(World *w) {
    /* sequencia da floresta ate a porta: pegadas alternadas */
    static const float P[][3] = {
        {-9.0f, 11.5f, 0.6f}, {-7.2f, 10.2f, -0.2f}, {-5.6f, 8.9f, 0.8f}, {-4.4f, 7.6f, 0.2f},
        {-3.1f, 6.6f, 0.7f}, {-2.3f, 5.2f, 0.1f}, {-1.4f, 4.4f, 0.8f}, {-0.8f, 3.4f, 0.4f},
        {-0.4f, 2.9f, 0.0f}
    };
    w->n_foot = 0;
    for (int i = 0; i < (int)(sizeof(P) / sizeof(P[0])) && w->n_foot < FOOT_MAX; i++) {
        w->foot[w->n_foot].p = v3(P[i][0], world_height(P[i][0], P[i][1]), P[i][1]);
        w->foot[w->n_foot].yaw = P[i][2];
        w->n_foot++;
    }
}

void world_init(World *w, uint32_t seed) {
    memset(w, 0, sizeof(*w));
    Rng rng = { seed ? seed : 1u };
    build_cabin(w);
    build_tower(w);
    build_truck(w);
    build_extras(w, &rng);
    place_trees(w, &rng);
    place_footprints(w);
}

void world_set_door(World *w, int open) {
    w->door_open = open ? 1 : 0;
    Solid *d = &w->solids[w->door_solid];
    if (open) {
        d->mn = v3(-3.16f, 0.0f, 1.4f);
        d->mx = v3(-3.06f, 2.2f, 2.38f);
    } else {
        d->mn = v3(-0.78f, 0.0f, 2.38f);
        d->mx = v3(0.78f, 2.2f, 2.44f);
    }
}

/* Empurra um circulo (XZ) para fora de um AABB. */
static void push_from_box(V3 *p, V3 mn, V3 mx, float r) {
    float cx = clampf(p->x, mn.x, mx.x), cz = clampf(p->z, mn.z, mx.z);
    float dx = p->x - cx, dz = p->z - cz;
    float d2 = dx * dx + dz * dz;
    if (d2 >= r * r) return;
    if (d2 > 1e-10f) {
        float d = sqrtf(d2), k = (r - d) / d;
        p->x += dx * k; p->z += dz * k;
        return;
    }
    /* centro dentro da caixa: sair pela face mais proxima */
    float ex[2] = { p->x - mn.x, mx.x - p->x };
    float ez[2] = { p->z - mn.z, mx.z - p->z };
    float best = ex[0]; int axis = 0, side = 0;
    for (int i = 1; i < 2; i++) {
        if (ex[i] < best) { best = ex[i]; axis = 0; side = i; }
    }
    if (ez[0] < best) { best = ez[0]; axis = 1; side = 0; }
    if (ez[1] < best) { best = ez[1]; axis = 1; side = 1; }
    if (axis == 0) p->x = side ? mx.x + r : mn.x - r;
    else p->z = side ? mx.z + r : mn.z - r;
}

void world_collide(const World *w, V3 *pos, float feet_y, int check_trees) {
    for (int iter = 0; iter < 3; iter++) {
        for (int i = 0; i < w->n_solids; i++) {
            const Solid *s = &w->solids[i];
            if (feet_y >= s->mx.y - 0.01f) continue;
            if (feet_y + PLAYER_HEIGHT <= s->mn.y) continue;
            push_from_box(pos, s->mn, s->mx, PLAYER_RADIUS);
        }
        if (check_trees) {
            for (int i = 0; i < w->n_trees; i++) {
                const Tree *t = &w->trees[i];
                float rad = 0.22f * t->s + PLAYER_RADIUS;
                float dx = pos->x - t->p.x, dz = pos->z - t->p.z;
                float d2 = dx * dx + dz * dz;
                if (d2 >= rad * rad) continue;
                if (d2 < 1e-10f) { pos->x += rad; continue; }  /* centro exato: empurra em X */
                float d = sqrtf(d2), k = (rad - d) / d;
                pos->x += dx * k; pos->z += dz * k;
            }
        }
    }
}

/* Contribuicao de uma luz pontual com atenuacao quadratica. */
static float point_light(const PointLight *l, V3 p, V3 n) {
    if (!l->on) return 0.0f;
    V3 d = v3sub(l->pos, p);
    float dist = v3len(d);
    if (dist >= l->radius) return 0.0f;
    float att = 1.0f - dist / l->radius;
    att *= att;
    float ndl = v3dot(n, dist > 1e-6f ? v3mul(d, 1.0f / dist) : n) * 0.6f + 0.4f;
    return l->strength * att * clampf(ndl, 0.0f, 1.0f);
}

/* Lanterna: feixe estreito a frente da camera. */
static float lantern_light(const Scene *s, V3 p, V3 n) {
    const PointLight *l = &s->lantern;
    if (!l->on) return 0.0f;
    V3 to = v3sub(p, s->cam.pos);
    float dist = v3len(to);
    if (dist < 1e-4f || dist >= l->radius) return 0.0f;
    V3 dir = v3mul(to, 1.0f / dist);
    float cone = clampf((v3dot(dir, s->cam.fwd) - 0.62f) / 0.3f, 0.0f, 1.0f);
    if (cone <= 0.0f) return 0.0f;
    float att = 1.0f - dist / l->radius;
    att *= att;
    float ndl = clampf(-v3dot(n, dir) * 0.7f + 0.3f, 0.0f, 1.0f);
    return l->strength * att * cone * ndl;
}

float world_light(const Scene *s, V3 p, V3 n) {
    float k = s->ambient + s->sun_strength * clampf(v3dot(n, s->sun_dir), 0.0f, 1.0f);
    k += point_light(&s->cabin_lamp, p, n);
    k += point_light(&s->tower_lamp, p, n);
    k += lantern_light(s, p, n);
    return k;
}

static uint32_t lit(const Scene *s, uint32_t c, V3 p, V3 n) {
    return color_scale(c, clampf(world_light(s, p, n), 0.0f, 1.6f));
}

#define CONE_SIDES_MAX 16

static void draw_cone(Renderer *r, const Scene *s, V3 base, float ring_y, float radius,
                      float apex_y, uint32_t col, int sides, float phase) {
    if (sides > CONE_SIDES_MAX) sides = CONE_SIDES_MAX;
    V3 apex = v3(base.x, apex_y, base.z);
    const V3 cam = s->cam.pos;
    /* Cone aberto na base: so pula faces de tras quando a camera esta acima da base e fora do
       volume (dentro do raio do cone na altura da camera, nada e pulado). */
    int cull = 0;
    if (cam.y > ring_y) {
        float hdx = cam.x - base.x, hdz = cam.z - base.z;
        float dh = sqrtf(hdx * hdx + hdz * hdz);
        float allowed = radius * (apex_y - cam.y) / (apex_y - ring_y);
        cull = dh >= allowed;
    }
    /* anel e vertice de topo: cada ponto e transformado uma unica vez */
    V3 ring[CONE_SIDES_MAX + 1], ring_v[CONE_SIDES_MAX + 1];
    float step = 6.2831853f / (float)sides;
    float cd = cosf(step), sd = sinf(step);
    float cc = cosf(phase), sc = sinf(phase);
    for (int i = 0; i <= sides; i++) {
        ring[i] = v3(base.x + radius * cc, ring_y, base.z + radius * sc);
        ring_v[i] = render_to_view(&s->cam, ring[i]);
        float nc = cc * cd - sc * sd, ns = sc * cd + cc * sd;
        cc = nc; sc = ns;
    }
    V3 apex_v = render_to_view(&s->cam, apex);
    for (int i = 0; i < sides; i++) {
        V3 p0 = ring[i], p1 = ring[i + 1];
        V3 mid = v3mul(v3add(v3add(p0, p1), apex), 1.0f / 3.0f);
        V3 n = v3norm(v3cross(v3sub(p1, p0), v3sub(apex, p0)));
        V3 out = v3(mid.x - base.x, 0.0f, mid.z - base.z);
        if (v3dot(n, out) < 0.0f) n = v3mul(n, -1.0f);
        if (!(cull && v3dot(n, v3sub(cam, mid)) <= 0.0f)) {
            render_tri_view(r, &s->cam, ring_v[i], ring_v[i + 1], apex_v, lit(s, col, mid, n));
        }
    }
}

static void draw_tree(Renderer *r, const Scene *s, const Tree *t) {
    uint32_t leaf = t->seed & 1u ? C_PINE_A : C_PINE_B;
    V3 b = t->p;
    float sc = t->s;
    V3 trunk_mn = v3(b.x - 0.12f * sc, b.y, b.z - 0.12f * sc);
    V3 trunk_mx = v3(b.x + 0.12f * sc, b.y + 1.4f * sc, b.z + 0.12f * sc);
    uint32_t bark = lit(s, C_BARK, b, v3(0, 1, 0));
    render_box(r, &s->cam, trunk_mn, trunk_mx, bark, bark);
    float phase = (float)(t->seed & 0xFFFF) * 0.0001f;
    draw_cone(r, s, b, b.y + 1.1f * sc, 1.25f * sc, b.y + 4.6f * sc, leaf, 6, phase);
    if (t->kind) {
        draw_cone(r, s, b, b.y + 2.2f * sc, 0.95f * sc, b.y + 5.2f * sc, leaf, 6, phase + 0.5f);
    }
}

/* Cache do terreno: altura nos vertices e cor base de cada celula sao estaticos.
   Cobre celulas de -GC_HALF a GC_HALF-1 em torno da origem; fora disso calcula direto. */
#define GC_HALF 48
#define GC_N (2 * GC_HALF)
static float gc_h[GC_N + 1][GC_N + 1];
static uint32_t gc_col[GC_N][GC_N];
static int gc_ready;

static uint32_t ground_base(float x0, float z0) {
    float x1 = x0 + GROUND_CELL, z1 = z0 + GROUND_CELL;
    float mx = (x0 + x1) * 0.5f, mz = (z0 + z1) * 0.5f;
    float nz = value_noise(mx * 0.25f, mz * 0.25f, 91u);
    uint32_t base = color_mix(C_MOSS, C_DIRT, smoothstepf((nz - 0.4f) * 3.0f));
    base = color_mix(base, C_NEEDLE, smoothstepf((hash_f((int)x0, (int)z0, 7u) - 0.7f) * 4.0f) * 0.6f);
    if (road_distance(mx, mz) < ROAD_HALF) base = color_mix(base, C_ROAD, 0.85f);
    return base;
}

static void ground_cache_init(void) {
    for (int j = 0; j <= GC_N; j++)
        for (int i = 0; i <= GC_N; i++)
            gc_h[j][i] = world_height((float)(i - GC_HALF) * GROUND_CELL, (float)(j - GC_HALF) * GROUND_CELL);
    for (int j = 0; j < GC_N; j++)
        for (int i = 0; i < GC_N; i++)
            gc_col[j][i] = ground_base((float)(i - GC_HALF) * GROUND_CELL, (float)(j - GC_HALF) * GROUND_CELL);
    gc_ready = 1;
}

/* Vertices da grade em torno da camera: posicao de mundo e de vista, uma vez por quadro. */
#define GV_N (2 * GROUND_CELLS + 1)
static V3 gv_world[GV_N * GV_N];
static V3 gv_view[GV_N * GV_N];

static float ground_h(int ci, int cj) {
    int ii = ci + GC_HALF, jj = cj + GC_HALF;
    if (ii >= 0 && ii <= GC_N && jj >= 0 && jj <= GC_N) return gc_h[jj][ii];
    return world_height((float)ci * GROUND_CELL, (float)cj * GROUND_CELL);
}

static void draw_ground(const World *w, Renderer *r, const Scene *s) {
    (void)w;
    if (!gc_ready) ground_cache_init();
    int cx = (int)floorf(s->cam.pos.x / GROUND_CELL);
    int cz = (int)floorf(s->cam.pos.z / GROUND_CELL);
    /* Vertices: cada um serve a ate quatro celulas, entao so e transformado uma vez. */
    for (int dj = 0; dj < GV_N; dj++) {
        for (int di = 0; di < GV_N; di++) {
            int ci = cx - GROUND_CELLS + di, cj = cz - GROUND_CELLS + dj;
            V3 p = v3(ci * GROUND_CELL, ground_h(ci, cj), cj * GROUND_CELL);
            gv_world[dj * GV_N + di] = p;
            gv_view[dj * GV_N + di] = render_to_view(&s->cam, p);
        }
    }
    for (int dj = 0; dj < 2 * GROUND_CELLS; dj++) {
        for (int di = 0; di < 2 * GROUND_CELLS; di++) {
            int ci = cx - GROUND_CELLS + di, cj = cz - GROUND_CELLS + dj;
            int i00 = dj * GV_N + di, i10 = i00 + 1, i01 = i00 + GV_N, i11 = i01 + 1;
            V3 a = gv_world[i00], b = gv_world[i10], c = gv_world[i11], d = gv_world[i01];
            uint32_t base;
            int ii = ci + GC_HALF, jj = cj + GC_HALF;
            if (ii >= 0 && ii < GC_N && jj >= 0 && jj < GC_N) {
                base = gc_col[jj][ii];
            } else {
                base = ground_base(ci * GROUND_CELL, cj * GROUND_CELL);
            }
            V3 n1 = v3norm(v3cross(v3sub(b, a), v3sub(c, a)));
            V3 n2 = v3norm(v3cross(v3sub(c, a), v3sub(d, a)));
            if (n1.y < 0) n1 = v3mul(n1, -1.0f);
            if (n2.y < 0) n2 = v3mul(n2, -1.0f);
            V3 cen1 = v3mul(v3add(v3add(a, b), c), 1.0f / 3.0f);
            V3 cen2 = v3mul(v3add(v3add(a, c), d), 1.0f / 3.0f);
            render_tri_view(r, &s->cam, gv_view[i00], gv_view[i10], gv_view[i11], lit(s, base, cen1, n1));
            render_tri_view(r, &s->cam, gv_view[i00], gv_view[i11], gv_view[i01], lit(s, base, cen2, n2));
        }
    }
}

static void draw_solid(const Solid *sd, Renderer *r, const Scene *s) {
    V3 c = v3mul(v3add(sd->mn, sd->mx), 0.5f);
    uint32_t top = lit(s, sd->top, c, v3(0, 1, 0));
    uint32_t side = lit(s, sd->side, c, v3(0, 0, 1));
    render_box(r, &s->cam, sd->mn, sd->mx, top, side);
}

static void draw_roof(Renderer *r, const Scene *s) {
    /* telhado da cabana: duas aguas e empenas */
    V3 eL0 = v3(-3.6f, 2.8f, -2.8f), eL1 = v3(-3.6f, 2.8f, 2.8f), rid0 = v3(0, 4.0f, -2.8f), rid1 = v3(0, 4.0f, 2.8f);
    V3 eR0 = v3(3.6f, 2.8f, -2.8f), eR1 = v3(3.6f, 2.8f, 2.8f);
    V3 nL = v3(-0.6f, 0.8f, 0.0f), nR = v3(0.6f, 0.8f, 0.0f);
    render_quad(r, &s->cam, eL0, rid0, rid1, eL1, lit(s, C_ROOF, v3(-1.8f, 3.4f, 0), nL));
    render_quad(r, &s->cam, eR0, eR1, rid1, rid0, lit(s, C_ROOF, v3(1.8f, 3.4f, 0), nR));
    render_tri(r, &s->cam, v3(-3.4f, 2.8f, -2.7f), v3(3.4f, 2.8f, -2.7f), v3(0, 4.0f, -2.7f), lit(s, C_WALL_DARK, v3(0, 3, -2.7f), v3(0, 0, -1)));
    render_tri(r, &s->cam, v3(-3.4f, 2.8f, 2.7f), v3(0, 4.0f, 2.7f), v3(3.4f, 2.8f, 2.7f), lit(s, C_WALL_DARK, v3(0, 3, 2.7f), v3(0, 0, 1)));
    /* piso interno da cabana, um pouco acima do terreno */
    V3 f0 = v3(-3.2f, 0.03f, -2.4f), f1 = v3(3.2f, 0.03f, -2.4f), f2 = v3(3.2f, 0.03f, 2.4f), f3 = v3(-3.2f, 0.03f, 2.4f);
    render_quad(r, &s->cam, f0, f1, f2, f3, lit(s, C_FLOOR, v3(0, 0, 0), v3(0, 1, 0)));
}

static void draw_tower_top(Renderer *r, const Scene *s) {
    /* telhado piramidal e janela iluminada */
    float x = TOWER_X, z = TOWER_Z, o = 1.5f, y = TOWER_ROOM_Y + 2.2f;
    V3 apex = v3(x, y + 1.5f, z);
    V3 c0 = v3(x - o, y, z - o), c1 = v3(x + o, y, z - o), c2 = v3(x + o, y, z + o), c3 = v3(x - o, y, z + o);
    render_tri(r, &s->cam, c0, c1, apex, lit(s, C_ROOF, v3(x, y, z - o), v3(0, 0.7f, -0.7f)));
    render_tri(r, &s->cam, c1, c2, apex, lit(s, C_ROOF, v3(x + o, y, z), v3(0.7f, 0.7f, 0)));
    render_tri(r, &s->cam, c2, c3, apex, lit(s, C_ROOF, v3(x, y, z + o), v3(0, 0.7f, 0.7f)));
    render_tri(r, &s->cam, c3, c0, apex, lit(s, C_ROOF, v3(x - o, y, z), v3(-0.7f, 0.7f, 0)));
    /* janela do leste: brilho que varia com a lampada */
    uint32_t glow = color_mix(rgb(40, 38, 30), rgb(230, 170, 90), s->tower_glow);
    float wy0 = TOWER_ROOM_Y + 0.5f, wy1 = TOWER_ROOM_Y + 1.7f, wx = x + 1.36f;
    render_quad(r, &s->cam, v3(wx, wy0, z - 0.8f), v3(wx, wy1, z - 0.8f), v3(wx, wy1, z + 0.8f), v3(wx, wy0, z + 0.8f), glow);
}

static void draw_footprints(const World *w, Renderer *r, const Scene *s) {
    for (int i = 0; i < s->footprints && i < w->n_foot; i++) {
        const Footprint *f = &w->foot[i];
        V3 rt = v3(cosf(f->yaw), 0.0f, -sinf(f->yaw));
        V3 fw = v3(sinf(f->yaw), 0.0f, cosf(f->yaw));
        V3 c = v3(f->p.x, world_height(f->p.x, f->p.z) + 0.03f, f->p.z);
        V3 a = v3add(v3add(c, v3mul(rt, -0.09f)), v3mul(fw, -0.15f));
        V3 b = v3add(v3add(c, v3mul(rt, 0.09f)), v3mul(fw, -0.15f));
        V3 d = v3add(v3add(c, v3mul(rt, 0.09f)), v3mul(fw, 0.15f));
        V3 e = v3add(v3add(c, v3mul(rt, -0.09f)), v3mul(fw, 0.15f));
        render_quad(r, &s->cam, a, b, d, e, rgb(26, 20, 16));
    }
}

static void draw_figure(Renderer *r, const Scene *s, const Figure *f) {
    if (!f->active || f->alpha <= 0.01f) return;
    V3 rt = s->cam.right;
    V3 base = v3(f->pos.x, world_height(f->pos.x, f->pos.z), f->pos.z);
    V3 top = v3add(base, v3(0, 1.9f, 0));
    V3 a = v3add(base, v3mul(rt, -0.36f)), b = v3add(base, v3mul(rt, 0.36f));
    V3 c = v3add(top, v3mul(rt, 0.36f)), d = v3add(top, v3mul(rt, -0.36f));
    uint32_t col = color_mix(r->fog_color, rgb(4, 4, 6), f->alpha);
    render_quad(r, &s->cam, a, b, c, d, col);
}

void world_draw(const World *w, Renderer *r, const Scene *s) {
    draw_ground(w, r, s);
    draw_footprints(w, r, s);
    V3 fw = s->cam.fwd;
    for (int i = 0; i < w->n_trees; i++) {
        const Tree *t = &w->trees[i];
        V3 d = v3sub(t->p, s->cam.pos);
        if (v3len(d) > s->draw_dist) continue;
        if (v3dot(d, fw) < -4.0f) continue;
        draw_tree(r, s, t);
    }
    for (int i = 0; i < w->n_solids; i++) {
        const Solid *sd = &w->solids[i];
        V3 c = v3mul(v3add(sd->mn, sd->mx), 0.5f);
        if (v3len(v3sub(c, s->cam.pos)) > s->draw_dist + 6.0f) continue;
        draw_solid(sd, r, s);
    }
    draw_roof(r, s);
    draw_tower_top(r, s);
    draw_figure(r, s, &s->figure);
}
