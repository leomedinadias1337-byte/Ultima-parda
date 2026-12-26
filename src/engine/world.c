#include "engine.h"
#include "forest_assets.h"
#include <math.h>
#include <stdint.h>

#define V sg_v3
static void box(Renderer *r,float x,float y,float z,float sx,float sy,float sz,uint32_t c) {
    renderer_box(r,V(x,y,z),V(sx,sy,sz),c);
}
static void cyl(Renderer *r,Vec3 a,Vec3 b,float ra,float rb,uint32_t c,int sides) {
    renderer_cylinder(r,a,b,ra,rb,c,sides);
}

static void pine(Renderer *r,float x,float z,float h,float scale,uint32_t shade) {
    float sway=sinf(x*3.1f+z*1.7f)*0.08f;
    cyl(r,V(x,0.0f,z),V(x+sway,h*0.72f,z),0.19f*scale,0.105f*scale,0x30291f,7);
    cyl(r,V(x, h*0.22f,z),V(x+sway*0.5f,h*0.75f,z),1.10f*scale,0.015f,shade,7);
    cyl(r,V(x, h*0.40f,z),V(x+sway,h*0.91f,z),0.82f*scale,0.012f,shade==0x172a22?0x20372a:0x1b3027,7);
    cyl(r,V(x, h*0.60f,z),V(x+sway,h,z),0.56f*scale,0.010f,0x263a2d,7);
}

static void broad_tree(Renderer *r,float x,float z,float h,float s) {
    cyl(r,V(x,0,z),V(x,h*0.66f,z),0.22f*s,0.11f*s,0x332b21,7);
    renderer_ellipsoid(r,V(x,h*0.72f,z),V(1.0f*s,0.88f*s,0.94f*s),0x1d3028);
    renderer_ellipsoid(r,V(x-0.42f*s,h*0.62f,z+0.12f*s),V(0.62f*s,0.66f*s,0.65f*s),0x20372b);
    renderer_ellipsoid(r,V(x+0.40f*s,h*0.64f,z-0.16f*s),V(0.61f*s,0.62f*s,0.70f*s),0x172a22);
}

static void forest(Renderer *r) {
    static const float tx[]={-4.2f,4.0f,-5.8f,5.6f,-3.4f,3.5f,-6.8f,6.6f,-4.9f,5.0f,-3.8f,3.9f,-7.5f,7.3f,-4.6f,4.5f,-6.2f,6.0f,-3.5f,3.6f,-5.3f,5.4f,-7.0f,7.0f};
    static const float tz[]={-3.2f,-2.0f,1.0f,0.4f,4.0f,5.1f,5.4f,6.7f,8.3f,8.8f,11.2f,10.5f,12.5f,13.8f,15.1f,15.4f,18.0f,18.8f,20.5f,20.0f,22.7f,22.1f,24.5f,24.0f};
    for(int i=0;i<24;i++) {
        float sc=0.82f+(float)((i*7)%6)*0.10f;
        if(i%5==0) broad_tree(r,tx[i],tz[i],5.8f*sc,sc);
        else pine(r,tx[i],tz[i],5.6f*sc,sc,(i%3==0)?0x172a22:0x1d3227);
    }
    /* Converted GLB meshes from the provided AmiPolyGon forest pack. */
    forest_asset_pine_tree(r,-5.15f,0.0f,3.7f,5.7f,0.18f);
    forest_asset_pine_tree(r, 5.35f,0.0f,6.2f,5.9f,-0.24f);
    forest_asset_pine_tree(r,-5.45f,0.0f,18.7f,5.6f,0.10f);
    forest_asset_pine_tree(r, 5.65f,0.0f,20.1f,5.8f,-0.12f);
    forest_asset_broad_tree(r,-4.55f,0.0f,9.6f,3.7f,0.30f);
    forest_asset_broad_tree(r, 4.65f,0.0f,14.9f,3.9f,-0.20f);
    forest_asset_dead_tree(r,-7.1f,0.0f,12.8f,4.2f,0.0f);
    forest_asset_dead_tree(r, 7.0f,0.0f,7.5f,4.0f,0.0f);
    /* distant black tree wall, framing the path without closing the playable route */
    for(int i=0;i<9;i++) {
        float x=-10.0f+(float)i*2.5f;
        pine(r,x,27.0f+(i%2)*1.1f,7.5f,1.3f,0x111d18);
    }
}

static void ranger_cabin(Renderer *r) {
    /* Small timber cabin with an open doorway facing the trail. */
    box(r,0.0f,-0.12f,-2.00f,5.0f,0.24f,6.25f,0x393d35);
    box(r,-2.48f,1.38f,-2.00f,0.18f,2.85f,6.25f,0x3e4037);
    box(r, 2.48f,1.38f,-2.00f,0.18f,2.85f,6.25f,0x343a34);
    box(r,0.0f,1.38f,-5.12f,5.0f,2.85f,0.18f,0x3c4038);
    box(r,-1.78f,1.38f,1.10f,1.42f,2.85f,0.18f,0x343a33);
    box(r, 1.78f,1.38f,1.10f,1.42f,2.85f,0.18f,0x343a33);
    box(r,0.0f,2.94f,-2.0f,5.45f,0.18f,6.65f,0x252d28);
    /* exposed beams and a dim overhead lamp */
    for(int i=0;i<4;i++) box(r,-2.2f+(float)i*1.45f,2.76f,-4.7f,0.09f,0.16f,5.7f,0x252820);
    box(r,0.0f,2.48f,-0.10f,0.38f,0.10f,0.32f,0x8a8062);
    r->material=MAT_GLOW; box(r,0.0f,2.40f,-0.10f,0.18f,0.06f,0.18f,0xc4a36a); r->material=MAT_MATTE;
    /* work desk, radio and loose papers */
    box(r,0.0f,0.70f,-1.10f,2.25f,0.16f,0.86f,0x4c4031);
    for(int x=-1;x<=1;x+=2) for(int z=-1;z<=1;z+=2)
        box(r,(float)x*0.92f,0.34f,-1.10f+(float)z*0.31f,0.10f,0.62f,0.10f,0x332d24);
    box(r,0.0f,0.84f,-1.12f,0.63f,0.18f,0.43f,0x252b29);
    box(r,0.0f,0.96f,-1.12f,0.44f,0.07f,0.24f,0x11191a);
    r->material=MAT_GLOW; box(r,-0.13f,0.97f,-1.245f,0.045f,0.025f,0.012f,0x789b83); box(r,0.13f,0.97f,-1.245f,0.035f,0.025f,0.012f,0x9a493e); r->material=MAT_MATTE;
    forest_asset_flashlight(r,0.78f,0.91f,-1.08f,0.22f,0.0f);
    box(r,-1.70f,0.70f,0.72f,0.56f,1.02f,0.38f,0x4b5047);
    box(r,-1.70f,1.12f,0.51f,0.42f,0.13f,0.035f,0x202824);
    /* cot and wall shelf */
    box(r,1.55f,0.32f,-3.35f,1.35f,0.18f,2.15f,0x3d443e);
    box(r,1.55f,0.47f,-3.35f,1.28f,0.16f,2.06f,0x596257);
    box(r,1.60f,1.82f,-4.90f,1.30f,0.12f,0.18f,0x514334);
}

static void path_and_clearing(Renderer *r,float t) {
    box(r,0.0f,-0.30f,8.2f,23.0f,0.40f,37.0f,0x17201b);
    box(r,0.0f,-0.055f,9.1f,2.05f,0.11f,19.2f,0x34352d);
    /* irregular stones along the trail */
    for(int i=0;i<12;i++) {
        float z=2.8f+(float)i*1.48f;
        float x=((i%2)?-0.76f:0.70f)+sinf((float)i*1.7f)*0.16f;
        renderer_ellipsoid(r,V(x,-0.005f,z),V(0.20f,0.06f,0.29f),(i%3)?0x55564b:0x464a40);
    }
    /* campsite clearing: trampled earth and scattered stones */
    box(r,0.0f,-0.075f,13.0f,6.8f,0.10f,6.7f,0x302e27);
    for(int i=0;i<9;i++) {
        float a=(float)i*0.6981f;
        float x=cosf(a)*2.15f, z=13.0f+sinf(a)*2.05f;
        renderer_ellipsoid(r,V(x,0.0f,z),V(0.22f,0.075f,0.27f),0x55564b);
    }
    (void)t;
}

static void campsite(Renderer *r,float t) {
    (void)t;
    /* Original GLB props from the supplied camp-it pack, converted to static C meshes. */
    forest_asset_tent(r,-1.78f,0.04f,12.45f,0.68f,0.0f);
    forest_asset_campfire(r,0.24f,0.02f,13.02f,0.48f,0.0f);
    forest_asset_chair(r,1.34f,0.02f,12.35f,0.78f,0.0f);
    forest_asset_backpack(r,2.16f,0.02f,12.20f,0.64f,0.0f);
}

static void relay_station(Renderer *r,float t,bool active) {
    /* Homemade repeater mast and maintenance generator. */
    box(r,2.22f,0.54f,14.18f,0.96f,0.95f,0.78f,0x3b4540);
    box(r,2.22f,1.06f,14.18f,0.78f,0.13f,0.64f,0x252e2a);
    box(r,2.22f,0.55f,13.76f,0.60f,0.42f,0.04f,0x17201e);
    for(int i=0;i<5;i++) box(r,2.02f+(float)i*0.10f,0.56f,13.735f,0.035f,0.30f,0.018f,0x68746b);
    r->material=MAT_GLOW;
    box(r,2.42f,0.86f,13.72f,0.07f,0.07f,0.025f,active?0x73b28a:0x9b3f35);
    r->material=MAT_MATTE;
    cyl(r,V(0.05f,0.0f,17.5f),V(0.05f,5.5f,17.5f),0.065f,0.035f,0x454b44,8);
    cyl(r,V(-0.95f,4.25f,17.5f),V(1.05f,4.25f,17.5f),0.035f,0.035f,0x525951,8);
    cyl(r,V(-0.58f,3.65f,17.5f),V(0.68f,3.65f,17.5f),0.025f,0.025f,0x414a43,8);
    r->material=MAT_GLOW;
    float blink=active?(0.65f+0.35f*sinf(t*4.0f)):0.15f;
    renderer_ellipsoid(r,V(0.05f,5.58f,17.5f),V(0.11f,0.12f,0.11f),active?(blink>0.5f?0xb94a3b:0x54251f):0x38201d);
    r->material=MAT_MATTE;
}

static void apparition(Renderer *r,const Game *g) {
    if(!g->ghost_visible) return;
    float pulse=0.5f+0.5f*sinf(g->elapsed*3.1f);
    float x=g->power_restored?-0.55f:-0.72f;
    float z=g->power_restored?5.2f:14.35f;
    uint32_t shade=pulse>0.45f?0x1b211f:0x101513;
    renderer_occluder(r,V(x,1.15f,z),0.40f);
    renderer_ellipsoid(r,V(x,1.20f,z),V(0.23f,0.67f,0.17f),shade);
    renderer_ellipsoid(r,V(x,1.99f,z),V(0.19f,0.25f,0.17f),0x070a09);
    cyl(r,V(x-0.17f,1.58f,z),V(x-0.29f,0.72f,z+0.05f),0.065f,0.035f,shade,6);
    cyl(r,V(x+0.17f,1.58f,z),V(x+0.30f,0.76f,z-0.05f),0.065f,0.035f,shade,6);
    cyl(r,V(x-0.08f,0.72f,z),V(x-0.10f,0.05f,z+0.06f),0.075f,0.040f,shade,6);
    cyl(r,V(x+0.08f,0.72f,z),V(x+0.10f,0.05f,z-0.06f),0.075f,0.040f,shade,6);
    r->material=MAT_GLOW;
    renderer_ellipsoid(r,V(x-0.065f,2.00f,z-0.145f),V(0.014f,0.010f,0.008f),0x816052);
    renderer_ellipsoid(r,V(x+0.065f,2.00f,z-0.145f),V(0.014f,0.010f,0.008f),0x816052);
    r->material=MAT_MATTE;
}

void world_render(Renderer *r,const Game *g) {
    float t=g->elapsed;
    float flicker=g->flicker_timer>0.0f?((fmodf(t*19.0f,1.0f)<0.12f)?0.20f:0.82f):1.0f;
    float bob=g->scene==SCENE_PLAY?sinf(t*7.2f)*0.012f:0.0f;
    Vec3 cam=g->player; cam.y+=bob;
    float yaw=g->yaw,pitch=g->pitch;
    if(g->scene!=SCENE_PLAY) { cam=V(0.0f,1.62f,-2.55f); yaw=0.0f; pitch=-0.02f; }
    renderer_begin(r,cam,yaw,pitch); r->shadow_y=0.08f;
    renderer_light(r,V(0.0f,2.35f,-0.10f),0.52f*flicker,0.58f*flicker,0.48f*flicker,0.22f);
    renderer_light(r,V(0.2f,2.0f,13.0f),0.82f,0.39f,0.16f,0.17f);
    renderer_light(r,V(0.0f,3.0f,18.0f),g->power_restored?0.28f:0.08f,0.38f,0.46f,0.12f);
    if(g->flashlight_on&&g->flashlight_battery>0.0f&&g->scene==SCENE_PLAY) {
        float fx=sinf(yaw),fz=cosf(yaw),power=g->flashlight_battery<15.0f?0.65f:1.0f;
        renderer_light(r,V(cam.x+fx*0.46f,cam.y-0.12f,cam.z+fz*0.46f),1.72f*power,1.62f*power,1.38f*power,0.62f);
    }
    path_and_clearing(r,t);
    forest(r);
    ranger_cabin(r);
    campsite(r,t);
    relay_station(r,t,g->power_restored);
    apparition(r,g);
    r->damage=g->damage_fx; r->flash=g->flash_fx;
}
