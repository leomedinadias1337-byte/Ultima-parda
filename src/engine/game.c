#include "engine.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define V sg_v3

static void message(Game *g, const char *s, float seconds) {
    snprintf(g->message, sizeof(g->message), "%s", s);
    g->message_timer = seconds;
}

static void set_objective(Game *g, const char *s) {
    snprintf(g->objective_text, sizeof(g->objective_text), "%s", s);
}

static float dist2(float x1, float z1, float x2, float z2) {
    float x=x1-x2, z=z1-z2;
    return x*x+z*z;
}

static bool in_rect(float x, float z, float x0, float z0, float x1, float z1) {
    return x >= x0 && x <= x1 && z >= z0 && z <= z1;
}

/* Map walkable zones: original waiting room + attached corridor + exam room. */
static bool walkable(float x, float z) {
    bool waiting = in_rect(x,z,-2.92f,-2.82f,2.92f,3.00f);
    bool corridor = in_rect(x,z,0.54f,2.72f,2.46f,11.05f);
    bool treatment = in_rect(x,z,-3.22f,6.28f,0.44f,10.78f);
    bool doorway = in_rect(x,z,0.40f,6.95f,0.65f,8.75f);
    if (!(waiting || corridor || treatment || doorway)) return false;

    /* Reception desk, waiting benches and side furniture. */
    if (in_rect(x,z,-2.90f,2.03f,-0.42f,2.96f)) return false;
    if (in_rect(x,z,-2.18f,-1.88f,-0.68f,-0.52f)) return false;
    if (in_rect(x,z,-2.18f,-0.13f,-0.68f,0.95f)) return false;
    if (in_rect(x,z,0.68f,-1.88f,2.18f,-0.52f)) return false;
    if (in_rect(x,z,0.68f,-0.13f,2.18f,0.95f)) return false;
    if (in_rect(x,z,2.05f,0.92f,2.91f,2.14f)) return false;

    /* Treatment bed and cabinet. */
    if (in_rect(x,z,-2.90f,7.70f,-1.27f,9.78f)) return false;
    if (in_rect(x,z,-1.14f,9.66f,-0.31f,10.48f)) return false;
    /* Emergency cabinet. */
    if (in_rect(x,z,1.88f,10.38f,2.48f,10.88f)) return false;
    return true;
}

static bool near_interaction(const Game *g) {
    float x=g->player.x, z=g->player.z;
    switch (g->objective) {
    case 0: return dist2(x,z,-0.25f,1.80f) < 1.15f*1.15f;
    case 1: return dist2(x,z,-2.12f,1.60f) < 1.20f*1.20f;
    case 3: return dist2(x,z,-2.18f,7.28f) < 1.35f*1.35f;
    case 4: return dist2(x,z,2.00f,10.02f) < 1.20f*1.20f;
    case 5: return dist2(x,z,0.0f,-2.35f) < 1.10f*1.10f;
    default: return false;
    }
}

static void interact(Game *g) {
    switch (g->objective) {
    case 0:
        g->ticket_checked=true;
        g->objective=1;
        set_objective(g,"EXAMINE A FICHA NO BALCAO");
        message(g,"PAINEL FIXO: 08. A SENHA JA FOI CHAMADA.",4.5f);
        break;
    case 1:
        g->record_found=true;
        g->objective=2;
        g->flicker_timer=7.0f;
        g->scare_timer=3.2f;
        set_objective(g,"SIGA PELA PASSAGEM ESCURA");
        message(g,"PRONTUARIO: LEITO 06. NAO REGISTRAR A ALTA.",5.0f);
        break;
    case 3:
        g->objective=4;
        g->flicker_timer=5.5f;
        g->scare_timer=2.8f;
        set_objective(g,"RESTABELECA A ENERGIA NO PAINEL");
        message(g,"O LEITO ESTA VAZIO. O MONITOR CONTINUA LIGADO.",4.5f);
        break;
    case 4:
        g->power_restored=true;
        g->exit_unlocked=true;
        g->objective=5;
        g->flashlight_battery=100.0f;
        set_objective(g,"VOLTE A ENTRADA PRINCIPAL");
        message(g,"A ENERGIA VOLTOU. A PORTA DA FRENTE DESTRAVOU.",5.0f);
        g->flash_fx=0.22f;
        break;
    case 5:
        g->scene=SCENE_FINISHED;
        g->timer=0.0f;
        message(g,"VOCE SAIU. MAS A SENHA 08 CONTINUA NO PAINEL.",7.0f);
        break;
    default: break;
    }
}

void game_init(Game *g) {
    if (!g) return;
    memset(g,0,sizeof(*g));
    g->scene=SCENE_MENU;
    g->player=V(0.0f,1.62f,-2.12f);
    g->yaw=0.0f;
    g->pitch=-0.02f;
    g->flashlight_battery=100.0f;
    g->flashlight_on=true;
    g->rng=0x4a17c3d9u;
    set_objective(g,"INICIE O PLANTAO");
}

void game_start(Game *g) {
    if (!g) return;
    g->scene=SCENE_PLAY;
    g->player=V(0.0f,1.62f,-2.12f);
    g->yaw=0.0f;
    g->pitch=-0.02f;
    g->elapsed=0.0f;
    g->timer=0.0f;
    g->message_timer=0.0f;
    g->flashlight_battery=100.0f;
    g->flashlight_on=true;
    g->objective=0;
    g->ticket_checked=false;
    g->record_found=false;
    g->power_restored=false;
    g->exit_unlocked=false;
    g->paused=false;
    g->ghost_visible=false;
    g->scare_timer=0.0f;
    g->flicker_timer=0.0f;
    g->shake=g->damage_fx=g->flash_fx=0.0f;
    g->message[0]='\0';
    set_objective(g,"EXAMINE O PAINEL DE SENHAS");
}

static void update_objective(Game *g) {
    if (g->objective==2 && g->player.z>4.15f && g->player.x>0.60f && g->player.x<2.43f) {
        g->objective=3;
        g->ghost_visible=true;
        g->scare_timer=2.9f;
        g->shake=0.55f;
        message(g,"HA ALGUEM NO FIM DO CORREDOR.",3.5f);
        set_objective(g,"INVESTIGUE A SALA DE OBSERVACAO");
    }
    if (g->objective==5 && g->player.z < -2.18f && fabsf(g->player.x)<0.75f) {
        /* Reached the entry vestibule: the unlocked exit becomes interactive. */
        set_objective(g,"PRESSIONE INTERAGIR PARA SAIR");
    }
}

void game_update(Game *g, const InputState *in, float dt) {
    if (!g || !in) return;
    dt=sg_clampf(dt,0.0f,0.05f);
    bool confirm=in->pressed[KEY_E] || in->pressed[KEY_ENTER] || in->pressed[KEY_SPACE] || in->pad_a;
    bool back=in->pressed[KEY_ESCAPE] || in->pressed[KEY_Q] || in->pad_b || in->pad_start;
    bool up=in->pressed[KEY_UP] || in->pressed[KEY_W];
    bool down=in->pressed[KEY_DOWN] || in->pressed[KEY_S];

    if (g->scene==SCENE_MENU) {
        g->elapsed+=dt;
        if (up) g->menu_selection=(g->menu_selection+2)%3;
        if (down) g->menu_selection=(g->menu_selection+1)%3;
        if (confirm) {
            if (g->menu_selection==0) game_start(g);
            else if (g->menu_selection==1) g->scene=SCENE_HELP;
            else g->quit_requested=true;
        }
        return;
    }
    if (g->scene==SCENE_HELP) {
        if (confirm || back) g->scene=SCENE_MENU;
        return;
    }
    if (g->scene==SCENE_FINISHED) {
        g->timer+=dt;
        if (confirm && g->timer>0.7f) g->scene=SCENE_MENU;
        return;
    }
    if (g->scene!=SCENE_PLAY) return;
    if (back) { g->paused=!g->paused; return; }
    if (g->paused) {
        if (confirm) g->paused=false;
        return;
    }

    g->elapsed+=dt;
    g->timer+=dt;
    g->message_timer=sg_clampf(g->message_timer-dt,0.0f,20.0f);
    g->flicker_timer=sg_clampf(g->flicker_timer-dt,0.0f,20.0f);
    g->scare_timer=sg_clampf(g->scare_timer-dt,0.0f,20.0f);
    g->shake=sg_clampf(g->shake-dt*1.5f,0.0f,1.0f);
    g->damage_fx=sg_clampf(g->damage_fx-dt*0.8f,0.0f,1.0f);
    g->flash_fx=sg_clampf(g->flash_fx-dt*2.5f,0.0f,1.0f);
    if (g->scare_timer<=0.0f) g->ghost_visible=false;

    if (in->pressed[KEY_F] || in->pad_x) {
        if (g->flashlight_battery>0.5f) g->flashlight_on=!g->flashlight_on;
        else message(g,"A LANTERNA ESTA SEM BATERIA.",2.0f);
    }
    if (g->flashlight_on) {
        g->flashlight_battery=sg_clampf(g->flashlight_battery-dt*0.055f,0.0f,100.0f);
        if (g->flashlight_battery<=0.0f) {
            g->flashlight_on=false;
            message(g,"A LANTERNA APAGOU.",3.0f);
        }
    }

    /* Mouse and right stick control the first-person camera. */
    g->yaw += in->look_x*dt*2.35f + in->mouse_dx*0.0032f;
    g->pitch -= in->look_y*dt*1.85f + in->mouse_dy*0.0027f;
    g->pitch=sg_clampf(g->pitch,-1.02f,0.82f);

    /* Keyboard or left-stick movement. */
    float mx=in->move_x, my=in->move_y;
    if (in->down[KEY_A] || in->down[KEY_LEFT]) mx-=1.0f;
    if (in->down[KEY_D] || in->down[KEY_RIGHT]) mx+=1.0f;
    if (in->down[KEY_W] || in->down[KEY_UP]) my+=1.0f;
    if (in->down[KEY_S] || in->down[KEY_DOWN]) my-=1.0f;
    float mag=sqrtf(mx*mx+my*my);
    if (mag>1.0f) { mx/=mag; my/=mag; }
    bool sprint=in->down[KEY_SHIFT] || in->pad_rt;
    float speed=sprint?2.35f:1.55f;
    float dx=(sinf(g->yaw)*my+cosf(g->yaw)*mx)*speed*dt;
    float dz=(cosf(g->yaw)*my-sinf(g->yaw)*mx)*speed*dt;
    if (walkable(g->player.x+dx,g->player.z)) g->player.x+=dx;
    if (walkable(g->player.x,g->player.z+dz)) g->player.z+=dz;
    g->player.y=1.62f;

    update_objective(g);
    if (confirm && near_interaction(g)) interact(g);

    /* Subtle, story-gated disturbance after the record is found. */
    if (g->objective>=2 && g->objective<5 && g->timer>36.0f && g->timer<36.0f+dt) {
        g->ghost_visible=true;
        g->scare_timer=1.8f;
        g->shake=0.35f;
        message(g,"O SOM DE PASSOS PAROU.",2.5f);
    }
}

static void panel(Renderer *r, int x, int y, int w, int h, int alpha) {
    renderer_blend(r,x,y,w,h,0x06090a,alpha);
    renderer_rect(r,x,y,w,1,0x737b76);
    renderer_rect(r,x,y+h-1,w,1,0x343c39);
}

static bool can_show_prompt(const Game *g) { return g->scene==SCENE_PLAY && !g->paused && near_interaction(g); }

void game_render(Renderer *r, const Game *g) {
    world_render(r,g);
    if (g->scene==SCENE_MENU) {
        panel(r,18,24,284,150,225);
        renderer_text_center(r,38,"ULTIMA PARADA",0xe6e4d7,3);
        renderer_text_center(r,66,"PLANTAO NOTURNO",0xb8c3bd,1);
        renderer_text_center(r,91,g->menu_selection==0?"> NOVO PLANTAO":"  NOVO PLANTAO",0xf0eee3,1);
        renderer_text_center(r,108,g->menu_selection==1?"> CONTROLES":"  CONTROLES",0xd1d7d0,1);
        renderer_text_center(r,125,g->menu_selection==2?"> SAIR":"  SAIR",0xd1d7d0,1);
        renderer_text_center(r,154,"HOSPITAL - TURNO DA MADRUGADA",0x8d9a91,1);
        renderer_text_center(r,182,"A / ENTER CONFIRMA",0x89938d,1);
        return;
    }
    if (g->scene==SCENE_HELP) {
        panel(r,14,20,292,160,232);
        renderer_text_center(r,32,"CONTROLES",0xe9e6d9,2);
        renderer_text(r,30,58,"WASD - ANDAR",0xd7ded7,1);
        renderer_text(r,30,74,"MOUSE - OLHAR",0xd7ded7,1);
        renderer_text(r,30,90,"E - INTERAGIR",0xd7ded7,1);
        renderer_text(r,30,106,"F - LANTERNA",0xd7ded7,1);
        renderer_text(r,30,122,"SHIFT - CORRER",0xd7ded7,1);
        renderer_text(r,30,138,"ESC - PAUSAR",0xd7ded7,1);
        renderer_text_center(r,164,"CONTROLE XBOX 360: ANALOGICOS / A / X / START",0xa9b5ae,1);
        renderer_text_center(r,179,"ENTER OU B PARA VOLTAR",0xd7ded7,1);
        return;
    }
    if (g->scene==SCENE_PLAY) {
        /* Minimal diegetic HUD: small reticle, task and flashlight status. */
        renderer_rect(r,158,98,4,1,0xd0d8cf);
        renderer_rect(r,160,96,1,5,0xd0d8cf);
        panel(r,7,7,230,23,145);
        renderer_text(r,13,15,"OBJETIVO:",0xd4ddd5,1);
        renderer_text(r,67,15,g->objective_text,0xf0eee4,1);
        panel(r,7,174,98,18,145);
        renderer_text(r,13,180,"LANTERNA",0xc7d0c8,1);
        renderer_rect(r,66,180,32,5,0x343b38);
        renderer_rect(r,66,180,(int)(32.0f*g->flashlight_battery/100.0f),5,g->flashlight_battery<20.0f?0x9c4037:0x9aa98f);
        if (g->message_timer>0.0f) {
            panel(r,34,35,252,20,194);
            renderer_text_center(r,42,g->message,0xf0eee3,1);
        }
        if (can_show_prompt(g)) {
            panel(r,95,147,130,18,200);
            renderer_text_center(r,153,"E - INTERAGIR",0xf1eee2,1);
        }
        if (g->paused) {
            panel(r,65,67,190,68,235);
            renderer_text_center(r,82,"PAUSADO",0xf0eee3,2);
            renderer_text_center(r,108,"A / ENTER - CONTINUAR",0xcbd4cd,1);
        }
        return;
    }
    if (g->scene==SCENE_FINISHED) {
        panel(r,24,50,272,98,230);
        renderer_text_center(r,68,"FIM DO PLANTAO",0xece9dd,2);
        renderer_text_center(r,92,"VOCE SAIU DO HOSPITAL.",0xcbd4cd,1);
        renderer_text_center(r,108,"A SENHA 08 AINDA ESTA ACESA.",0xb5c0b8,1);
        renderer_text_center(r,130,"A / ENTER - VOLTAR AO MENU",0x98a59c,1);
    }
}

bool game_self_test(void) {
    Game g; InputState in;
    game_init(&g); game_start(&g);
    if (g.scene!=SCENE_PLAY || g.objective!=0 || !g.flashlight_on) return false;
    memset(&in,0,sizeof(in)); in.pad_a=true;
    g.player=V(-0.25f,1.62f,1.80f); game_update(&g,&in,0.016f);
    if (g.objective!=1 || !g.ticket_checked) return false;
    memset(&in,0,sizeof(in)); in.pad_a=true;
    g.player=V(-2.12f,1.62f,1.60f); game_update(&g,&in,0.016f);
    if (g.objective!=2 || !g.record_found) return false;
    memset(&in,0,sizeof(in)); g.player=V(1.5f,1.62f,4.3f); game_update(&g,&in,0.016f);
    if (g.objective!=3 || !g.ghost_visible) return false;
    memset(&in,0,sizeof(in)); in.pad_a=true;
    g.player=V(-2.18f,1.62f,7.28f); game_update(&g,&in,0.016f);
    if (g.objective!=4) return false;
    memset(&in,0,sizeof(in)); in.pad_a=true;
    g.player=V(2.0f,1.62f,10.02f); game_update(&g,&in,0.016f);
    if (g.objective!=5 || !g.exit_unlocked || !g.power_restored) return false;
    memset(&in,0,sizeof(in)); in.pad_a=true;
    g.player=V(0.0f,1.62f,-2.35f); game_update(&g,&in,0.016f);
    if (g.scene!=SCENE_FINISHED) return false;
    return true;
}
