#include "engine.h"
#include <math.h>
#include <stdio.h>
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
static void message(Game *g, const char *s, float seconds) {
    snprintf(g->message, sizeof(g->message), "%s", s);
    g->message_timer = seconds;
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
    g->message_timer = 0.0f; g->scare_flash = 0.0f;
    g->threat_timer = -1.0f; g->ambience_timer = 0.2f; g->fade = 0.0f;
    g->objective = 0; g->interaction_target = TARGET_NONE;
    g->paused = false; g->map_open = false; g->flashlight = true; g->inside = false; g->on_tower = false;
    g->truck_checked = false; g->radio_read = false; g->generator_on = false;
    g->tower_checked = false; g->saw_figure = false; g->final_sequence = false;
    g->quit_requested = false;
    message(g, "PEDRA FRIA - 23:48. TURNO NOTURNO INICIADO.", 4.0f);
}

static void enter_cabin(Game *g) {
    g->inside = true;
    g->px = 5.5f; g->py = 1.62f; g->pz = 21.2f;
    g->yaw = 0.0f; g->pitch = 0.0f;
    message(g, "A CABANA ESTA VAZIA. O RADIO AINDA TEM ENERGIA.", 4.0f);
}
static void leave_cabin(Game *g) {
    g->inside = false;
    g->px = 5.5f; g->py = 1.66f; g->pz = 19.5f;
    g->yaw = 3.1415926f; g->pitch = 0.0f;
    message(g, "O VENTO ESTA MAIS FORTE DO LADO DE FORA.", 3.0f);
}
static void climb_tower(Game *g) {
    g->on_tower = true;
    g->px = 0.0f; g->py = 7.5f; g->pz = 35.6f;
    g->yaw = PI_F; g->pitch = 0.0f;
    message(g, "A ESCADA RANGE SOB SEUS PES. O VALE ESTA EM SILENCIO.", 4.0f);
}
static void descend_tower(Game *g) {
    g->on_tower = false;
    g->px = 0.0f; g->py = 1.66f; g->pz = 33.0f;
    g->yaw = 3.1415926f; g->pitch = 0.0f;
    message(g, "VOCE DESCEU. A LUZ DA TORRE PARECE ILUMINAR ALGO ENTRE AS ARVORES.", 4.0f);
}

static void do_interact(Game *g, int target) {
    switch (target) {
    case TARGET_TRUCK:
        if (!g->truck_checked && g->objective == 0) {
            g->truck_checked = true; g->objective = 1;
            message(g, "NO BANCO: UM BILHETE. 'SE O RADIO CHAMAR PELO SEU NOME, NAO RESPONDA.'", 6.0f);
            audio_trigger(SFX_ITEM);
        } else if (g->objective == 4 && g->tower_checked) {
            g->final_sequence = true; g->scene = SCENE_END; g->timer = 0.0f;
            g->fade = 0.0f; audio_trigger(SFX_LOSE);
        } else message(g, "A CAMINHONETE ESTA FRIA. A CHAVE CONTINUA NO CONTATO.", 3.0f);
        break;
    case TARGET_CABIN:
        if (g->objective >= 1 && !g->inside) enter_cabin(g);
        else if (g->objective == 0) message(g, "A PORTA ESTA TRANCADA. TALVEZ HAJA UMA CHAVE NO VEICULO.", 3.0f);
        break;
    case TARGET_RADIO:
        if (!g->radio_read) {
            g->radio_read = true; g->objective = 2;
            message(g, "RADIO: 'BASE, CONFIRME O GERADOR. A TORRE PRECISA FICAR ACESA ESTA NOITE.'", 6.0f);
            audio_trigger(SFX_ITEM);
        } else message(g, "RADIO: ESTATICA. UMA VOZ RESPIRA DO OUTRO LADO.", 4.0f);
        break;
    case TARGET_EXIT:
        if (g->inside) leave_cabin(g);
        break;
    case TARGET_GENERATOR:
        if (!g->radio_read) message(g, "O PAINEL ESTA SEM IDENTIFICACAO. VERIFIQUE O RADIO PRIMEIRO.", 3.0f);
        else if (!g->generator_on) {
            g->generator_on = true; g->objective = 3;
            message(g, "O MOTOR PEGA. UMA LUZ AMARELA ACENDE NO ALTO DA TORRE.", 5.0f);
            audio_trigger(SFX_WIN);
        } else message(g, "O GERADOR FUNCIONA, MAS O RADIO DA TORRE NAO PARA DE CHIAR.", 3.0f);
        break;
    case TARGET_TOWER:
        if (!g->generator_on) message(g, "A ESCADA ESTA ESCURA. LIGUE O GERADOR ANTES DE SUBIR.", 3.0f);
        else climb_tower(g);
        break;
    case TARGET_TOWER_RADIO:
        if (!g->tower_checked) {
            g->tower_checked = true; g->objective = 4;
            g->threat_timer = 4.0f;
            g->yaw = PI_F; g->pitch = -0.18f;
            message(g, "RADIO: 'NAO OLHE PARA A ESTRADA. ELE JA ESTA NA TORRE.'", 5.0f);
            audio_trigger(SFX_HURT);
        } else message(g, "A FREQUENCIA REPETE SUA PROPRIA VOZ, COM ALGUNS SEGUNDOS DE ATRASO.", 4.0f);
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
    if (g->inside) return x < 4.25f || x > 6.75f || z < 20.35f || z > 24.65f;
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
    g->elapsed += dt;
    if (g->message_timer > 0.0f) g->message_timer = fmaxf(0.0f,g->message_timer-dt);
    g->scare_flash = fmaxf(0.0f,g->scare_flash-dt*1.8f);
    if (g->threat_timer >= 0.0f) {
        g->threat_timer -= dt;
        if (g->threat_timer < 0.0f && !g->saw_figure) {
            g->saw_figure = true;
            message(g, "VOCE VE UMA SILHUETA ENTRE AS ARVORES. ELA NAO SE MOVE.", 4.5f);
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
    if (in->pressed[KEY_M] || in->pad_y) { g->map_open = !g->map_open; audio_trigger(SFX_CLICK); }
    if (g->map_open) {
        /* The map is a modal view: movement and interaction stop while it is open. */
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

static void panel(Renderer *r,int x,int y,int w,int h,int alpha) {
    renderer_blend(r,x,y,w,h,0x050708,alpha);
    renderer_rect(r,x,y,w,1,0x6b7779);
    renderer_rect(r,x,y+h-1,w,1,0x252b2d);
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
static const char *map_objective(const Game *g) {
    switch(g->objective) {
        case 0: return "DESTINO: CAMINHONETE";
        case 1: return "DESTINO: RADIO NA CABANA";
        case 2: return "DESTINO: GERADOR";
        case 3: return "DESTINO: TORRE DE VIGIA";
        default: return "DESTINO: VOLTAR AO VEICULO";
    }
}

void game_render(Renderer *r,const Game *g) {
    if (!r || !g) return;
    Game view=*g;
    if(g->scene==SCENE_MENU) { view.px=-7.0f; view.py=2.2f; view.pz=-9.0f; view.yaw=0.12f; view.pitch=-0.08f; }
    world_render(r,&view);
    if(g->scene==SCENE_MENU) {
        renderer_blend(r,0,0,GAME_W,GAME_H,0x020609,135);
        renderer_rect(r,0,0,GAME_W,9,0x000000);
        renderer_rect(r,0,GAME_H-10,GAME_W,10,0x000000);
        text_shadow(r,18,22,"TURNO DA CINZA",0xe2e4df,3);
        text_shadow(r,20,52,"RESERVA DE PEDRA FRIA",0x9ba7a3,1);
        renderer_rect(r,20,69,154,1,0x7a8987);
        {
            const char *opts[3]={"INICIAR TURNO","CONTROLES","SAIR"};
            int i;
            for(i=0;i<3;i++) {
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
    if(g->scene==SCENE_HELP) {
        renderer_blend(r,0,0,GAME_W,GAME_H,0x020405,220);
        panel(r,18,18,284,164,245);
        text_shadow(r,30,28,"CONTROLES",0xe7e9e3,2);
        text_shadow(r,30,55,"WASD / ANALOGICO: ANDAR",0xc9d0ca,1);
        text_shadow(r,30,69,"MOUSE / ANALOGICO DIREITO: OLHAR",0xc9d0ca,1);
        text_shadow(r,30,83,"E / A: INTERAGIR",0xc9d0ca,1);
        text_shadow(r,30,97,"F / X: LANTERNA",0xc9d0ca,1);
        text_shadow(r,30,111,"SHIFT / LB: CORRER",0xc9d0ca,1);
        text_shadow(r,30,125,"ESC / START: PAUSAR",0xc9d0ca,1);
        text_shadow(r,30,139,"M / Y: ABRIR MAPA E VER OBJETIVO",0xc9d0ca,1);
        text_shadow(r,30,151,"INVESTIGUE OBJETOS E SIGA OS OBJETIVOS.",0x9da8a2,1);
        text_shadow(r,30,169,"E / B: VOLTAR",0xd8d8d0,1);
        return;
    }
    if(g->scene==SCENE_END) {
        if(g->timer<2.7f) {
            renderer_blend(r,0,0,GAME_W,GAME_H,0x080d0f,35);
            renderer_text(r,10,180,"ESTRADA DE SERVICO - SAIDA DA RESERVA",0xb7c0b8,1);
        } else {
            float a=sg_clampf((g->timer-2.5f)/1.1f,0.0f,1.0f);
            renderer_blend(r,0,0,GAME_W,GAME_H,0x000000,(int)(a*245.0f));
            if(g->timer>3.3f) text_shadow(r,32,49,"FIM DO TURNO",0xe1e4df,2);
            if(g->timer>4.0f) text_shadow(r,32,82,"A ESTRADA FICOU PARA TRAS.",0xcbd0ca,1);
            if(g->timer>4.8f) text_shadow(r,32,98,"MAS O RADIO CONTINUA LIGADO.",0xcbd0ca,1);
            if(g->timer>5.5f) text_shadow(r,32,128,"PEDRA FRIA - 00:17",0x8d9994,1);
            if(g->timer>7.0f) text_shadow(r,32,165,"A / ENTER: VOLTAR AO MENU",0xaab2ad,1);
        }
        return;
    }

    /* First-person view stays free of fixed text. Objectives are only shown on the map. */
    if (g->map_open) {
        const int mx=45, my=20, mw=230, mh=160;
        float sx=(float)(mw-24)/(WORLD_MAX_X-WORLD_MIN_X);
        float sz=(float)(mh-34)/(WORLD_MAX_Z-WORLD_MIN_Z);
        int px=mx+12+(int)((g->px-WORLD_MIN_X)*sx);
        int pz=my+12+(int)((g->pz-WORLD_MIN_Z)*sz);
        renderer_blend(r,0,0,GAME_W,GAME_H,0x020507,225);
        panel(r,mx,my,mw,mh,248);
        text_shadow(r,mx+10,my+8,"MAPA DA RESERVA",0xe3e7df,2);
        renderer_rect(r,mx+10,my+27,mw-20,1,0x66716c);
        /* Paths and landmarks use the same world coordinates as gameplay. */
        /* Draw a readable route between the four playable landmarks. */
        {
            int tx=mx+12+(int)((-3-WORLD_MIN_X)*sx), ty=my+12+(int)((4-WORLD_MIN_Z)*sz);
            int cx=mx+12+(int)((5.5f-WORLD_MIN_X)*sx), cy=my+12+(int)((19.5f-WORLD_MIN_Z)*sz);
            int gx=mx+12+(int)((7.8f-WORLD_MIN_X)*sx), gy=my+12+(int)((24-WORLD_MIN_Z)*sz);
            int wx=mx+12+(int)((0-WORLD_MIN_X)*sx), wy=my+12+(int)((34-WORLD_MIN_Z)*sz);
            map_segment(r,tx,ty,cx,cy,0x34463e);
            map_segment(r,cx,cy,gx,gy,0x34463e);
            map_segment(r,gx,gy,wx,wy,0x34463e);
        }
        renderer_rect(r,mx+12+(int)((-3-WORLD_MIN_X)*sx)-3,my+12+(int)((4-WORLD_MIN_Z)*sz)-2,7,5,0xb7a47a);
        renderer_rect(r,mx+12+(int)((5.5f-WORLD_MIN_X)*sx)-3,my+12+(int)((19.5f-WORLD_MIN_Z)*sz)-3,7,7,0x9ba99f);
        renderer_rect(r,mx+12+(int)((7.8f-WORLD_MIN_X)*sx)-2,my+12+(int)((24-WORLD_MIN_Z)*sz)-2,5,5,0xd4a84e);
        renderer_rect(r,mx+12+(int)((0-WORLD_MIN_X)*sx)-3,my+12+(int)((34-WORLD_MIN_Z)*sz)-3,7,7,0x9ba99f);
        /* Current objective marker changes as the player advances. */
        {
            float ox=-3.0f, oz=4.0f;
            if(g->objective==1) { ox=5.5f; oz=19.5f; }
            else if(g->objective==2) { ox=7.8f; oz=24.0f; }
            else if(g->objective==3) { ox=0.0f; oz=34.0f; }
            else if(g->objective>=4) { ox=-3.0f; oz=4.0f; }
            int tx=mx+12+(int)((ox-WORLD_MIN_X)*sx), tz=my+12+(int)((oz-WORLD_MIN_Z)*sz);
            renderer_rect(r,tx-4,tz-4,9,9,0xe7d27e);
            renderer_rect(r,tx-1,tz-1,3,3,0x252b24);
        }
        renderer_rect(r,px-2,pz-2,5,5,0x75d6e8);
        text_shadow(r,mx+10,my+mh-34,map_objective(g),0xe7d27e,1);
        text_shadow(r,mx+10,my+mh-23,"M / Y: FECHAR MAPA",0xc1c9c1,1);
    }
    if(g->paused) {
        renderer_blend(r,0,0,GAME_W,GAME_H,0x000000,205);
        panel(r,66,72,188,58,245);
        text_shadow(r,132,84,"PAUSADO",0xf0f1eb,2);
        text_shadow(r,87,111,"ENTER / A: CONTINUAR",0xbec6bf,1);
        text_shadow(r,95,122,"ESC / B: VOLTAR",0xbec6bf,1);
    }
    if(g->scare_flash>0.0f) {
        int a=(int)(sg_clampf(g->scare_flash*0.65f,0,0.35f)*256.0f);
        renderer_blend(r,0,0,GAME_W,GAME_H,0x6c1110,a);
    }
    /* VHS tracking lines are sparse and intentionally subtle. */
    if(((int)(g->elapsed*13.0f)%7)==0) renderer_blend(r,0,(int)(g->elapsed*37.0f)%GAME_H,GAME_W,1,0xd9e0df,22);
    if(((int)(g->elapsed*5.0f)%11)==0) renderer_blend(r,0,0,GAME_W,1,0x000000,40);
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
