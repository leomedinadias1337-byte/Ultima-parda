#include "engine.h"
#include <math.h>

#define V sg_v3
#define C(r,g,b) (((uint32_t)(r)<<16)|((uint32_t)(g)<<8)|(uint32_t)(b))

static void box(Renderer *r,float x,float y,float z,float sx,float sy,float sz,uint32_t c) {
    renderer_box(r,V(x,y,z),V(sx,sy,sz),c);
}
static void beam(Renderer *r,Vec3 a,Vec3 b,float radius,uint32_t c) {
    renderer_cylinder(r,a,b,radius,radius,c,5);
}
static void cone(Renderer *r,float x,float y,float z,float h,float radius,uint32_t c) {
    renderer_cylinder(r,V(x,y,z),V(x,y+h,z),radius,0.015f,c,7);
}
static float hashf(int n) {
    unsigned x=(unsigned)n*1664525u+1013904223u;
    x^=x>>16; x*=2246822519u; x^=x>>13;
    return (float)(x&65535u)/65535.0f;
}

static void pine(Renderer *r,float x,float z,float scale,int seed) {
    float h=5.2f+hashf(seed)*2.9f;
    float trunk=0.18f*scale;
    uint32_t bark=(seed&1)?0x342a24:0x403229;
    renderer_cylinder(r,V(x,0.0f,z),V(x,h*0.72f,z),trunk,trunk*0.54f,bark,6);
    /* Four overlapping, low-poly tiers give a readable conifer silhouette. */
    for(int k=0;k<4;k++) {
        float y=h*(0.22f+0.17f*k), hh=h*(0.43f-0.055f*k);
        float rad=scale*(1.55f-0.24f*k);
        uint32_t green=(k&1)?0x182a27:0x20332d;
        if((seed+k)%4==0) green=0x263b32;
        cone(r,x,y,z,hh,rad,green);
        /* Sparse lower boughs break the repeated cone pattern. */
        if(k<2) for(int b=0;b<2;b++) {
            float a=(float)b*3.14159f+(float)(seed%9)*0.11f;
            Vec3 p=V(x+cosf(a)*rad*0.25f,y+hh*0.30f,z+sinf(a)*rad*0.25f);
            Vec3 q=V(x+cosf(a)*rad*0.95f,y+hh*0.18f,z+sinf(a)*rad*0.95f);
            beam(r,p,q,0.055f*scale,green);
        }
    }
    renderer_shadow(r,x,z,0.55f*scale,0.55f*scale,0.42f);
    renderer_occluder(r,V(x,h*0.46f,z),h*0.22f);
}

static void grass_tuft(Renderer *r,float x,float z,float s,int seed) {
    uint32_t c=(seed&1)?0x2a3828:0x35412d;
    for(int i=0;i<3;i++) {
        float a=(float)i*2.094f+hashf(seed+i)*0.35f;
        Vec3 a0=V(x,0.02f,z), b=V(x+cosf(a)*s,0.18f*s,z+sinf(a)*s);
        Vec3 c0=V(x+cosf(a+0.55f)*s*0.45f,0.42f*s,z+sinf(a+0.55f)*s*0.45f);
        renderer_triangle(r,a0,b,c0,c);
    }
}

static void ground(Renderer *r) {
    /* Broad dark earth; the segmented track gives scale cues without texture assets. */
    renderer_quad(r,V(-52,0,-12),V(52,0,-12),V(52,0,82),V(-52,0,82),0x202821);
    for(int i=0;i<18;i++) {
        float z=-8.0f+i*3.2f;
        uint32_t c=(i&1)?0x353328:0x302f26;
        renderer_quad(r,V(-2.5f,0.018f,z),V(2.5f,0.018f,z),V(2.5f,0.018f,z+3.3f),V(-2.5f,0.018f,z+3.3f),c);
        renderer_quad(r,V(-2.5f,0.021f,z),V(-2.18f,0.021f,z),V(-2.18f,0.021f,z+3.3f),V(-2.5f,0.021f,z+3.3f),0x4a4537);
        renderer_quad(r,V(2.18f,0.021f,z),V(2.5f,0.021f,z),V(2.5f,0.021f,z+3.3f),V(2.18f,0.021f,z+3.3f),0x4a4537);
    }
    /* Mud shoulders, stones, and scattered grass. */
    for(int i=0;i<42;i++) {
        float z=-6.0f+hashf(i*7+1)*51.0f;
        float side=(i&1)?1.0f:-1.0f;
        float x=side*(3.0f+hashf(i*13+3)*7.8f);
        float s=0.10f+hashf(i*17+5)*0.22f;
        grass_tuft(r,x,z,s,i);
        if((i%5)==0) renderer_ellipsoid(r,V(x+0.25f,0.08f,z+0.3f),V(0.22f,0.10f,0.16f),0x34362d);
    }
}

static void forest(Renderer *r,const Game *g) {
    static const float lx[]={-6.0f,-9.3f,-5.5f,-12.0f,-7.1f,-10.5f,-5.8f,-8.3f,-12.5f,-6.4f,-9.4f,-5.3f,-11.0f,-7.6f,-12.0f,-6.0f,-9.8f,-5.4f};
    static const float rx[]={ 6.0f, 9.0f, 5.7f, 12.0f, 7.0f, 10.8f, 5.6f, 8.5f, 12.2f, 6.5f, 9.5f, 5.2f, 11.5f, 7.5f, 12.4f, 6.1f, 9.8f, 5.5f};
    for(int i=0;i<18;i++) {
        float z=-8.0f+i*3.0f+hashf(i+81)*1.6f;
        {
            float dlx=lx[i]-g->px, dlz=z-g->pz;
            if(dlx*dlx+dlz*dlz<1900.0f) pine(r,lx[i],z,0.82f+hashf(i+14)*0.48f,100+i);
        }
        if (!(rx[i]>4.4f && rx[i]<10.5f && z>16.0f && z<28.0f)) {
            float drx=rx[i]-g->px, drz=z+0.8f-g->pz;
            if(drx*drx+drz*drz<1900.0f) pine(r,rx[i],z+0.8f,0.86f+hashf(i+45)*0.52f,200+i);
        }
    }
    /* A few distant crowns sit beyond the road, framing the lookout. */
    for(int i=0;i<8;i++) {
        float x=-15.0f+i*4.2f;
        float z=48.0f+hashf(i+330)*7.0f;
        float dx=x-g->px, dz=z-g->pz;
        if(dx*dx+dz*dz<2300.0f) pine(r,x,z,0.95f+hashf(i+90)*0.5f,330+i);
    }
}

static void utility_poles(Renderer *r) {
    for(int i=0;i<5;i++) {
        float z=1.0f+i*9.2f;
        float x=(i&1)?-4.4f:4.4f;
        if(i==2) continue; /* Keep the service cabin facade unobstructed. */
        beam(r,V(x,0,z),V(x,5.6f,z),0.09f,0x342b22);
        beam(r,V(x-0.8f,5.2f,z),V(x+0.8f,5.2f,z),0.055f,0x4b4030);
        beam(r,V(x-0.65f,5.15f,z),V(x-0.65f,5.38f,z),0.03f,0x272725);
        beam(r,V(x+0.65f,5.15f,z),V(x+0.65f,5.38f,z),0.03f,0x272725);
    }
    /* Power line is represented by short dark segments to stay cheap on the software renderer. */
    for(int i=0;i<4;i++) {
        float z=4.0f+i*9.2f;
        beam(r,V(-4.4f,5.28f,z),V(-4.4f,5.28f,z+5.1f),0.012f,0x16191a);
        beam(r,V(4.4f,5.28f,z),V(4.4f,5.28f,z+5.1f),0.012f,0x16191a);
    }
}

static void truck(Renderer *r,float t) {
    (void)t;
    /* Original, generic forestry pickup; front points toward the access road. */
    box(r,-3.0f,0.78f,4.0f,2.25f,0.68f,3.8f,0x343a37);
    box(r,-3.0f,1.27f,4.2f,1.78f,0.94f,1.75f,0x252d2c);
    box(r,-3.0f,1.45f,3.45f,1.53f,0.53f,0.035f,0x52605f);
    box(r,-3.0f,1.42f,4.95f,1.53f,0.48f,0.035f,0x33403f);
    box(r,-3.0f,1.04f,5.78f,2.05f,0.18f,0.12f,0x77736a);
    for(int side=-1;side<=1;side+=2) {
        renderer_cylinder(r,V(-3.0f+side*1.05f,0.43f,3.0f),V(-3.0f+side*1.05f,0.43f,3.0f+0.34f),0.39f,0.39f,0x111314,10);
        renderer_cylinder(r,V(-3.0f+side*1.05f,0.43f,5.0f),V(-3.0f+side*1.05f,0.43f,5.34f),0.39f,0.39f,0x111314,10);
        box(r,-3.0f+side*1.14f,0.98f,3.0f,0.08f,0.31f,0.72f,0x69706a);
    }
    box(r,-3.73f,0.97f,2.08f,0.32f,0.16f,0.09f,0xd2c79b);
    box(r,-2.27f,0.97f,2.08f,0.32f,0.16f,0.09f,0xd2c79b);
    renderer_shadow(r,-3.0f,4.0f,2.0f,2.3f,0.55f);
}

static void cabin_exterior(Renderer *r,const Game *g) {
    const float left=3.72f, right=7.28f, front=19.78f, back=24.28f;
    const uint32_t wood_a=0x4a3828, wood_b=0x55402d, wood_c=0x604832;
    (void)g;

    /* Main timber shell. The front opening is deliberately wide enough for entry. */
    box(r,left,1.36f,22.02f,0.22f,2.72f,4.52f,0x453527);
    /* Right wall is split around the actual window opening. */
    box(r,right,1.36f,20.58f,0.22f,2.72f,1.60f,0x453527);
    box(r,right,1.36f,23.56f,0.22f,2.72f,1.44f,0x453527);
    box(r,right,0.64f,22.18f,0.22f,1.28f,1.25f,0x453527);
    box(r,right,2.50f,22.18f,0.22f,0.44f,1.25f,0x453527);
    box(r,5.50f,1.36f,back,3.78f,2.72f,0.22f,0x4a3929);
    box(r,4.18f,1.36f,front,0.92f,2.72f,0.22f,0x4a3929);
    box(r,6.82f,1.36f,front,0.92f,2.72f,0.22f,0x4a3929);

    /* Corner posts, door jambs and horizontal structural beams. */
    for(int ix=0;ix<2;ix++) for(int iz=0;iz<2;iz++)
        box(r,ix?right:left,1.42f,iz?back:front,0.22f,2.88f,0.22f,0x76553a);
    box(r,4.72f,1.42f,front,0.16f,2.82f,0.16f,0x78583b);
    box(r,6.28f,1.42f,front,0.16f,2.82f,0.16f,0x78583b);
    box(r,5.50f,2.66f,front,1.68f,0.18f,0.20f,0x78583b);
    box(r,5.50f,0.18f,front,1.68f,0.18f,0.20f,0x382b21);

    /* Weathered horizontal planks: small tone changes break the flat wall look. */
    for(int i=0;i<9;i++) {
        float y=0.30f+i*0.285f;
        uint32_t c=(i%3==0)?wood_c:((i&1)?wood_a:wood_b);
        box(r,left-0.12f,y,22.02f,0.055f,0.205f,4.36f,c);
        if(y<1.18f || y>2.42f) {
            box(r,right+0.12f,y,22.02f,0.055f,0.205f,4.36f,c);
        } else {
            box(r,right+0.12f,y,20.58f,0.055f,0.205f,1.52f,c);
            box(r,right+0.12f,y,23.56f,0.055f,0.205f,1.36f,c);
        }
        box(r,5.50f,y,back+0.12f,3.58f,0.205f,0.055f,c);
        box(r,4.18f,y,front-0.12f,0.82f,0.205f,0.055f,c);
        box(r,6.82f,y,front-0.12f,0.82f,0.205f,0.055f,c);
    }
    /* Exposed end-grain trim and sill beams. */
    box(r,5.50f,0.16f,22.02f,3.72f,0.18f,4.40f,0x30271f);
    box(r,5.50f,2.73f,22.02f,3.82f,0.18f,4.54f,0x382b22);

    /* Pitched two-slope roof with visible ridge and rafters. */
    renderer_quad(r,V(3.40f,2.83f,19.45f),V(7.60f,2.83f,19.45f),
                  V(7.60f,3.72f,22.02f),V(3.40f,3.72f,22.02f),0x302c25);
    renderer_quad(r,V(3.40f,3.72f,22.02f),V(7.60f,3.72f,22.02f),
                  V(7.60f,2.83f,24.58f),V(3.40f,2.83f,24.58f),0x292923);
    beam(r,V(3.36f,2.82f,19.45f),V(3.36f,3.70f,22.02f),0.075f,0x614a32);
    beam(r,V(7.64f,2.82f,19.45f),V(7.64f,3.70f,22.02f),0.075f,0x614a32);
    beam(r,V(3.36f,3.70f,22.02f),V(7.64f,3.70f,22.02f),0.085f,0x6c5134);
    beam(r,V(3.36f,2.82f,24.58f),V(3.36f,3.70f,22.02f),0.075f,0x59442f);
    beam(r,V(7.64f,2.82f,24.58f),V(7.64f,3.70f,22.02f),0.075f,0x59442f);
    for(int i=0;i<6;i++) {
        float x=3.65f+i*0.74f;
        beam(r,V(x,2.87f,19.55f),V(x,3.69f,22.02f),0.045f,0x58432f);
        beam(r,V(x,3.69f,22.02f),V(x,2.87f,24.48f),0.045f,0x58432f);
    }
    /* Gable ends close the roof volume without blocking the doorway. */
    renderer_triangle(r,V(3.84f,2.74f,19.66f),V(7.16f,2.74f,19.66f),V(5.50f,3.60f,19.66f),0x493727);
    renderer_triangle(r,V(3.84f,2.74f,24.16f),V(5.50f,3.60f,24.16f),V(7.16f,2.74f,24.16f),0x493727);

    /* The door is hinged open outward; the entrance stays physically clear. */
    renderer_quad(r,V(6.20f,0.12f,19.78f),V(6.20f,2.52f,19.78f),
                  V(6.14f,2.52f,18.88f),V(6.14f,0.12f,18.88f),0x59432f);
    for(int i=0;i<5;i++) {
        float y=0.34f+i*0.42f;
        beam(r,V(6.19f,y,19.72f),V(6.15f,y,18.94f),0.022f,(i&1)?0x765638:0x4b3828);
    }
    box(r,6.25f,0.55f,19.77f,0.045f,0.20f,0.07f,0x8b8068);
    box(r,6.25f,2.18f,19.77f,0.045f,0.20f,0.07f,0x8b8068);
    renderer_ellipsoid(r,V(6.13f,1.25f,19.18f),V(0.055f,0.055f,0.055f),0xb69a63);

    /* Side window with a timber frame, crossbars and cold dark glass. */
    box(r,right,1.78f,22.18f,0.035f,0.92f,1.20f,0x1c2b2b);
    beam(r,V(right+0.20f,1.28f,21.52f),V(right+0.20f,2.28f,21.52f),0.055f,0x856443);
    beam(r,V(right+0.20f,1.28f,22.84f),V(right+0.20f,2.28f,22.84f),0.055f,0x856443);
    beam(r,V(right+0.20f,1.28f,21.52f),V(right+0.20f,1.28f,22.84f),0.055f,0x856443);
    beam(r,V(right+0.20f,2.28f,21.52f),V(right+0.20f,2.28f,22.84f),0.055f,0x856443);
    beam(r,V(right+0.22f,1.28f,22.18f),V(right+0.22f,2.28f,22.18f),0.025f,0x775a3d);
    beam(r,V(right+0.22f,1.78f,21.52f),V(right+0.22f,1.78f,22.84f),0.025f,0x775a3d);
    if(!g->inside) renderer_light(r,V(7.65f,1.95f,22.18f),0.38f,0.25f,0.12f,0.85f);
    renderer_shadow(r,5.50f,22.02f,2.55f,2.65f,0.52f);
}

static void generator(Renderer *r,const Game *g) {
    uint32_t body=g->generator_on?0x465047:0x383e3b;
    box(r,7.8f,0.68f,24.0f,1.35f,1.1f,0.95f,body);
    box(r,7.8f,1.28f,24.0f,0.82f,0.12f,0.72f,0x232927);
    box(r,7.8f,0.83f,23.49f,0.78f,0.24f,0.035f,g->generator_on?0x8da06e:0x6a3028);
    for(int i=0;i<4;i++) box(r,7.48f+i*0.21f,0.84f,23.455f,0.06f,0.08f,0.02f,0x131716);
    renderer_cylinder(r,V(8.5f,1.12f,24.0f),V(8.5f,1.55f,24.0f),0.045f,0.035f,0x6c746a,6);
    if(g->generator_on) {
        r->material=MAT_GLOW;
        renderer_ellipsoid(r,V(7.8f,1.42f,23.47f),V(0.10f,0.08f,0.06f),0xd9c27c);
        r->material=MAT_MATTE;
    }
    renderer_shadow(r,7.8f,24.0f,1.0f,0.9f,0.5f);
}

static void tower(Renderer *r,const Game *g) {
    uint32_t metal=0x343a3a, brace=0x535951;
    float x0=-2.0f,x1=2.0f,z0=33.3f,z1=38.2f;
    float top=6.65f;
    beam(r,V(x0,0.0f,z0),V(x0,top,z0),0.12f,metal);
    beam(r,V(x1,0.0f,z0),V(x1,top,z0),0.12f,metal);
    beam(r,V(x0,0.0f,z1),V(x0,top,z1),0.12f,metal);
    beam(r,V(x1,0.0f,z1),V(x1,top,z1),0.12f,metal);
    for(int y=0;y<3;y++) {
        float h=1.0f+y*2.0f;
        beam(r,V(x0,h,z0),V(x1,h,z0),0.075f,brace);
        beam(r,V(x0,h,z1),V(x1,h,z1),0.075f,brace);
        beam(r,V(x0,h,z0),V(x0,h,z1),0.075f,brace);
        beam(r,V(x1,h,z0),V(x1,h,z1),0.075f,brace);
        beam(r,V(x0,h,z0),V(x1,h+1.8f,z1),0.045f,metal);
        beam(r,V(x1,h,z0),V(x0,h+1.8f,z1),0.045f,metal);
    }
    box(r,0.0f,6.55f,35.75f,5.2f,0.24f,6.0f,0x4c4639);
    /* Narrow stair/ladder, visible from the clearing. */
    beam(r,V(-0.65f,0.1f,33.3f),V(-0.65f,6.4f,34.0f),0.055f,0x555b58);
    beam(r,V(0.65f,0.1f,33.3f),V(0.65f,6.4f,34.0f),0.055f,0x555b58);
    for(int i=0;i<17;i++) {
        float y=0.35f+i*0.36f;
        beam(r,V(-0.65f,y,33.3f+(y/6.3f)*0.7f),V(0.65f,y,33.3f+(y/6.3f)*0.7f),0.035f,0x72756c);
    }
    /* Observation room is framed, not a solid block: preserve a clear view through the front openings. */
    box(r,0.0f,8.72f,36.35f,4.55f,0.18f,3.75f,0x262a29);
    box(r,-2.12f,7.65f,36.35f,0.16f,1.65f,3.3f,0x51483a);
    box(r,2.12f,7.65f,36.35f,0.16f,1.65f,3.3f,0x51483a);
    /* Front observation openings remain unobstructed for the view from the deck. */
    box(r,0.0f,7.68f,38.08f,3.4f,0.92f,0.04f,g->generator_on?0x817653:0x273237);
    if(g->generator_on) {
        r->material=MAT_GLOW;
        renderer_ellipsoid(r,V(0.0f,8.62f,36.35f),V(0.25f,0.17f,0.25f),0xe1cb8b);
        r->material=MAT_MATTE;
    }
    renderer_shadow(r,0.0f,35.75f,3.0f,3.5f,0.48f);
}

static void signpost(Renderer *r) {
    beam(r,V(-4.4f,0.0f,10.0f),V(-4.4f,2.0f,10.0f),0.09f,0x41352b);
    box(r,-4.4f,1.62f,10.0f,1.95f,0.56f,0.13f,0x554738);
    box(r,-4.4f,1.62f,9.91f,1.76f,0.39f,0.025f,0x202722);
}

static void distant_hills(Renderer *r) {
    /* Crude horizon ridges provide depth when the player looks between the pines. */
    renderer_triangle(r,V(-28,0,64),V(-18,13,64),V(-6,0,64),0x18211f);
    renderer_triangle(r,V(-12,0,66),V(1,16,66),V(13,0,66),0x1b2522);
    renderer_triangle(r,V(5,0,63),V(20,12,63),V(33,0,63),0x17211e);
    r->material=MAT_GLOW;
    renderer_ellipsoid(r,V(9.0f,17.0f,67.0f),V(1.25f,1.25f,0.5f),0x9a9a80);
    r->material=MAT_MATTE;
}

static void cabin_interior(Renderer *r,const Game *g) {
    static const uint32_t boards[6]={0x594632,0x614b36,0x51402e,0x6a5239,0x58432f,0x644b32};
    /* Floor and visible inner wall faces. All furniture stays inside the wall plane. */
    renderer_quad(r,V(3.86f,0.035f,19.92f),V(7.14f,0.035f,19.92f),
                  V(7.14f,0.035f,24.10f),V(3.86f,0.035f,24.10f),0x3b3328);
    box(r,3.82f,1.40f,22.02f,0.075f,2.72f,4.18f,0x493929);
    /* Matching inner-side window cutout; no pane or frame pierces the wall. */
    box(r,7.18f,1.40f,20.58f,0.075f,2.72f,1.44f,0x493929);
    box(r,7.18f,1.40f,23.58f,0.075f,2.72f,1.04f,0x493929);
    box(r,7.18f,0.64f,22.18f,0.075f,1.24f,1.20f,0x493929);
    box(r,7.18f,2.50f,22.18f,0.075f,0.44f,1.20f,0x493929);
    box(r,5.50f,1.40f,24.14f,3.28f,2.72f,0.075f,0x493929);
    box(r,4.18f,1.40f,19.88f,0.82f,2.72f,0.075f,0x493929);
    box(r,6.82f,1.40f,19.88f,0.82f,2.72f,0.075f,0x493929);

    /* Interior wall boards, joists and corner timbers. */
    for(int i=0;i<8;i++) {
        float y=0.28f+i*0.32f;
        uint32_t c=boards[i%6];
        box(r,3.765f,y,22.02f,0.035f,0.23f,4.02f,c);
        if(y<1.18f || y>2.42f) {
            box(r,7.235f,y,22.02f,0.035f,0.23f,4.02f,c);
        } else {
            box(r,7.235f,y,20.58f,0.035f,0.23f,1.42f,c);
            box(r,7.235f,y,23.58f,0.035f,0.23f,1.02f,c);
        }
        box(r,5.50f,y,24.085f,3.12f,0.23f,0.035f,boards[(i+2)%6]);
        box(r,4.18f,y,19.935f,0.78f,0.23f,0.035f,boards[(i+1)%6]);
        box(r,6.82f,y,19.935f,0.78f,0.23f,0.035f,boards[(i+3)%6]);
    }
    for(int ix=0;ix<2;ix++) for(int iz=0;iz<2;iz++)
        box(r,ix?7.04f:3.96f,1.42f,iz?23.92f:20.10f,0.14f,2.76f,0.14f,0x76583a);
    box(r,5.50f,2.77f,22.02f,3.12f,0.12f,4.10f,0x302921);
    for(int i=0;i<5;i++)
        beam(r,V(4.05f+i*0.72f,2.68f,20.08f),V(4.05f+i*0.72f,2.68f,23.96f),0.045f,0x76583a);

    /* Open front doorway, door stop and inner hinge plates. */
    box(r,4.72f,1.42f,19.90f,0.10f,2.76f,0.10f,0x7a5b3b);
    box(r,6.28f,1.42f,19.90f,0.10f,2.76f,0.10f,0x7a5b3b);
    box(r,5.50f,2.78f,19.90f,1.62f,0.12f,0.10f,0x765638);

    /* Side window from the inside, inset rather than protruding through the wall. */
    box(r,7.125f,1.78f,22.18f,0.025f,0.82f,1.12f,0x142126);
    beam(r,V(7.10f,1.31f,21.58f),V(7.10f,2.25f,21.58f),0.035f,0x806142);
    beam(r,V(7.10f,1.31f,22.78f),V(7.10f,2.25f,22.78f),0.035f,0x806142);
    beam(r,V(7.10f,1.31f,21.58f),V(7.10f,1.31f,22.78f),0.035f,0x806142);
    beam(r,V(7.10f,2.25f,21.58f),V(7.10f,2.25f,22.78f),0.035f,0x806142);

    /* Work table: top at y=1.02, four legs end on the floor. */
    box(r,5.48f,0.99f,23.08f,1.88f,0.13f,0.78f,0x60472f);
    for(int ix=-1;ix<=1;ix+=2) for(int iz=-1;iz<=1;iz+=2)
        box(r,5.48f+ix*0.78f,0.50f,23.08f+iz*0.29f,0.09f,0.90f,0.09f,0x443324);
    box(r,5.48f,0.55f,23.08f,1.58f,0.09f,0.58f,0x4e3a29);

    /* Chair sits beside the table, clear of the doorway, wall and table legs. */
    box(r,4.50f,0.57f,22.35f,0.62f,0.13f,0.60f,0x59412c);
    for(int ix=-1;ix<=1;ix+=2) for(int iz=-1;iz<=1;iz+=2)
        box(r,4.50f+ix*0.23f,0.30f,22.35f+iz*0.23f,0.07f,0.54f,0.07f,0x3e2f23);
    box(r,4.50f,1.04f,22.08f,0.62f,0.88f,0.12f,0x59412c);
    beam(r,V(4.22f,0.98f,22.11f),V(4.22f,0.68f,22.11f),0.035f,0x443324);
    beam(r,V(4.78f,0.98f,22.11f),V(4.78f,0.68f,22.11f),0.035f,0x443324);

    /* Radio firmly on the tabletop; controls face the player. */
    box(r,5.08f,1.27f,22.82f,0.72f,0.40f,0.42f,0x242b29);
    box(r,5.08f,1.29f,22.595f,0.54f,0.19f,0.025f,g->radio_read?0x71836b:0x56665e);
    for(int i=0;i<4;i++)
        renderer_ellipsoid(r,V(4.88f+i*0.13f,1.28f,22.565f),V(0.025f,0.025f,0.018f),0xb7a16d);
    beam(r,V(5.30f,1.47f,22.78f),V(5.37f,1.70f,22.78f),0.012f,0x8a8b7c);

    /* Oil lamp on the opposite side of the table, with a restrained warm pool. */
    renderer_cylinder(r,V(6.12f,1.07f,23.08f),V(6.12f,1.16f,23.08f),0.13f,0.13f,0x73563a,8);
    renderer_cylinder(r,V(6.12f,1.15f,23.08f),V(6.12f,1.51f,23.08f),0.025f,0.025f,0x806b4c,6);
    renderer_cylinder(r,V(6.12f,1.50f,23.08f),V(6.12f,1.70f,23.08f),0.15f,0.045f,0x9a8050,8);
    r->material=MAT_GLOW;
    renderer_ellipsoid(r,V(6.12f,1.60f,23.08f),V(0.055f,0.085f,0.055f),0xe5b866);
    r->material=MAT_MATTE;
    renderer_light(r,V(6.12f,1.66f,23.08f),0.95f,0.60f,0.30f,0.78f);

    /* Practical wall shelf and paper/map props, all kept below ceiling height. */
    box(r,6.25f,2.05f,23.93f,1.15f,0.10f,0.16f,0x62492f);
    box(r,6.25f,2.32f,23.93f,0.92f,0.40f,0.12f,0x4a3928);
    box(r,5.48f,1.07f,23.02f,0.72f,0.018f,0.48f,0xb5a77e);
    renderer_shadow(r,5.48f,23.08f,1.08f,0.60f,0.42f);
}

static void tower_interior(Renderer *r,const Game *g) {
    /* The player stands on a narrow observation deck; the windows overlook the tree line. */
    box(r,0.0f,6.55f,36.2f,4.3f,0.16f,4.8f,0x51483a);
    box(r,0.0f,8.95f,36.2f,4.4f,0.14f,4.9f,0x292b29);
    box(r,-2.12f,7.75f,36.2f,0.12f,2.4f,4.8f,0x52483a);
    box(r,2.12f,7.75f,36.2f,0.12f,2.4f,4.8f,0x52483a);
    box(r,0.0f,7.75f,38.55f,4.25f,2.4f,0.12f,0x534938);
    /* Open observation windows: frames define the openings, distant geometry remains visible. */
    beam(r,V(-2.0f,7.00f,33.84f),V(2.0f,7.00f,33.84f),0.045f,0x675943);
    beam(r,V(-2.0f,8.47f,33.84f),V(2.0f,8.47f,33.84f),0.045f,0x675943);
    beam(r,V(-2.0f,7.00f,33.84f),V(-2.0f,8.47f,33.84f),0.045f,0x675943);
    beam(r,V(2.0f,7.00f,33.84f),V(2.0f,8.47f,33.84f),0.045f,0x675943);
    box(r,0.0f,7.75f,38.47f,4.0f,1.55f,0.06f,0x1d2d30);
    box(r,0.0f,7.10f,37.40f,1.8f,0.18f,0.75f,0x45382b);
    box(r,0.0f,7.46f,37.43f,0.86f,0.46f,0.42f,0x272b2a);
    box(r,0.0f,7.49f,37.20f,0.62f,0.24f,0.025f,g->tower_checked?0x8c9c7b:0x4a5c57);
    /* Busy but believable lookout workspace: practical ranger equipment, not VFX. */
    box(r,-1.35f,7.18f,37.30f,0.72f,0.12f,0.55f,0x5b4935); /* side desk */
    box(r,-1.58f,7.42f,37.15f,0.24f,0.34f,0.28f,0x292e2c); /* radio */
    box(r,-1.58f,7.63f,37.12f,0.12f,0.06f,0.08f,0xb18b55);
    beam(r,V(-1.58f,7.60f,37.10f),V(-1.48f,7.95f,37.10f),0.012f,0x77766b);
    box(r,1.28f,7.18f,37.28f,0.88f,0.10f,0.62f,0x51402f); /* map table */
    box(r,1.28f,7.245f,37.28f,0.64f,0.012f,0.42f,0xb4a17a);
    box(r,1.28f,7.26f,37.28f,0.48f,0.014f,0.28f,0x697b62); /* folded map */
    box(r,-1.78f,8.05f,38.42f,0.42f,0.46f,0.035f,0x6a5238); /* wall cabinet */
    box(r,-1.78f,8.05f,38.395f,0.34f,0.36f,0.02f,0x343a34);
    box(r,1.68f,8.02f,38.42f,0.42f,0.48f,0.035f,0x6a5238);
    box(r,1.68f,8.02f,38.395f,0.34f,0.38f,0.02f,0x39423a);
    box(r,0.0f,8.40f,38.40f,1.45f,0.42f,0.035f,0x594936); /* notice board */
    box(r,0.0f,8.40f,38.375f,1.30f,0.30f,0.018f,0x9a8967);
    for(int i=0;i<4;i++) box(r,-0.45f+i*0.30f,8.40f,38.35f,0.16f,0.20f,0.012f,(i&1)?0x596b57:0x8a7757);
    box(r,0.82f,6.95f,36.95f,0.48f,0.16f,0.42f,0x3e3930); /* stool */
    beam(r,V(0.65f,6.85f,36.80f),V(0.65f,6.55f,36.80f),0.035f,0x393a35);
    beam(r,V(0.99f,6.85f,36.80f),V(0.99f,6.55f,36.80f),0.035f,0x393a35);
}

static void figure(Renderer *r,const Game *g) {
    if(!g->saw_figure || g->inside) return;
    float pulse=1.0f+0.04f*sinf(g->elapsed*4.0f);
    uint32_t dark=0x090d0c;
    renderer_ellipsoid(r,V(2.8f,1.72f,15.0f),V(0.25f*pulse,0.29f,0.22f),dark);
    box(r,2.8f,1.12f,15.0f,0.55f,1.05f,0.30f,dark);
    beam(r,V(2.62f,0.82f,15.0f),V(2.56f,0.10f,15.1f),0.11f,dark);
    beam(r,V(2.98f,0.82f,15.0f),V(3.02f,0.10f,15.1f),0.11f,dark);
    beam(r,V(2.55f,1.36f,15.0f),V(2.26f,0.75f,15.15f),0.09f,dark);
    beam(r,V(3.05f,1.36f,15.0f),V(3.35f,0.75f,15.15f),0.09f,dark);
    renderer_occluder(r,V(2.8f,1.0f,15.0f),0.35f);
}

void world_render(Renderer *r,const Game *g) {
    float t=g->elapsed;
    float bob=(g->scene==SCENE_PLAY && !g->paused)?sinf(g->walk_phase*2.0f)*0.025f:0.0f;
    float sway=(g->scene==SCENE_PLAY && !g->paused)?sinf(t*0.73f)*0.012f:0.0f;
    Vec3 cam=V(g->px+sway,g->py+bob,g->pz);
    float scene_yaw=g->yaw, scene_pitch=g->pitch;
    if(g->scene==SCENE_END && g->timer<2.7f) {
        /* A short authored first-person departure, not a vehicle simulator. */
        cam=V(-3.0f,1.72f,4.6f-g->timer*4.4f);
        scene_yaw=PI_F;
        scene_pitch=-0.025f;
    }
    renderer_begin(r,cam,scene_yaw,scene_pitch);
    r->shadow_y=0.0f;
    ground(r);
    distant_hills(r);
    forest(r,g);
    utility_poles(r);
    signpost(r);
    if(g->scene!=SCENE_END) truck(r,t);
    cabin_exterior(r,g);
    generator(r,g);
    tower(r,g);
    if(g->inside) cabin_interior(r,g);
    if(g->on_tower) tower_interior(r,g);
    figure(r,g);
    if(g->scene==SCENE_END && g->timer<2.7f) {
        /* Low-poly dashboard and steering wheel frame the final road view. */
        box(r,-3.0f,0.74f,cam.z-0.78f,2.35f,0.55f,0.86f,0x202725);
        box(r,-3.0f,1.02f,cam.z-0.40f,1.80f,0.08f,0.14f,0x53534b);
        renderer_cylinder(r,V(-3.0f,1.23f,cam.z-0.24f),V(-3.0f,1.30f,cam.z-0.34f),0.34f,0.34f,0x242a28,10);
        box(r,-3.0f,1.40f,cam.z-0.52f,0.78f,0.05f,0.28f,0x101817);
    }

    /* Moon fill, flashlight, warm windows and optional tower beacon. */
    renderer_light(r,V(-7.0f,15.0f,28.0f),0.55f,0.62f,0.72f,0.012f);
    if(g->scene==SCENE_PLAY && g->flashlight) {
        float cp=cosf(g->pitch), sp=sinf(g->pitch);
        float fx=sinf(g->yaw)*cp, fy=sp, fz=cosf(g->yaw)*cp;
        renderer_spot(r,V(g->px+fx*0.38f,g->py-0.08f+fy*0.38f,g->pz+fz*0.38f),
                      V(fx,fy,fz),8.2f,7.2f,5.9f,0.48f,0.994f,0.975f);
    }
    if(g->scare_flash>0.0f) renderer_light(r,V(g->px,g->py,g->pz+1.0f),0.30f,0.02f,0.015f,0.45f);
    r->damage=0.0f;
    r->flash=sg_clampf(g->scare_flash*0.55f,0.0f,0.35f);
}
