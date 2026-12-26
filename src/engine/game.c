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
static float dist2(float x1,float z1,float x2,float z2) {
    float x=x1-x2,z=z1-z2; return x*x+z*z;
}
static bool in_rect(float x,float z,float x0,float z0,float x1,float z1) {
    return x>=x0 && x<=x1 && z>=z0 && z<=z1;
}

/* Playable footprint: ranger cabin, narrow woodland trail and campsite clearing. */
static bool walkable(float x,float z) {
    bool cabin=in_rect(x,z,-2.38f,-5.10f,2.38f,1.90f);
    bool trail=in_rect(x,z,-1.55f,1.05f,1.55f,11.10f);
    bool clearing=in_rect(x,z,-3.35f,9.55f,3.35f,16.55f);
    bool north_trail=in_rect(x,z,-1.80f,15.0f,1.80f,19.8f);
    if (!(cabin||trail||clearing||north_trail)) return false;
    return true;
}

static bool near_interaction(const Game *g) {
    float x=g->player.x,z=g->player.z;
    switch(g->objective) {
        case 0: return dist2(x,z,0.0f,-1.00f)<1.25f*1.25f;
        case 1: return dist2(x,z,-1.73f,0.72f)<1.25f*1.25f;
        case 3: return dist2(x,z,-1.85f,12.30f)<1.55f*1.55f;
        case 4: return dist2(x,z,2.20f,14.05f)<1.50f*1.50f;
        case 5: return dist2(x,z,0.0f,-4.25f)<1.55f*1.55f;
        default: return false;
    }
}

static void interact(Game *g) {
    switch(g->objective) {
        case 0:
            g->radio_checked=true; g->objective=1;
            set_objective(g,"PEGUE O FUSIVEL DE RESERVA");
            message(g,"RADIO: ... POSTO 14, ESTA ME OUVINDO?",4.8f);
            break;
        case 1:
            g->fuse_collected=true; g->objective=2;
            set_objective(g,"SIGA A TRILHA ATE O ACAMPAMENTO");
            message(g,"O FUSIVEL ESTA FRIO. ALGUEM DEIXOU ISSO AQUI AGORA.",4.5f);
            break;
        case 3:
            g->camp_examined=true; g->objective=4;
            g->flicker_timer=4.0f; g->scare_timer=2.5f;
            set_objective(g,"ATIVE O REPETIDOR NA CLAREIRA");
            message(g,"A BARRACA ESTA VAZIA. HA PEGADAS DO LADO DE DENTRO.",5.0f);
            break;
        case 4:
            g->power_restored=true; g->exit_unlocked=true; g->objective=5;
            g->flashlight_battery=100.0f; g->ghost_visible=true;
            g->scare_timer=3.0f; g->shake=0.38f;
            set_objective(g,"VOLTE AO JIPE E CHAME A BASE");
            message(g,"REPETIDOR ATIVO. O RADIO RESPONDE COM A SUA VOZ.",5.2f);
            g->flash_fx=0.20f;
            break;
        case 5:
            g->scene=SCENE_FINISHED; g->timer=0.0f;
            message(g,"BASE? ... NAO HA NINGUEM NA FREQUENCIA.",7.0f);
            break;
        default: break;
    }
}

void game_init(Game *g) {
    if(!g) return;
    memset(g,0,sizeof(*g));
    g->scene=SCENE_MENU;
    g->player=V(0.0f,1.62f,-2.55f);
    g->yaw=0.0f; g->pitch=-0.02f;
    g->flashlight_battery=100.0f; g->flashlight_on=true;
    g->rng=0x14a9c72bu;
    set_objective(g,"INICIE O TURNO");
}

void game_start(Game *g) {
    if(!g) return;
    g->scene=SCENE_PLAY; g->player=V(0.0f,1.62f,-2.55f);
    g->yaw=0.0f; g->pitch=-0.02f; g->elapsed=0.0f; g->timer=0.0f;
    g->message_timer=0.0f; g->flashlight_battery=100.0f; g->flashlight_on=true;
    g->objective=0; g->radio_checked=false; g->fuse_collected=false;
    g->camp_examined=false; g->power_restored=false; g->exit_unlocked=false;
    g->paused=false; g->ghost_visible=false; g->scare_timer=0.0f;
    g->flicker_timer=0.0f; g->shake=g->damage_fx=g->flash_fx=0.0f;
    g->message[0]='\0'; set_objective(g,"EXAMINE O RADIO NA MESA");
}

static void update_objective(Game *g) {
    if(g->objective==2 && g->player.z>7.55f && fabsf(g->player.x)<1.75f) {
        g->objective=3; g->ghost_visible=true; g->scare_timer=3.15f; g->shake=0.45f;
        message(g,"ALGUMA COISA SE MOVEU ENTRE AS ARVORES.",4.0f);
        set_objective(g,"INVESTIGUE A BARRACA ABANDONADA");
    }
    if(g->objective==5 && g->player.z<-3.15f && fabsf(g->player.x)<1.0f)
        set_objective(g,"PRESSIONE INTERAGIR PARA SAIR");
}

void game_update(Game *g,const InputState *in,float dt) {
    if(!g||!in) return;
    dt=sg_clampf(dt,0.0f,0.05f);
    bool confirm=in->pressed[KEY_E]||in->pressed[KEY_ENTER]||in->pressed[KEY_SPACE]||in->pad_a;
    bool back=in->pressed[KEY_ESCAPE]||in->pressed[KEY_Q]||in->pad_b||in->pad_start;
    bool up=in->pressed[KEY_UP]||in->pressed[KEY_W];
    bool down=in->pressed[KEY_DOWN]||in->pressed[KEY_S];

    if(g->scene==SCENE_MENU) {
        g->elapsed+=dt;
        if(up) g->menu_selection=(g->menu_selection+2)%3;
        if(down) g->menu_selection=(g->menu_selection+1)%3;
        if(confirm) {
            if(g->menu_selection==0) game_start(g);
            else if(g->menu_selection==1) g->scene=SCENE_HELP;
            else g->quit_requested=true;
        }
        return;
    }
    if(g->scene==SCENE_HELP) { if(confirm||back) g->scene=SCENE_MENU; return; }
    if(g->scene==SCENE_FINISHED) { g->timer+=dt; if(confirm&&g->timer>0.7f) g->scene=SCENE_MENU; return; }
    if(g->scene!=SCENE_PLAY) return;
    if(back) { g->paused=!g->paused; return; }
    if(g->paused) { if(confirm) g->paused=false; return; }

    g->elapsed+=dt; g->timer+=dt;
    g->message_timer=sg_clampf(g->message_timer-dt,0.0f,20.0f);
    g->flicker_timer=sg_clampf(g->flicker_timer-dt,0.0f,20.0f);
    g->scare_timer=sg_clampf(g->scare_timer-dt,0.0f,20.0f);
    g->shake=sg_clampf(g->shake-dt*1.5f,0.0f,1.0f);
    g->damage_fx=sg_clampf(g->damage_fx-dt*0.8f,0.0f,1.0f);
    g->flash_fx=sg_clampf(g->flash_fx-dt*2.5f,0.0f,1.0f);
    if(g->scare_timer<=0.0f) g->ghost_visible=false;

    if(in->pressed[KEY_F]||in->pad_x) {
        if(g->flashlight_battery>0.5f) g->flashlight_on=!g->flashlight_on;
        else message(g,"A LANTERNA ESTA SEM BATERIA.",2.0f);
    }
    if(g->flashlight_on) {
        g->flashlight_battery=sg_clampf(g->flashlight_battery-dt*0.045f,0.0f,100.0f);
        if(g->flashlight_battery<=0.0f) { g->flashlight_on=false; message(g,"A LANTERNA APAGOU.",3.0f); }
    }

    g->yaw+=in->look_x*dt*2.35f+in->mouse_dx*0.0032f;
    g->pitch-=in->look_y*dt*1.85f+in->mouse_dy*0.0027f;
    g->pitch=sg_clampf(g->pitch,-1.02f,0.82f);
    float mx=in->move_x,my=in->move_y;
    if(in->down[KEY_A]||in->down[KEY_LEFT]) mx-=1.0f;
    if(in->down[KEY_D]||in->down[KEY_RIGHT]) mx+=1.0f;
    if(in->down[KEY_W]||in->down[KEY_UP]) my+=1.0f;
    if(in->down[KEY_S]||in->down[KEY_DOWN]) my-=1.0f;
    float mag=sqrtf(mx*mx+my*my); if(mag>1.0f) { mx/=mag; my/=mag; }
    bool sprint=in->down[KEY_SHIFT]||in->pad_rt;
    float speed=sprint?2.55f:1.62f;
    float dx=(sinf(g->yaw)*my+cosf(g->yaw)*mx)*speed*dt;
    float dz=(cosf(g->yaw)*my-sinf(g->yaw)*mx)*speed*dt;
    if(walkable(g->player.x+dx,g->player.z)) g->player.x+=dx;
    if(walkable(g->player.x,g->player.z+dz)) g->player.z+=dz;
    g->player.y=1.62f;

    update_objective(g);
    if(confirm&&near_interaction(g)) interact(g);
    if(g->objective>=2&&g->objective<5&&g->timer>42.0f&&g->timer<42.0f+dt) {
        g->ghost_visible=true; g->scare_timer=2.0f; g->shake=0.32f;
        message(g,"OS PASSOS PARARAM. O SILENCIO FICOU PIOR.",3.0f);
    }
}

static void panel(Renderer *r,int x,int y,int w,int h,int alpha) {
    renderer_blend(r,x,y,w,h,0x05090a,alpha);
    renderer_rect(r,x,y,w,1,0x65736d);
    renderer_rect(r,x,y+h-1,w,1,0x29332f);
}
static bool can_show_prompt(const Game *g) { return g->scene==SCENE_PLAY&&!g->paused&&near_interaction(g); }

void game_render(Renderer *r,const Game *g) {
    world_render(r,g);
    if(g->scene==SCENE_MENU) {
        panel(r,18,23,284,152,228);
        renderer_text_center(r,37,"PONTO CEGO",0xe2e7dd,3);
        renderer_text_center(r,64,"TURNO NA SERRA",0xaebeb1,1);
        renderer_text_center(r,90,g->menu_selection==0?"> NOVO TURNO":"  NOVO TURNO",0xf0f0e8,1);
        renderer_text_center(r,107,g->menu_selection==1?"> CONTROLES":"  CONTROLES",0xcbd5cc,1);
        renderer_text_center(r,124,g->menu_selection==2?"> SAIR":"  SAIR",0xcbd5cc,1);
        renderer_text_center(r,152,"POSTO FLORESTAL 14 - 02:17 AM",0x84958a,1);
        renderer_text_center(r,180,"A / ENTER - SELECIONAR",0x89988e,1);
        return;
    }
    if(g->scene==SCENE_HELP) {
        panel(r,14,20,292,160,235);
        renderer_text_center(r,32,"CONTROLES",0xe3e9df,2);
        renderer_text(r,30,58,"WASD - ANDAR",0xd5ded5,1);
        renderer_text(r,30,74,"MOUSE - OLHAR",0xd5ded5,1);
        renderer_text(r,30,90,"E - INTERAGIR",0xd5ded5,1);
        renderer_text(r,30,106,"F - LANTERNA",0xd5ded5,1);
        renderer_text(r,30,122,"SHIFT - CORRER",0xd5ded5,1);
        renderer_text(r,30,138,"ESC - PAUSAR",0xd5ded5,1);
        renderer_text_center(r,164,"XBOX 360: ANALOGICOS / A / X / START",0xa9b5ae,1);
        renderer_text_center(r,179,"ENTER OU B PARA VOLTAR",0xd5ded5,1);
        return;
    }
    if(g->scene==SCENE_PLAY) {
        renderer_rect(r,158,98,4,1,0xcbd8ce); renderer_rect(r,160,96,1,5,0xcbd8ce);
        panel(r,7,7,246,23,150);
        renderer_text(r,13,15,"OBJETIVO:",0xcbd7cc,1);
        renderer_text(r,67,15,g->objective_text,0xf0f0e8,1);
        panel(r,7,174,98,18,150);
        renderer_text(r,13,180,"LANTERNA",0xcbd7cc,1);
        renderer_rect(r,66,180,32,5,0x28332d);
        renderer_rect(r,66,180,(int)(32.0f*g->flashlight_battery/100.0f),5,g->flashlight_battery<20.0f?0x9a493b:0x91a58d);
        if(g->message_timer>0.0f) { panel(r,24,35,272,20,202); renderer_text_center(r,42,g->message,0xf0f0e8,1); }
        if(can_show_prompt(g)) { panel(r,95,147,130,18,205); renderer_text_center(r,153,"E - INTERAGIR",0xf0f0e8,1); }
        if(g->paused) { panel(r,65,67,190,68,238); renderer_text_center(r,82,"PAUSADO",0xf0f0e8,2); renderer_text_center(r,108,"A / ENTER - CONTINUAR",0xcbd7cc,1); }
        return;
    }
    if(g->scene==SCENE_FINISHED) {
        panel(r,24,49,272,102,235);
        renderer_text_center(r,67,"FIM DO TURNO",0xe5e9df,2);
        renderer_text_center(r,91,"NINGUEM RESPONDEU NA BASE.",0xcbd7cc,1);
        renderer_text_center(r,108,"MAS O RADIO CONTINUA LIGADO.",0xb4c1b7,1);
        renderer_text_center(r,132,"A / ENTER - VOLTAR AO MENU",0x98a69b,1);
    }
}

bool game_self_test(void) {
    Game g; InputState in;
    game_init(&g); game_start(&g);
    if(g.scene!=SCENE_PLAY||g.objective!=0||!g.flashlight_on) return false;
    memset(&in,0,sizeof(in)); in.pad_a=true; g.player=V(0.0f,1.62f,-1.0f); game_update(&g,&in,0.016f);
    if(g.objective!=1||!g.radio_checked) return false;
    memset(&in,0,sizeof(in)); in.pad_a=true; g.player=V(-1.73f,1.62f,0.72f); game_update(&g,&in,0.016f);
    if(g.objective!=2||!g.fuse_collected) return false;
    memset(&in,0,sizeof(in)); g.player=V(0.0f,1.62f,8.0f); game_update(&g,&in,0.016f);
    if(g.objective!=3||!g.ghost_visible) return false;
    memset(&in,0,sizeof(in)); in.pad_a=true; g.player=V(-1.85f,1.62f,12.30f); game_update(&g,&in,0.016f);
    if(g.objective!=4||!g.camp_examined) return false;
    memset(&in,0,sizeof(in)); in.pad_a=true; g.player=V(2.20f,1.62f,14.05f); game_update(&g,&in,0.016f);
    if(g.objective!=5||!g.exit_unlocked||!g.power_restored) return false;
    memset(&in,0,sizeof(in)); in.pad_a=true; g.player=V(0.0f,1.62f,-4.25f); game_update(&g,&in,0.016f);
    if(g.scene!=SCENE_FINISHED) return false;
    return true;
}
