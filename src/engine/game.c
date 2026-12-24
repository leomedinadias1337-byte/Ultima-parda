#include "engine.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

#define WORLD_MIN_X -13.0f
#define WORLD_MAX_X  13.0f
#define WORLD_MIN_Z -5.0f
#define WORLD_MAX_Z  47.0f

enum { TARGET_NONE = 0, TARGET_TRUCK, TARGET_CABIN, TARGET_RADIO, TARGET_EXIT,
       TARGET_GENERATOR, TARGET_TOWER, TARGET_TOWER_RADIO, TARGET_LADDER };

static float dist2(float ax, float az, float bx, float bz) {
    float x = ax - bx, z = az - bz;
    return x*x + z*z;
}
static void radio_cue(void) {
    /* Narrative information is now carried by scene design and audio, never HUD text. */
    audio_trigger(SFX_RADIO);
}
static bool pressed_ok(const InputState *in) {
    return in->pad_a || in->pressed[KEY_E] || in->pressed[KEY_ENTER] || in->pressed[KEY_SPACE];
}
static bool pressed_back(const InputState *in) {
    return in->pad_b || in->pad_start || in->pressed[KEY_ESCAPE] || in->pressed[KEY_Q];
}
void game_init(Game *g) {
    if (!g) return;
    memset(g, 0, sizeof(*g));
    g->scene = SCENE_MENU;
    g->rng = 0x6d2b79f5u;
    g->flashlight = true;
    g->px = 0.0f; g->py = 1.66f; g->pz = -2.0f;
    g->yaw = 0.0f; g->pitch = -0.035f;
}

void game_start(Game *g) {
    if (!g) return;
    g->scene = SCENE_PLAY;
    g->elapsed = 0.0f; g->timer = 0.0f;
    g->px = 0.0f; g->py = 1.66f; g->pz = -2.0f;
    g->yaw = 0.0f; g->pitch = -0.035f;
    g->walk_phase = 0.0f; g->step_timer = 0.0f;
    g->scare_flash = 0.0f;
    g->threat_timer = -1.0f; g->ambience_timer = 0.2f; g->fade = 0.0f;
    g->objective = 0; g->interaction_target = TARGET_NONE;
    g->paused = false; g->map_open = false; g->flashlight = true; g->inside = false; g->on_tower = false;
    g->truck_checked = false; g->radio_read = false; g->generator_on = false;
    g->tower_checked = false; g->saw_figure = false; g->final_sequence = false;
    g->quit_requested = false;
    radio_cue();
}

static void enter_cabin(Game *g) {
    g->inside = true;
    g->px = 5.5f; g->py = 1.62f; g->pz = 21.2f;
    g->yaw = 0.0f; g->pitch = 0.0f;
    radio_cue();
}
static void leave_cabin(Game *g) {
    g->inside = false;
    g->px = 5.5f; g->py = 1.66f; g->pz = 19.5f;
    g->yaw = 3.1415926f; g->pitch = 0.0f;
    radio_cue();
}
static void climb_tower(Game *g) {
    g->on_tower = true;
    g->px = 0.0f; g->py = 7.5f; g->pz = 35.6f;
    g->yaw = PI_F; g->pitch = 0.0f;
    radio_cue();
}
static void descend_tower(Game *g) {
    g->on_tower = false;
    g->px = 0.0f; g->py = 1.66f; g->pz = 33.0f;
    g->yaw = 3.1415926f; g->pitch = 0.0f;
    radio_cue();
}

static void do_interact(Game *g, int target) {
    switch (target) {
    case TARGET_TRUCK:
        if (!g->truck_checked && g->objective == 0) {
            g->truck_checked = true; g->objective = 1;
            radio_cue();
            audio_trigger(SFX_ITEM);
        } else if (g->objective == 4 && g->tower_checked) {
            g->final_sequence = true; g->scene = SCENE_END; g->timer = 0.0f;
            g->fade = 0.0f; audio_trigger(SFX_LOSE);
        } else radio_cue();
        break;
    case TARGET_CABIN:
        if (g->objective >= 1 && !g->inside) enter_cabin(g);
        else if (g->objective == 0) radio_cue();
        break;
    case TARGET_RADIO:
        if (!g->radio_read) {
            g->radio_read = true; g->objective = 2;
            radio_cue();
            audio_trigger(SFX_ITEM);
        } else radio_cue();
        break;
    case TARGET_EXIT:
        if (g->inside) leave_cabin(g);
        break;
    case TARGET_GENERATOR:
        if (!g->radio_read) radio_cue();
        else if (!g->generator_on) {
            g->generator_on = true; g->objective = 3;
            radio_cue();
            audio_trigger(SFX_WIN);
        } else radio_cue();
        break;
    case TARGET_TOWER:
        if (!g->generator_on) radio_cue();
        else climb_tower(g);
        break;
    case TARGET_TOWER_RADIO:
        if (!g->tower_checked) {
            g->tower_checked = true; g->objective = 4;
            g->threat_timer = 4.0f;
            g->yaw = PI_F; g->pitch = -0.18f;
            radio_cue();
            audio_trigger(SFX_HURT);
        } else radio_cue();
        break;
    case TARGET_LADDER:
        if (g->on_tower) descend_tower(g);
        break;
    default: break;
    }
}

static int interaction_for(const Game *g) {
    float best = 99999.0f;
    int target = TARGET_NONE;
    if (g->inside) {
        float d = dist2(g->px, g->pz, 5.5f, 23.1f);
        if (d < 2.2f*2.2f) { best = d; target = TARGET_RADIO; }
        d = dist2(g->px, g->pz, 5.5f, 20.55f);
        if (d < 1.25f*1.25f && d < best) { best = d; target = TARGET_EXIT; }
        return target;
    }
    if (g->on_tower) {
        float d = dist2(g->px, g->pz, 0.0f, 36.1f);
        if (d < 2.1f*2.1f) { best = d; target = TARGET_TOWER_RADIO; }
        d = dist2(g->px, g->pz, 0.0f, 33.8f);
        if (d < 1.55f*1.55f && d < best) target = TARGET_LADDER;
        return target;
    }
    struct Point { float x,z,r; int t; } p[] = {
        {-3.0f,4.0f,2.7f,TARGET_TRUCK}, {5.5f,19.5f,2.8f,TARGET_CABIN},
        {7.8f,24.0f,2.6f,TARGET_GENERATOR}, {0.0f,34.0f,2.5f,TARGET_TOWER}
    };
    for (unsigned i=0;i<sizeof(p)/sizeof(p[0]);i++) {
        float d=dist2(g->px,g->pz,p[i].x,p[i].z);
        if(d<p[i].r*p[i].r && d<best) { best=d; target=p[i].t; }
    }
    return target;
}

static bool blocked(float x, float z, const Game *g) {
    /* Camera radius stays inside the walkable room, clear of every wall plane. */
    if (g->inside) return x < 4.10f || x > 6.90f || z < 20.42f || z > 23.82f;
    if (g->on_tower) return x < -1.25f || x > 1.25f || z < 33.0f || z > 37.5f;
    /* Buildings and equipment are simple collision volumes; trees are kept off the trail. */
    if (fabsf(x-5.5f)<1.45f && z>20.0f && z<24.6f) return true;
    if (fabsf(x-7.8f)<0.9f && fabsf(z-24.0f)<0.8f) return true;
    if (fabsf(x)<0.65f && z>34.8f && z<38.0f) return true;
    if (fabsf(x+3.0f)<1.25f && z>2.8f && z<5.4f) return true;
    return false;
}

void game_update(Game *g, const InputState *in, float dt) {
    if (!g || !in) return;
    dt = sg_clampf(dt, 0.0f, 0.05f);
    if (g->scene == SCENE_PLAY) {
        if (g->map_open) {
            if (in->pressed[KEY_M] || in->pressed[KEY_B] || in->pad_y || in->pad_b) {
                g->map_open = false;
                audio_trigger(SFX_CLICK);
            }
            return; /* Freeze clocks, threat timers, ambience and player motion. */
        }
        if (in->pressed[KEY_M] || in->pad_y) {
            g->map_open = true;
            audio_trigger(SFX_CLICK);
            return;
        }
    }
    g->elapsed += dt;
    g->scare_flash = fmaxf(0.0f,g->scare_flash-dt*1.8f);
    if (g->threat_timer >= 0.0f) {
        g->threat_timer -= dt;
        if (g->threat_timer < 0.0f && !g->saw_figure) {
            g->saw_figure = true;
            radio_cue();
            g->scare_flash = 0.45f;
        }
    }
    g->ambience_timer -= dt;
    if (g->scene == SCENE_PLAY && g->ambience_timer <= 0.0f) {
        audio_trigger(SFX_WIND);
        g->ambience_timer = 1.25f;
    }

    if (g->scene == SCENE_MENU) {
        if (in->pressed[KEY_UP] || in->pressed[KEY_W] || in->nav_up) g->menu_selection = (g->menu_selection+2)%3;
        if (in->pressed[KEY_DOWN] || in->pressed[KEY_S] || in->nav_down) g->menu_selection = (g->menu_selection+1)%3;
        if (pressed_ok(in)) {
            audio_trigger(SFX_UI);
            if (g->menu_selection == 0) game_start(g);
            else if (g->menu_selection == 1) g->scene = SCENE_HELP;
            else g->quit_requested = true;
        }
        if (pressed_back(in)) g->quit_requested = true;
        return;
    }
    if (g->scene == SCENE_HELP) {
        if (pressed_ok(in) || pressed_back(in)) { g->scene = SCENE_MENU; audio_trigger(SFX_CLICK); }
        return;
    }
    if (g->scene == SCENE_END) {
        g->timer += dt;
        if (g->timer > 5.5f) g->fade = sg_clampf(g->fade+dt*0.35f,0.0f,1.0f);
        if (g->timer > 7.0f && (pressed_ok(in) || pressed_back(in))) { g->scene=SCENE_MENU; g->timer=0; }
        return;
    }

    if (pressed_back(in)) {
        if (g->paused) g->paused = false;
        else g->paused = true;
        audio_trigger(SFX_CLICK);
        return;
    }
    if (g->paused) {
        if (pressed_ok(in)) { g->paused=false; audio_trigger(SFX_UI); }
        return;
    }
    if (in->pad_x || in->pressed[KEY_F]) { g->flashlight = !g->flashlight; audio_trigger(SFX_CLICK); }
    if (in->pressed[KEY_R]) { g->yaw = 0.0f; g->pitch = -0.035f; }

    g->yaw += in->mouse_dx * 0.0036f + in->look_x * dt * 1.8f;
    g->pitch -= in->mouse_dy * 0.0024f;
    g->pitch -= in->look_y * dt * 1.3f;
    if (in->pressed[KEY_LEFT]) g->yaw -= 1.45f*dt;
    if (in->pressed[KEY_RIGHT]) g->yaw += 1.45f*dt;
    if (in->down[KEY_J]) g->pitch += 0.75f*dt;
    g->yaw = fmodf(g->yaw, 2.0f*PI_F);
    g->pitch = sg_clampf(g->pitch,-0.38f,0.30f);

    float fwd = in->move_y;
    float strafe = in->move_x;
    if (in->down[KEY_W] || in->down[KEY_UP]) fwd += 1.0f;
    if (in->down[KEY_S] || in->down[KEY_DOWN]) fwd -= 1.0f;
    if (in->down[KEY_D]) strafe += 1.0f;
    if (in->down[KEY_A]) strafe -= 1.0f;
    fwd=sg_clampf(fwd,-1.0f,1.0f); strafe=sg_clampf(strafe,-1.0f,1.0f);
    float speed = (in->down[KEY_SHIFT] || in->pad_lb) ? 4.0f : 2.25f;
    if (g->inside) speed *= 0.72f;
    if (g->on_tower) speed *= 0.55f;
    float fx=sinf(g->yaw), fz=cosf(g->yaw), rx=cosf(g->yaw), rz=-sinf(g->yaw);
    float dx=(fx*fwd+rx*strafe)*speed*dt;
    float dz=(fz*fwd+rz*strafe)*speed*dt;
    if (fwd!=0.0f || strafe!=0.0f) {
        float nx=g->px+dx, nz=g->pz+dz;
        if (g->inside || g->on_tower) {
            if (!blocked(nx,g->pz,g)) g->px=nx;
            if (!blocked(g->px,nz,g)) g->pz=nz;
        } else {
            nx=sg_clampf(nx,WORLD_MIN_X,WORLD_MAX_X);
            nz=sg_clampf(nz,WORLD_MIN_Z,WORLD_MAX_Z);
            if (!blocked(nx,g->pz,g)) g->px=nx;
            if (!blocked(g->px,nz,g)) g->pz=nz;
        }
        g->walk_phase += dt*(speed*1.7f);
        g->step_timer -= dt;
        if(g->step_timer<=0.0f) { audio_trigger(SFX_STEP); g->step_timer=(speed>3.0f)?0.27f:0.43f; }
    }
    g->py = g->on_tower ? 7.5f : 1.66f;
    if (!g->inside && !g->on_tower && g->objective >= 4 && g->saw_figure && !g->final_sequence) {
        /* The presence appears behind the tree line; the player can still choose to retreat. */
        float d=dist2(g->px,g->pz,2.8f,15.0f);
        if(d<20.0f && g->scare_flash<=0.0f) g->scare_flash=0.08f;
    }
    g->interaction_target = interaction_for(g);
    if (pressed_ok(in) && g->interaction_target != TARGET_NONE) {
        do_interact(g,g->interaction_target);
        g->interaction_target = TARGET_NONE;
    }
}

static void text_shadow(Renderer *r,int x,int y,const char *s,uint32_t c,int scale) {
    renderer_text(r,x+1,y+1,s,0x000000,scale);
    renderer_text(r,x,y,s,c,scale);
}
static void map_segment(Renderer *r,int x0,int y0,int x1,int y1,uint32_t color) {
    int dx=abs(x1-x0), sx=x0<x1?1:-1, dy=-abs(y1-y0), sy=y0<y1?1:-1, err=dx+dy;
    for (;;) {
        renderer_rect(r,x0,y0,2,2,color);
        if (x0==x1 && y0==y1) break;
        int e2=2*err;
        if (e2>=dy) { err+=dy; x0+=sx; }
        if (e2<=dx) { err+=dx; y0+=sy; }
    }
}
static int map_px(float x) {
    const float left=23.0f, width=274.0f;
    return (int)(left+(x-WORLD_MIN_X)*width/(WORLD_MAX_X-WORLD_MIN_X));
}
static int map_pz(float z) {
    const float top=35.0f, height=138.0f;
    return (int)(top+(z-WORLD_MIN_Z)*height/(WORLD_MAX_Z-WORLD_MIN_Z));
}
static void render_map(Renderer *r,const Game *g) {
    const uint32_t ink=0x9aa68f, road=0x6b7059, road_edge=0x333d34;
    renderer_rect(r,0,0,GAME_W,GAME_H,0x101611);
    renderer_rect(r,7,7,GAME_W-14,GAME_H-14,0x19231b);
    renderer_rect(r,8,8,GAME_W-16,1,0x58634f);
    renderer_rect(r,8,GAME_H-9,GAME_W-16,1,0x343e34);
    renderer_text(r,14,13,"MAPA",0xe1e6d6,1);
    renderer_rect(r,14,25,GAME_W-28,1,0x4b5848);

    /* Road is traced from the same landmark coordinates used by gameplay. */
    {
        const float path[][2]={{0.0f,-5.0f},{0.0f,7.0f},{0.2f,12.5f},
            {1.4f,15.5f},{3.8f,17.7f},{5.5f,19.5f},{6.7f,21.5f},
            {7.8f,24.0f},{5.2f,27.2f},{2.8f,30.0f},{0.0f,34.0f},{0.0f,43.0f}};
        int n=(int)(sizeof(path)/sizeof(path[0]));
        for(int i=0;i<n-1;i++) {
            int x0=map_px(path[i][0]), y0=map_pz(path[i][1]);
            int x1=map_px(path[i+1][0]), y1=map_pz(path[i+1][1]);
            map_segment(r,x0-1,y0,x1-1,y1,road_edge);
            map_segment(r,x0+1,y0,x1+1,y1,road_edge);
            map_segment(r,x0,y0,x1,y1,road);
        }
    }

    /* Cabin marker and label. */
    {
        int x=map_px(5.5f), y=map_pz(19.5f);
        renderer_rect(r,x-3,y-3,7,7,0xc4a878);
        renderer_rect(r,x-1,y-1,3,3,0x30291f);
        renderer_text(r,x-24,y-13,"CABANA",ink,1);
    }
    /* Tower marker and label. */
    {
        int x=map_px(0.0f), y=map_pz(34.0f);
        renderer_rect(r,x-3,y-3,7,7,0xc7c8a0);
        renderer_rect(r,x-1,y-1,3,3,0x263027);
        renderer_text(r,x-14,y+7,"TORRE",ink,1);
    }
    /* Generator is represented by a small unlabelled amber square. */
    {
        int x=map_px(7.8f), y=map_pz(24.0f);
        renderer_rect(r,x-2,y-2,5,5,0x9d8650);
    }
    /* Player position is always drawn from the live world coordinates. */
    {
        int x=map_px(g->px), y=map_pz(g->pz);
        renderer_rect(r,x-4,y-4,9,9,0x75d6e8);
        renderer_rect(r,x-1,y-1,3,3,0x17221e);
        int label_x=x+6;
        if(label_x>GAME_W-35) label_x=x-28;
        int label_y=y-9;
        if(label_y<30) label_y=y+7;
        if(label_y>GAME_H-16) label_y=GAME_H-16;
        renderer_text(r,label_x,label_y,"VOCÊ",0xb7e8ef,1);
    }
}

void game_render(Renderer *r,const Game *g) {
    if (!r || !g) return;
    Game view=*g;
    if(g->scene==SCENE_MENU) {
        view.px=-7.0f; view.py=2.2f; view.pz=-9.0f; view.yaw=0.12f; view.pitch=-0.08f;
        world_render(r,&view);
        renderer_blend(r,0,0,GAME_W,GAME_H,0x020609,135);
        renderer_rect(r,0,0,GAME_W,9,0x000000);
        renderer_rect(r,0,GAME_H-10,GAME_W,10,0x000000);
        text_shadow(r,18,22,"TURNO DA CINZA",0xe2e4df,3);
        text_shadow(r,20,52,"RESERVA DE PEDRA FRIA",0x9ba7a3,1);
        renderer_rect(r,20,69,154,1,0x7a8987);
        {
            const char *opts[3]={"INICIAR TURNO","CONTROLES","SAIR"};
            for(int i=0;i<3;i++) {
                int y=91+i*18;
                if(i==g->menu_selection) {
                    renderer_blend(r,17,y-4,154,15,0x10191a,205);
                    renderer_rect(r,17,y-4,2,15,0xd3c08b);
                }
                text_shadow(r,25,y,opts[i],i==g->menu_selection?0xffffff:0x89918e,1);
            }
        }
        renderer_text(r,18,174,"UMA HISTORIA ORIGINAL DE TERROR PSICOLOGICO",0x71807e,1);
        renderer_text(r,18,187,"A / ENTER: SELECIONAR",0x9aa19d,1);
        return;
    }

    /* The map is a dedicated screen: no 3D world or gameplay text underneath. */
    if(g->scene==SCENE_PLAY && g->map_open) {
        render_map(r,g);
        return;
    }

    world_render(r,&view);
    if(g->scene==SCENE_HELP) {
        /* Text-free visual symbol page: no labels, hints or control legend. */
        renderer_blend(r,0,0,GAME_W,GAME_H,0x020405,220);
        renderer_rect(r,96,91,128,30,0x303a36); /* generic controller silhouette */
        renderer_rect(r,82,98,26,17,0x303a36);
        renderer_rect(r,212,98,26,17,0x303a36);
        renderer_rect(r,116,96,5,18,0x111a17);
        renderer_rect(r,110,102,17,5,0x111a17);
        renderer_rect(r,192,98,6,6,0x9a7850);
        renderer_rect(r,205,105,6,6,0x9a7850);
        renderer_rect(r,218,98,6,6,0x9a7850);
        renderer_rect(r,205,91,6,6,0x9a7850);
        return;
    }
    if(g->scene==SCENE_END) {
        float a=sg_clampf((g->timer-2.5f)/1.1f,0.0f,1.0f);
        renderer_blend(r,0,0,GAME_W,GAME_H,0x000000,(int)(a*245.0f));
        return;
    }

    /* Pause is intentionally visual-only; no HUD, captions or control legend. */
    if(g->paused) renderer_blend(r,0,0,GAME_W,GAME_H,0x000000,190);
    if(g->scare_flash>0.0f) {
        int a=(int)(sg_clampf(g->scare_flash*0.65f,0,0.35f)*256.0f);
        renderer_blend(r,0,0,GAME_W,GAME_H,0x6c1110,a);
    }
}

bool game_self_test(void) {
    Game g; InputState in;
    memset(&in,0,sizeof(in));
    game_init(&g);
    if(g.scene!=SCENE_MENU || g.objective!=0) return false;
    in.pad_a=true; game_update(&g,&in,1.0f/60.0f);
    if(g.scene!=SCENE_PLAY || g.objective!=0) return false;
    memset(&in,0,sizeof(in));
    g.px=-3.0f; g.pz=4.0f;
    /* A pressed interaction at the truck should advance the first story beat. */
    in.pad_a=true; game_update(&g,&in,1.0f/60.0f);
    if(!g.truck_checked || g.objective!=1) return false;
    memset(&in,0,sizeof(in));
    g.inside=true; g.px=5.5f; g.pz=24.1f; in.pad_a=true;
    game_update(&g,&in,1.0f/60.0f);
    if(!g.radio_read || g.objective!=2) return false;
    return true;
}
