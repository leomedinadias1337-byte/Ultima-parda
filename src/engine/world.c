/* Cena 3D: vagao noturno, mesa, o Bilheteiro, espingarda e itens. */
#include "engine.h"
#include <math.h>

#define V sg_v3
#define TOP 1.0f

static void box(Renderer *r, float x, float y, float z, float w, float h, float d, uint32_t c) { renderer_box(r, V(x,y,z), V(w,h,d), c); }
static void cyl(Renderer *r, Vec3 a, Vec3 b, float ra, float rb, uint32_t c) { renderer_cylinder(r, a, b, ra, rb, c, 12); }

static float adt = 0.033f, lift[2][MAX_ITEMS];
static float ease(float a, float b, float speed) { return a + (b-a)*(1.0f - expf(-speed*adt)); }

static void carriage(Renderer *r, float t) {
    /* assoalho em tabuas */
    for (int i = -9; i < 9; i++) box(r, i*0.5f+0.25f, -0.05f, 0.8f, 0.48f, 0.1f, 7.6f, (i&1) ? 0x4a2c1c : 0x3a2216);
    /* parede do fundo com tres janelas */
    box(r, 0, 0.8f, 4.35f, 9.4f, 1.6f, 0.1f, 0x44231a);
    box(r, 0, 4.15f, 4.35f, 9.4f, 1.0f, 0.1f, 0x2d3a35);
    for (int s = -1; s <= 1; s += 2) {
        box(r, s*1.125f, 2.6f, 4.36f, 0.34f, 2.1f, 0.1f, 0x5a3020);
        box(r, s*3.95f, 2.6f, 4.36f, 1.5f, 2.1f, 0.1f, 0x44231a);
    }
    for (int w = -1; w <= 1; w++) {
        float cx = w*2.25f;
        r->material = MAT_GLOW;
        box(r, cx, 2.6f, 4.42f, 1.75f, 2.1f, 0.02f, 0x060c1c);
        /* luzes da cidade passando */
        for (int i = 0; i < 9; i++) {
            float u = fmodf(i*0.737f + t*(0.10f + (i%3)*0.09f) + w*0.31f + 2.0f, 1.0f);
            float len = 0.04f + (i%3)*0.07f;
            float x = cx + 0.8f - u*(1.6f - len) - len*0.5f;
            box(r, x, 1.75f + (i*5%9)*0.14f, 4.39f, len, 0.025f, 0.01f, (i%4) ? 0x9a6a30 : 0x3a78a0);
        }
        r->material = MAT_METAL;
        box(r, cx, 1.55f, 4.28f, 1.95f, 0.09f, 0.14f, 0xb08a48);
        box(r, cx, 3.65f, 4.28f, 1.95f, 0.09f, 0.1f, 0xb08a48);
        box(r, cx-0.92f, 2.6f, 4.28f, 0.09f, 2.1f, 0.1f, 0xb08a48);
        box(r, cx+0.92f, 2.6f, 4.28f, 0.09f, 2.1f, 0.1f, 0xb08a48);
        r->material = MAT_MATTE;
    }
    for (int s = -1; s <= 1; s += 2) {
        box(r, s*4.6f, 2.3f, 0.8f, 0.1f, 4.8f, 7.4f, 0x33201a);
        r->material = MAT_METAL;
        cyl(r, V(s*4.4f,3.7f,-2), V(s*4.4f,3.7f,4.3f), 0.04f, 0.04f, 0xb08a48);
        r->material = MAT_MATTE;
        /* banco de veludo */
        box(r, s*3.55f, 0.65f, 2.0f, 1.3f, 0.35f, 2.4f, 0x6e1420);
        box(r, s*4.3f, 1.55f, 2.0f, 0.3f, 1.7f, 2.4f, 0x7c1826);
    }
    box(r, 0, 1.6f, 3.1f, 1.9f, 2.9f, 0.3f, 0x561019);   /* encosto do Bilheteiro */
}

static void table(Renderer *r) {
    box(r, 0, TOP-0.105f, 0, 4.5f, 0.18f, 2.7f, 0x3b1f14);
    box(r, 0, TOP-0.003f, 0, 4.2f, 0.006f, 2.4f, 0x14503c);  /* feltro */
    r->material = MAT_METAL;
    for (int s = -1; s <= 1; s += 2) {
        box(r, 0, TOP+0.01f, s*1.23f, 4.5f, 0.05f, 0.07f, 0xb89150);
        box(r, s*2.13f, TOP+0.01f, 0, 0.07f, 0.05f, 2.4f, 0xb89150);
    }
    r->material = MAT_MATTE;
    for (int s = -1; s <= 1; s += 2) cyl(r, V(s*1.7f,0,0), V(s*1.7f,TOP-0.15f,0), 0.14f, 0.1f, 0x2a150d);
}

static void dealer(Renderer *r, const Game *g) {
    float t = g->elapsed, br = sinf(t*1.4f)*0.025f;
    float hurt = (g->phase == PH_SHOT && g->fired && g->shot_target == DEALER && g->last_live) ? sinf(sg_clampf(g->timer-0.9f,0,1)*PI_F) : 0;
    float hz = 2.25f + hurt*0.45f, hy = 2.55f + br - hurt*0.15f;
    static float look;
    look = ease(look, g->turn == DEALER ? 0.0f : sinf(t*0.45f)*0.07f, 3);
    bool aimed = g->scene == SCENE_PLAY && g->phase == PH_AIM && g->aim_target == DEALER;
    renderer_occluder(r, V(0,1.5f,2.55f), 0.72f);
    renderer_occluder(r, V(look,hy,hz), 0.36f);
    if (aimed) r->material = MAT_SELECT;
    renderer_ellipsoid(r, V(0, 1.45f+br, 2.55f), V(0.78f, 0.95f, 0.42f), 0x1b2740);       /* casaco */
    for (int s = -1; s <= 1; s += 2) {
        renderer_ellipsoid(r, V(s*0.68f, 2.0f+br, 2.5f), V(0.3f,0.24f,0.3f), 0x1f2d4a);
        cyl(r, V(s*0.75f,1.95f+br,2.45f), V(s*1.02f,1.28f,1.9f), 0.17f, 0.13f, 0x1b2740);
        cyl(r, V(s*1.02f,1.28f,1.9f), V(s*0.7f,1.1f,1.25f), 0.13f, 0.09f, 0x1b2740);
        renderer_ellipsoid(r, V(s*0.68f,1.08f + (s > 0 ? fmaxf(0, sinf(t*9))*(fmodf(t,6.0f) < 1.4f)*0.03f : 0),1.18f), V(0.13f,0.07f,0.16f), 0xd8d2c4);   /* luvas brancas */
        for (int f = -1; f <= 1; f++) cyl(r, V(s*0.68f+f*0.07f,1.07f,1.1f), V(s*0.66f+f*0.09f,1.03f,0.94f), 0.03f, 0.022f, 0xd8d2c4);
    }
    r->material = MAT_METAL;
    for (int i = 0; i < 4; i++) renderer_ellipsoid(r, V(0, 2.02f-i*0.24f+br, 2.12f - (i==1||i==2 ? 0.03f : 0)), V(0.045f,0.045f,0.03f), 0xd4a850);
    r->material = MAT_MATTE;
    cyl(r, V(0,2.1f+br,2.4f), V(0,2.35f+br,hz), 0.14f, 0.13f, 0x2a2224);
    if (aimed) r->material = MAT_SELECT;
    renderer_ellipsoid(r, V(look, hy, hz), V(0.34f, 0.43f, 0.32f), 0xcfc6b4);
    r->material = MAT_MATTE;                 /* mascara de louca */
    box(r, look, hy-0.17f, hz-0.31f, 0.24f, 0.018f, 0.02f, 0x241416);
    for (int i = -2; i <= 2; i++) box(r, look+i*0.05f, hy-0.17f, hz-0.315f, 0.008f, 0.07f, 0.01f, 0x241416);
    cyl(r, V(look+0.05f,hy+0.3f,hz-0.28f), V(look+0.17f,hy-0.02f,hz-0.33f), 0.006f, 0.004f, 0x3a2a28);  /* rachadura */
    for (int s = -1; s <= 1; s += 2) {
        renderer_ellipsoid(r, V(look+s*0.13f, hy+0.05f, hz-0.285f), V(0.085f,0.055f,0.035f), 0x08060a);
        r->material = MAT_GLOW;
        float blink = fmodf(t, 4.7f) < 0.12f ? 0.008f : 0.026f;
        renderer_ellipsoid(r, V(look+s*0.13f, hy+0.05f, hz-0.32f), V(0.026f,blink,0.012f), g->turn == DEALER ? 0xff5a30 : 0xffc860);
        r->material = MAT_MATTE;
    }
    /* quepe */
    cyl(r, V(look,hy+0.3f,hz+0.02f), V(look,hy+0.56f,hz+0.04f), 0.34f, 0.39f, 0x141c30);
    box(r, look, hy+0.3f, hz-0.3f, 0.52f, 0.035f, 0.24f, 0x0a0e18);
    r->material = MAT_METAL;
    cyl(r, V(look,hy+0.34f,hz+0.02f), V(look,hy+0.39f,hz+0.02f), 0.352f, 0.358f, 0xc9a04c);
    box(r, look, hy+0.47f, hz-0.37f, 0.17f, 0.1f, 0.02f, 0xd9b45c);
    r->material = MAT_MATTE;
}

/* transforma um ponto local da espingarda (cano em +z) */
typedef struct { Vec3 o; float cy, sy, cp, sp; } Xf;
static Vec3 xf(const Xf *m, float x, float y, float z) {
    float y2 = y*m->cp + z*m->sp, z2 = -y*m->sp + z*m->cp;
    return V(m->o.x + x*m->cy + z2*m->sy, m->o.y + y2, m->o.z - x*m->sy + z2*m->cy);
}

static void shotgun(Renderer *r, const Game *g) {
    Vec3 pos = V(0, TOP+0.11f, 0.02f);
    float yaw = PI_F*0.5f, pitch = 0, k = 0, recoil = 0;
    Vec3 tpos = pos; float tyaw = yaw, tpitch = 0;
    int target = -1, holder = g->turn;
    if (g->scene == SCENE_PLAY && g->phase == PH_AIM) { target = g->aim_target; k = 0.85f; }
    if (g->scene == SCENE_PLAY && g->phase == PH_SHOT) {
        target = g->shot_target;
        k = sg_smooth(g->timer/0.7f);
        if (g->timer > 1.6f) k = 1.0f - sg_smooth((g->timer-1.6f)/0.6f);
        if (g->fired && g->last_live) recoil = sg_clampf(1.0f-(g->timer-0.9f)*3.0f, 0, 1);
    }
    if (target >= 0) {
        if (holder == YOU && target == DEALER)    { tpos = V(0.15f,1.9f,-0.35f); tyaw = 0;    tpitch = 0.14f; }
        else if (holder == YOU)                   { tpos = V(0.0f,2.15f,-0.45f); tyaw = PI_F; tpitch = 0.06f; }
        else if (target == YOU)                   { tpos = V(0.0f,2.0f,0.85f);   tyaw = PI_F; tpitch = 0.18f; }
        else                                      { tpos = V(1.15f,2.45f,1.9f);  tyaw = -PI_F*0.5f; tpitch = 0.02f; }
    }
    pos = V(sg_lerp(pos.x,tpos.x,k), sg_lerp(pos.y,tpos.y,k), sg_lerp(pos.z,tpos.z,k));
    yaw = sg_lerp(yaw,tyaw,k); pitch = sg_lerp(pitch,tpitch,k) + recoil*0.25f;
    static Vec3 sp; static float syaw = PI_F*0.5f, spit;
    static bool init;
    if (!init) { sp = pos; init = true; }
    sp = V(ease(sp.x,pos.x,11), ease(sp.y,pos.y,11), ease(sp.z,pos.z,11));
    syaw = ease(syaw,yaw,11); spit = ease(spit,pitch,14);
    pos = sp; yaw = syaw; pitch = spit;
    if (recoil > 0) { pos.z += (holder == YOU ? -1 : 1)*recoil*recoil*0.22f; pitch += sinf(recoil*14)*0.05f*recoil; }
    bool aiming = g->scene == SCENE_PLAY && g->phase == PH_AIM && g->aim_target == YOU;
    bool selected = g->scene == SCENE_PLAY && g->phase == PH_CHOOSE && g->turn == YOU && g->cursor == 0;
    static float gl; gl = ease(gl, selected ? 0.12f : 0, 10); pos.y += gl + (selected ? sinf(g->elapsed*3)*0.018f : 0);
    renderer_occluder(r, pos, 0.16f);
    Xf m = { pos, cosf(yaw), sinf(yaw), cosf(pitch), sinf(pitch) };
    float cut = g->boost ? 0.5f : 1.05f;   /* polvora extra: bocal em brasa */
    int sm = (selected || aiming) ? MAT_SELECT : 0;
    r->material = MAT_METAL | sm;
    for (int s = -1; s <= 1; s += 2) {
        cyl(r, xf(&m,s*0.048f,0.03f,0.05f), xf(&m,s*0.048f,0.03f,1.05f - recoil*0.08f), 0.048f, 0.046f, 0x6c7480);
        renderer_ellipsoid(r, xf(&m,s*0.048f,0.03f,1.055f), V(0.022f,0.022f,0.022f), 0x050505);
        cyl(r, xf(&m,s*0.048f,0.03f,cut-0.05f), xf(&m,s*0.048f,0.03f,cut), 0.056f, 0.056f, g->boost ? 0xd05020 : 0xb89150);
    }
    cyl(r, xf(&m,0,0.0f,-0.25f), xf(&m,0,0.0f,0.12f), 0.095f, 0.095f, 0x9a8250);
    cyl(r, xf(&m,0,-0.045f,0.3f), xf(&m,0,-0.045f,0.68f), 0.065f, 0.058f, 0x6b3a20);
    r->material = sm;
    cyl(r, xf(&m,0,-0.02f,-0.22f), xf(&m,0,-0.13f,-0.55f), 0.07f, 0.085f, 0x7a4022);
    cyl(r, xf(&m,0,-0.13f,-0.55f), xf(&m,0,-0.17f,-0.95f), 0.085f, 0.12f, 0x6b3418);
    r->material = MAT_METAL | sm;
    cyl(r, xf(&m,0,-0.09f,-0.1f), xf(&m,0,-0.17f,-0.18f), 0.014f, 0.014f, 0x50545c);
    r->material = MAT_MATTE;
    if (g->phase == PH_SHOT && g->fired && g->last_live && g->timer < 1.05f) {
        r->material = MAT_GLOW;
        cyl(r, xf(&m,0,0.03f,1.08f), xf(&m,0,0.03f,1.65f), 0.2f, 0.01f, 0xffa030);
        renderer_ellipsoid(r, xf(&m,0,0.03f,1.14f), V(0.13f,0.13f,0.13f), 0xfff0b0);
        r->material = MAT_MATTE;
        renderer_light(r, xf(&m,0,0.2f,1.2f), 9.0f, 5.0f, 1.8f, 0.5f);
    } else renderer_shadow(r, pos.x, pos.z, 1.2f, 0.28f, 0.6f*(1.0f-k));
}

static int item_sel;
static void item_model(Renderer *r, Item it, float x, float y, float z) {
    r->material = item_sel;
    switch (it) {
    case IT_MONOCLE:
        r->material = MAT_METAL | item_sel; cyl(r, V(x,y,z), V(x,y+0.04f,z), 0.13f, 0.13f, 0xd0a850);
        cyl(r, V(x+0.1f,y+0.02f,z-0.08f), V(x+0.17f,y+0.02f,z-0.19f), 0.015f, 0.015f, 0xd0a850);
        cyl(r, V(x,y+0.035f,z), V(x,y+0.05f,z), 0.095f, 0.095f, 0x70b8d8); break;
    case IT_COFFEE:
        cyl(r, V(x,y,z), V(x,y+0.22f,z), 0.085f, 0.11f, 0xe6dccb);
        cyl(r, V(x,y+0.221f,z), V(x,y+0.224f,z), 0.092f, 0.092f, 0x2c150a);
        box(r, x+0.14f, y+0.12f, z, 0.07f, 0.11f, 0.03f, 0xe6dccb); break;
    case IT_LEVER:
        r->material = MAT_METAL | item_sel; box(r, x, y+0.04f, z, 0.24f, 0.08f, 0.18f, 0x505860);
        cyl(r, V(x,y+0.06f,z), V(x-0.1f,y+0.34f,z), 0.025f, 0.025f, 0x9098a0);
        renderer_ellipsoid(r, V(x-0.1f,y+0.35f,z), V(0.055f,0.055f,0.055f), 0xc03030); break;
    case IT_POWDER:
        cyl(r, V(x,y,z), V(x,y+0.2f,z), 0.11f, 0.11f, 0x8a2a20);
        r->material = MAT_METAL | item_sel; cyl(r, V(x,y+0.2f,z), V(x,y+0.28f,z), 0.06f, 0.05f, 0xb89150);
        cyl(r, V(x,y+0.07f,z), V(x,y+0.12f,z), 0.114f, 0.114f, 0xd8c070); break;
    case IT_BRAKE:
        r->material = MAT_METAL | item_sel;
        for (int i = 0; i < 8; i++) { float a = i*PI_F/4, b = (i+1)*PI_F/4;
            cyl(r, V(x+cosf(a)*0.14f,y+0.05f,z+sinf(a)*0.14f), V(x+cosf(b)*0.14f,y+0.05f,z+sinf(b)*0.14f), 0.025f, 0.025f, 0xc04030);
            if (!(i&1)) cyl(r, V(x,y+0.05f,z), V(x+cosf(a)*0.14f,y+0.05f,z+sinf(a)*0.14f), 0.013f, 0.013f, 0x909090); }
        cyl(r, V(x,y,z), V(x,y+0.1f,z), 0.04f, 0.04f, 0x909090); break;
    case IT_TELEGRAM:
        box(r, x, y+0.02f, z, 0.3f, 0.03f, 0.22f, 0xe0cc98);
        for (int i = 0; i < 3; i++) box(r, x-0.02f, y+0.037f, z-0.06f+i*0.055f, 0.2f-i*0.04f, 0.004f, 0.014f, 0x3a2a20);
        cyl(r, V(x+0.08f,y+0.035f,z-0.05f), V(x+0.08f,y+0.05f,z-0.05f), 0.035f, 0.035f, 0xa02828); break;
    case IT_COMPASS:
        r->material = MAT_METAL | item_sel; cyl(r, V(x,y,z), V(x,y+0.07f,z), 0.15f, 0.14f, 0xa88040);
        r->material = item_sel; cyl(r, V(x,y+0.07f,z), V(x,y+0.075f,z), 0.12f, 0.12f, 0xe8e0d0);
        cyl(r, V(x,y+0.085f,z), V(x,y+0.085f,z+0.11f), 0.025f, 0.002f, 0xc02020);
        cyl(r, V(x,y+0.085f,z), V(x,y+0.085f,z-0.11f), 0.025f, 0.002f, 0x202838); break;
    case IT_GLOVE:
        renderer_ellipsoid(r, V(x,y+0.05f,z-0.02f), V(0.11f,0.05f,0.12f), 0x4a2a58);
        for (int i = -1; i <= 1; i++) cyl(r, V(x+i*0.055f,y+0.05f,z+0.05f), V(x+i*0.07f,y+0.04f,z+0.21f), 0.028f, 0.022f, 0x4a2a58);
        cyl(r, V(x+0.08f,y+0.04f,z-0.03f), V(x+0.18f,y+0.04f,z+0.05f), 0.03f, 0.022f, 0x4a2a58); break;
    case IT_LUNCH:
        r->material = MAT_METAL | item_sel; cyl(r, V(x,y,z), V(x,y+0.16f,z), 0.14f, 0.14f, 0x6a7a58);
        cyl(r, V(x,y+0.16f,z), V(x,y+0.19f,z), 0.15f, 0.12f, 0x808c70);
        box(r, x, y+0.22f, z, 0.12f, 0.025f, 0.03f, 0x707070); break;
    case IT_VEST:    /* colete de couro com faixas */
        box(r, x, y+0.11f, z, 0.26f, 0.2f, 0.16f, 0x5a3a24);
        box(r, x, y+0.11f, z+0.085f, 0.05f, 0.2f, 0.01f, 0x8a6a40);
        box(r, x-0.1f, y+0.2f, z, 0.07f, 0.04f, 0.14f, 0x3a2418); break;
    case IT_MIRROR:  /* espelho de mao: disco prateado com cabo */
        r->material = MAT_METAL | item_sel; cyl(r, V(x,y+0.02f,z), V(x,y+0.16f,z), 0.02f, 0.02f, 0x7a6a50);
        cyl(r, V(x,y+0.18f,z), V(x,y+0.19f,z), 0.13f, 0.13f, 0xc8ccd4); break;
    case IT_CHARM:   /* amuleto: pedra verde com corrente */
        r->material = MAT_METAL | item_sel;
        for (int i = 0; i < 4; i++) renderer_ellipsoid(r, V(x+cosf(i*1.57f)*0.06f,y+0.22f+sinf(i*1.57f)*0.05f,z), V(0.012f,0.012f,0.012f), 0xb89150);
        renderer_ellipsoid(r, V(x,y+0.09f,z), V(0.07f,0.09f,0.05f), 0x2f7a52); break;
    case IT_CLOCK:   /* relogio de bolso */
        r->material = MAT_METAL | item_sel; cyl(r, V(x,y,z), V(x,y+0.05f,z), 0.13f, 0.13f, 0xb89150);
        cyl(r, V(x,y+0.05f,z), V(x,y+0.06f,z), 0.11f, 0.11f, 0xe8e0c8);
        cyl(r, V(x,y+0.061f,z), V(x,y+0.14f,z+0.0f), 0.006f, 0.006f, 0x202020);
        cyl(r, V(x,y+0.061f,z), V(x+0.06f,y+0.061f,z), 0.006f, 0.006f, 0x202020); break;
    case IT_COUNTER: /* contador: caixa com mostrador */
        box(r, x, y+0.08f, z, 0.24f, 0.16f, 0.12f, 0x3a3a40);
        r->material = MAT_GLOW; box(r, x, y+0.12f, z+0.062f, 0.14f, 0.06f, 0.01f, 0x3ad0a0);
        r->material = item_sel; break;
    case IT_HORSESHOE: /* ferradura: arco de cilindros */
        r->material = MAT_METAL | item_sel;
        for (int i = 0; i < 7; i++) { float a = PI_F*(0.15f + i*0.14f), b = PI_F*(0.15f + (i+1)*0.14f);
            cyl(r, V(x+cosf(a)*0.13f,y+0.03f,z+sinf(a)*0.13f), V(x+cosf(b)*0.13f,y+0.03f,z+sinf(b)*0.13f), 0.022f, 0.022f, 0xa8a8b0); }
        break;
    case IT_COIN:    /* moeda: disco dourado */
        r->material = MAT_METAL | item_sel; cyl(r, V(x,y,z), V(x,y+0.03f,z), 0.12f, 0.12f, 0xd8b050);
        cyl(r, V(x,y+0.031f,z), V(x,y+0.032f,z), 0.07f, 0.07f, 0xe8cc70); break;
    case IT_RUM:     /* garrafa */
        cyl(r, V(x,y,z), V(x,y+0.16f,z), 0.07f, 0.07f, 0x4a2010);
        cyl(r, V(x,y+0.16f,z), V(x,y+0.26f,z), 0.03f, 0.03f, 0x4a2010);
        cyl(r, V(x,y+0.09f,z), V(x,y+0.12f,z), 0.072f, 0.072f, 0xc8a040); break;
    case IT_SWAP:    /* duas setas em sentidos opostos */
        r->material = MAT_METAL | item_sel;
        cyl(r, V(x-0.1f,y+0.04f,z+0.04f), V(x+0.1f,y+0.04f,z+0.04f), 0.018f, 0.018f, 0x90a0b0);
        cyl(r, V(x+0.1f,y+0.04f,z-0.04f), V(x-0.1f,y+0.04f,z-0.04f), 0.018f, 0.018f, 0xb09070);
        cyl(r, V(x+0.1f,y+0.04f,z+0.04f), V(x+0.16f,y+0.04f,z+0.04f), 0.04f, 0.001f, 0x90a0b0); break;
    case IT_STAPLE:  /* grampo com um cartucho preso */
        r->material = MAT_METAL | item_sel;
        box(r, x, y+0.03f, z, 0.2f, 0.03f, 0.04f, 0x9aa0a8);
        box(r, x-0.1f, y+0.05f, z, 0.03f, 0.05f, 0.04f, 0x9aa0a8);
        box(r, x+0.1f, y+0.05f, z, 0.03f, 0.05f, 0.04f, 0x9aa0a8);
        box(r, x, y+0.08f, z, 0.05f, 0.05f, 0.05f, 0xb01818); break;
    default: break;
    }
    r->material = MAT_MATTE;
}

static float slot_x(int i) { return i < 4 ? -1.9f + i*0.33f : 0.91f + (i-4)*0.33f; }

static void items(Renderer *r, const Game *g) {
    for (int s = 0; s < 2; s++) for (int i = 0; i < MAX_ITEMS; i++) {
        Item it = g->side[s].items[i];
        float x = slot_x(i), z = s == YOU ? -0.72f : 0.72f, y = TOP + 0.005f;
        if (s == YOU) z += (i&1) ? -0.08f : 0.08f;
        bool sel = g->scene == SCENE_PLAY && g->turn == YOU && g->cursor == i+1 &&
                   ((s == YOU && g->phase == PH_CHOOSE) || (s == DEALER && g->phase == PH_STEAL));
        lift[s][i] = ease(lift[s][i], sel ? 1.0f : 0.0f, 12);
        y += lift[s][i]*(0.13f + sinf(g->elapsed*3)*0.015f);
        if (sel && it == IT_NONE) { r->material = MAT_SELECT; box(r, x, TOP+0.012f, z, 0.24f, 0.012f, 0.24f, 0x222222); r->material = MAT_MATTE; }
        if (it == IT_NONE) continue;
        item_sel = sel ? MAT_SELECT : 0;
        item_model(r, it, x, y, z);
        item_sel = 0;
        renderer_occluder(r, V(x,y+0.08f,z), 0.11f);
        renderer_shadow(r, x, z, 0.23f, 0.23f, 0.55f);
    }
}

static void lamps(Renderer *r, const Game *g) {
    /* vidas como lanternas de sinalizacao */
    for (int s = 0; s < 2; s++) for (int i = 0; i < g->side[s].max_hp; i++) {
        float x = (i - (g->side[s].max_hp-1)*0.5f)*0.2f, z = s == YOU ? -1.08f : 1.08f;
        bool on = i < g->side[s].hp;
        r->material = MAT_METAL; cyl(r, V(x,TOP,z), V(x,TOP+0.04f,z), 0.07f, 0.06f, 0xb89150);
        r->material = on ? MAT_GLOW : MAT_METAL;
        renderer_ellipsoid(r, V(x,TOP+0.085f,z), V(0.048f,0.06f,0.048f), on ? (s == YOU ? 0x18a048 : 0xc02810) : 0x283030);
    }
    r->material = MAT_MATTE;
}

void world_render(Renderer *r, const Game *g) {
    float t = g->elapsed;
    float jolt = g->shake * sinf(t*70.0f) * 0.07f;
    float sway = sinf(t*1.1f)*0.012f;
    bool menu = g->scene != SCENE_PLAY;
    static float last, push;
    adt = sg_clampf(t-last, 0.001f, 0.08f); last = t;
    push = ease(push, g->phase == PH_AIM || g->phase == PH_SHOT ? 0.28f : 0.0f, 3);
    Vec3 cam = V((menu ? -1.15f + sinf(t*0.25f)*0.2f : sway) + jolt, 3.05f + sinf(t*5.3f)*0.004f + jolt*0.6f, -3.25f + (menu ? 0 : push));
    renderer_begin(r, cam, g->look_yaw, -0.36f + g->look_pitch);
    r->shadow_y = TOP;
    float swing = sinf(t*1.1f)*0.16f;
    float flick = 1.0f + sinf(t*23)*0.015f + (fmodf(t,7.3f) < 0.09f || fmodf(t,11.9f) < 0.06f ? -0.55f : sinf(t*7.7f)*0.025f);
    Vec3 bulb = V(swing, 3.55f, 0.35f);
    renderer_light(r, bulb, 4.0f*flick, 3.6f*flick, 3.0f*flick, 0.27f);
    renderer_light(r, V(-3.6f, 2.8f, 3.2f), 0.5f, 0.9f, 2.0f, 0.22f);
    renderer_light(r, V(3.4f, 2.2f, -1.0f), 1.3f, 0.45f, 0.35f, 0.2f);
    carriage(r, t);
    table(r);
    dealer(r, g);
    if (g->scene != SCENE_MENU) { items(r, g); lamps(r, g); }
    shotgun(r, g);
    /* luminaria pendurada */
    r->material = MAT_METAL;
    cyl(r, V(0,4.7f,0.35f), V(swing,3.85f,0.35f), 0.012f, 0.012f, 0x302820);
    cyl(r, V(swing,3.88f,0.35f), V(swing,3.62f,0.35f), 0.07f, 0.34f, 0x2f6a58);
    r->material = MAT_GLOW;
    renderer_ellipsoid(r, V(swing,3.58f,0.35f), V(0.11f,0.08f,0.11f), 0xffdca0);
    r->material = MAT_MATTE;
    r->damage = g->damage_fx; r->flash = g->flash_fx*0.7f;
}
