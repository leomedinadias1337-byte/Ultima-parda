#include "engine.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define C(r,g,b) ((((uint32_t)(r)&255u)<<16) | (((uint32_t)(g)&255u)<<8) | ((uint32_t)(b)&255u))

static bool key_pressed(const InputState *in, Key k) { return in->pressed[k]; }
static bool key_down(const InputState *in, Key k) { return in->down[k]; }
static bool interact_pressed(const InputState *in) { return key_pressed(in,KEY_E) || in->pad_a; }
static bool cancel_pressed(const InputState *in) { return key_pressed(in,KEY_ESCAPE) || in->pad_b; }
static bool map_pressed(const InputState *in) { return key_pressed(in,KEY_M) || in->pad_y; }
static bool journal_pressed(const InputState *in) { return key_pressed(in,KEY_J) || in->pad_back; }
static bool pause_pressed(const InputState *in) { return key_pressed(in,KEY_ESCAPE) || in->pad_start; }
static bool flashlight_pressed(const InputState *in) { return key_pressed(in,KEY_F) || in->pad_x; }
static bool camera_pressed(const InputState *in) { return key_pressed(in,KEY_R) || in->pad_lb; }

static void set_message(Game *g,const char *s,float seconds) {
    if(!g||!s)return;
    snprintf(g->message,sizeof(g->message),"%s",s);
    g->message_timer=seconds;
}

void game_init(Game *g) {
    if(!g)return;
    memset(g,0,sizeof(*g));
    g->scene=SCENE_MENU;
    g->stamina=100.0f;
    g->flashlight_charge=100.0f;
    g->flashlight_on=true;
    g->show_controls=true;
    snprintf(g->message,sizeof(g->message),"APERTE A PARA INICIAR");
    g->message_timer=0;
}

void game_start(Game *g) {
    if(!g)return;
    memset(g,0,sizeof(*g));
    g->scene=SCENE_DRIVING;
    /* A estrada comeca longe; o carro chega inteiro ao posto da torre. */
    g->car_x=70.0f; g->car_z=470.0f; g->car_yaw=PI_F; g->car_speed=13.5f;
    g->player_x=70.0f; g->player_z=470.0f; g->player_yaw=PI_F;
    g->stamina=100.0f;
    g->flashlight_charge=100.0f;
    g->flashlight_on=true;
    g->show_controls=true;
    g->current_day=1;
    g->last_letter_index=-1;
    g->day_letter_total=game_story_day_letter_count(1);
    g->message_timer=0.0f;
}

int game_story_day_letter_count(int day) {
    const StoryLetter *letters=world_story_letters();
    int count=0;
    if(day<1||day>CAMPAIGN_DAY_COUNT)return 0;
    for(int i=0;i<STORY_LETTER_COUNT;i++)if(letters[i].day==day)count++;
    return count;
}

bool game_story_day_complete(const Game *g) {
    return g && g->current_day>=1 && g->current_day<=CAMPAIGN_DAY_COUNT &&
           g->day_letter_collected>=g->day_letter_total && g->day_photo_taken;
}

static int current_story_area(const Game *g) {
    const StoryArea *a=world_story_areas();
    for(int i=0;i<STORY_AREA_COUNT;i++)if(a[i].day==g->current_day)return i;
    return -1;
}

static void advance_story_day(Game *g) {
    if(!g||!game_story_day_complete(g))return;
    if(g->current_day>=CAMPAIGN_DAY_COUNT)return;
    g->current_day++;
    g->day_letter_total=game_story_day_letter_count(g->current_day);
    g->day_letter_collected=0;
    g->day_photo_taken=false;
    char line[128];
    snprintf(line,sizeof(line),"DIA %02d. NOVO SETOR DISPONIVEL. SIGA O MAPA.",g->current_day);
    set_message(g,line,5.0f);
    g->scene_time=0.0f;
}

bool game_has_all_fragments(const Game *g) {
    return g && (g->fragment_mask & ((1u<<FRAGMENT_COUNT)-1u)) == ((1u<<FRAGMENT_COUNT)-1u);
}

bool game_can_collect(const Game *g,int index) {
    if(!g||index<0||index>=FRAGMENT_COUNT)return false;
    if(!g->note_found)return false;
    if(g->fragment_mask & (1u<<index))return false;
    const FragmentSite *sites=world_fragment_sites();
    return sg_dist2(g->player_x,g->player_z,sites[index].x,sites[index].z)<2.8f*2.8f;
}

void game_collect_fragment(Game *g,int index) {
    if(!g||index<0||index>=FRAGMENT_COUNT)return;
    unsigned int bit=1u<<(unsigned int)index;
    if(g->fragment_mask&bit)return;
    g->fragment_mask|=bit;
    g->fragments++;
    const FragmentSite *sites=world_fragment_sites();
    char msg[160];
    snprintf(msg,sizeof(msg),"CARTA %d/7 - %s",g->fragments,sites[index].name);
    set_message(g,msg,4.0f);
    g->enemy_cooldown=0.0f;
    if(game_has_all_fragments(g)) {
        set_message(g,"MAPA COMPLETO. ENCONTRE A ESTRADA AO NORTE.",7.0f);
        g->enemy_cooldown=0.0f;
    }
}

static bool crosses_plane(float a,float b,float plane) {
    return (a<plane && b>=plane)||(a>plane && b<=plane);
}

static float plane_cross_value(float a0,float b0,float a1,float b1,float plane) {
    float den=b1-b0;
    if(fabsf(den)<0.00001f)return a0;
    float t=(plane-b0)/den;
    return a0+(a1-a0)*t;
}

static bool cabin_crossing_blocked(const Game *g,float ox,float oz,float nx,float nz) {
    const float left=-6.55f,right=6.55f,front=4.65f,back=-4.65f;
    /* Cabin interior is the rectangle between the front and rear wall planes. */
    bool old_in=(ox>left&&ox<right&&oz<front&&oz>back);
    bool new_in=(nx>left&&nx<right&&nz<front&&nz>back);
    if(old_in!=new_in) {
        if(!old_in&&new_in) {
            if(oz>=front && nz<front) {
                float cx=plane_cross_value(ox,oz,nx,nz,front);
                return !g->door_open || fabsf(cx)>1.25f;
            }
            return true; /* side and rear walls cannot be walked through */
        }
        if(old_in&&!new_in) {
            if(oz<=front && nz>front) {
                float cx=plane_cross_value(ox,oz,nx,nz,front);
                return !g->door_open || fabsf(cx)>1.25f;
            }
            return true;
        }
    }
    if(!old_in||!new_in)return false;

    /* Interior partition at the back of the living room; two open doorways. */
    if(crosses_plane(oz,nz,-1.50f)) {
        float cx=plane_cross_value(ox,oz,nx,nz,-1.50f);
        bool kitchen_door=(cx>-4.20f&&cx<-2.15f);
        bool bedroom_door=(cx>2.15f&&cx<4.20f);
        if(!kitchen_door&&!bedroom_door)return true;
    }
    /* A short divider separates kitchen and bedroom, with a connecting door. */
    if((ox<0.0f&&nx>=0.0f) || (ox>0.0f&&nx<=0.0f)) {
        if(oz<-1.50f&&oz>back && nz<-1.50f&&nz>back) {
            float cz=plane_cross_value(oz,ox,nz,nx,0.0f);
            if(cz<-2.40f||cz>-3.65f)return true;
        }
    }
    /* Small bathroom partition and narrow doorway. */
    if(crosses_plane(ox,nx,-4.70f) && oz<-1.50f && oz>back && nz<-1.50f && nz>back) {
        float cz=plane_cross_value(oz,ox,nz,nx,-4.70f);
        if(cz<-3.85f||cz>-2.70f)return true;
    }
    return false;
}

static void update_drive(Game *g,const InputState *in,float dt) {
    /* Cutscene jogavel: a rota e automatica, mas o jogador pode corrigir o volante. */
    float steer=0.0f;
    if(key_down(in,KEY_A)||key_down(in,KEY_LEFT))steer-=1.0f;
    if(key_down(in,KEY_D)||key_down(in,KEY_RIGHT))steer+=1.0f;
    steer=sg_clampf(steer+in->move_x,-1.0f,1.0f);
    /* Curva real da estrada: a trajetoria do carro acompanha os mesmos pontos
       usados pelo desenho das trilhas, sem teleporte nem colisao forçada. */
    static const float route[][2] = {
        {470,70},{447,85},{421,93},{395,92},{370,80},{345,64},{320,59},
        {295,65},{270,78},{245,82},{221,71},{198,55},{174,48},{150,56},
        {130,70},{112,77},{92,75},{62,70}
    };
    const int route_count=(int)(sizeof(route)/sizeof(route[0]));
    g->car_z-=13.5f*dt;
    int segment=route_count-2;
    for(int i=0;i<route_count-1;i++) if(g->car_z<=route[i][0] && g->car_z>=route[i+1][0]) { segment=i; break; }
    float z0=route[segment][0],z1=route[segment+1][0];
    float x0=route[segment][1],x1=route[segment+1][1];
    float t=sg_clampf((z0-g->car_z)/(z0-z1),0.0f,1.0f);
    g->car_x=sg_lerp(x0,x1,t)+steer*0.85f;
    /* Look-ahead de alguns metros suaviza a direcao nas curvas. */
    float ahead_z=fmaxf(62.0f,g->car_z-7.0f),ahead_x=x1;
    for(int i=0;i<route_count-1;i++) if(ahead_z<=route[i][0] && ahead_z>=route[i+1][0]) {
        float at=sg_clampf((route[i][0]-ahead_z)/(route[i][0]-route[i+1][0]),0.0f,1.0f);
        ahead_x=sg_lerp(route[i][1],route[i+1][1],at);break;
    }
    g->car_yaw=atan2f(ahead_x-g->car_x,ahead_z-g->car_z);
    g->car_speed=13.5f;
    g->player_x=g->car_x;g->player_z=g->car_z;g->player_yaw=g->car_yaw;
    if(g->drive_dialogue_step==0 && g->scene_time>2.0f) {
        set_message(g,"EU: QUATORZE DIAS DE VIGILANCIA. NADA ALEM DA ROTINA.",4.0f);g->drive_dialogue_step=1;
    } else if(g->drive_dialogue_step==1 && g->scene_time>10.0f) {
        set_message(g,"EU: DISSERAM QUE A EQUIPE FOI TRANSFERIDA.",4.0f);g->drive_dialogue_step=2;
    } else if(g->drive_dialogue_step==2 && g->scene_time>20.0f) {
        set_message(g,"EU: ENTAO POR QUE A TORRE AINDA ESTA SENDO VIGIADA?",4.5f);g->drive_dialogue_step=3;
    }
    if(g->car_z<=59.0f) {
        g->car_z=59.0f;g->car_speed=0.0f;
        g->scene=SCENE_ARRIVAL;g->scene_time=0.0f;
        set_message(g,"CHEGUEI. A TORRE FICA A POUCOS METROS.",4.0f);
    }
}

static bool tower_crossing_blocked(const Game *g,float ox,float oz,float nx,float nz) {
    const float left=65.0f,right=75.0f,front=58.0f,back=50.0f;
    bool old_in=ox>left&&ox<right&&oz<front&&oz>back;
    bool new_in=nx>left&&nx<right&&nz<front&&nz>back;
    if(old_in==new_in)return false;
    if(!old_in&&new_in) {
        if(oz>=front&&nz<front) return !g->tower_door_open || fabsf(nx-70.0f)>1.1f;
        return true;
    }
    if(old_in&&!new_in) {
        if(oz<back&&nz>=back)return true;
        if(oz>front&&nz<=front)return false;
        return true;
    }
    return false;
}

static void collect_story_letter(Game *g,int i) {
    if(!g||i<0||i>=STORY_LETTER_COUNT)return;
    uint64_t bit=1ULL<<(unsigned int)i;
    if(g->letter_mask&bit)return;
    g->letter_mask|=bit;
    g->letters_collected++;
    g->day_letter_collected++;
    g->last_letter_index=i;
    const StoryLetter *l=&world_story_letters()[i];
    char msg[160];snprintf(msg,sizeof(msg),"DOCUMENTO %02d/40: %s",g->letters_collected,l->title);
    set_message(g,msg,3.0f);
    if(g->day_letter_collected>=g->day_letter_total)
        set_message(g,"TODOS OS DOCUMENTOS DESTA AREA FORAM ENCONTRADOS. FOTOGRAFE A EVIDENCIA.",5.0f);
}

static bool try_take_cabin_photo(Game *g) {
    if(!g || g->current_day<4 || g->cabin_photo_taken) return false;
    /* Fotografia opcional do quarto: nao substitui a evidencia obrigatoria do setor. */
    if(sg_dist2(g->player_x,g->player_z,4.15f,-3.05f)>5.0f*5.0f) return false;
    g->cabin_photo_taken=true;
    g->evidence_photo_mask|=1u<<14;
    g->camera_flash_timer=0.22f;
    g->flicker_timer=1.0f;
    set_message(g,"FOTO EXTRA: A IMAGEM REVELA O SUPERVISOR AO LADO DOS FUNCIONARIOS DESAPARECIDOS.",5.0f);
    return true;
}

static void try_take_photo(Game *g) {
    if(!g||g->current_day<1||g->current_day>CAMPAIGN_DAY_COUNT)return;
    int ai=current_story_area(g);if(ai<0)return;
    const StoryArea *a=&world_story_areas()[ai];
    if(g->day_letter_collected<g->day_letter_total) {
        set_message(g,"LEIA TODOS OS DOCUMENTOS DA AREA ANTES DE FOTOGRAFAR.",2.7f);return;
    }
    if(sg_dist2(g->player_x,g->player_z,a->evidence_x,a->evidence_z)>7.0f*7.0f) {
        set_message(g,"NAO HA UMA EVIDENCIA CLARA NESTE ENQUADRAMENTO.",2.5f);return;
    }
    if(g->day_photo_taken) { set_message(g,"A EVIDENCIA JA FOI REGISTRADA.",2.0f);return; }
    g->day_photo_taken=true;
    g->evidence_photo_mask|=1u<<(unsigned int)(g->current_day-1);
    g->camera_flash_timer=0.22f;
    if(g->current_day==CAMPAIGN_DAY_COUNT) {
        g->final_photo_taken=true;g->final_chase=true;
        g->enemy_active=true;g->enemy_has_appeared=true;
        g->enemy_x=a->evidence_x+7.5f;g->enemy_z=a->evidence_z-4.0f;
        g->player_yaw=atan2f(g->enemy_x-g->player_x,g->enemy_z-g->player_z);
        g->enemy_reveal_timer=1.2f;g->enemy_cooldown=0.0f;
        g->scene=SCENE_CHASE;g->scene_time=0.0f;
        set_message(g,"O FLASH ILUMINA O HOMEM. ELE COMECa A CORRER. VOLTE PARA A TORRE!",5.0f);
    } else if(game_story_day_complete(g)) {
        set_message(g,"FOTOGRAFIA REGISTRADA. VOLTE A TORRE E ENVIE O RELATORIO.",5.0f);
    } else {
        set_message(g,"EVIDENCIA FOTOGRAFADA. AINDA HA DOCUMENTOS A PROCURAR.",3.5f);
    }
}

static void update_exploration(Game *g,const InputState *in,float dt) {
    float turn=(float)in->mouse_dx*0.0036f+in->look_x*dt*2.0f;
    if(key_down(in,KEY_LEFT)||key_down(in,KEY_Q))turn-=1.8f*dt;
    if(key_down(in,KEY_RIGHT))turn+=1.8f*dt;
    g->player_yaw=fmodf(g->player_yaw+turn,2.0f*PI_F);
    g->player_pitch=sg_clampf(g->player_pitch-in->look_y*dt*1.4f,-0.55f,0.55f);

    float forward=0.0f,strafe=0.0f;
    if(key_down(in,KEY_W)||key_down(in,KEY_UP))forward+=1.0f;
    if(key_down(in,KEY_S)||key_down(in,KEY_DOWN))forward-=1.0f;
    if(key_down(in,KEY_A))strafe-=1.0f;
    if(key_down(in,KEY_D))strafe+=1.0f;
    forward+=in->move_y;strafe+=in->move_x;
    float move_len=sqrtf(forward*forward+strafe*strafe);
    if(move_len>1.0f){forward/=move_len;strafe/=move_len;}
    bool sprint=(key_down(in,KEY_SHIFT)||in->pad_rt)&&forward>0.1f&&g->stamina>1.0f;
    float speed=g->crouched?1.65f:(sprint?5.8f:3.2f);
    if(sprint)g->stamina=sg_clampf(g->stamina-27.0f*dt,0,100);
    else g->stamina=sg_clampf(g->stamina+17.0f*dt,0,100);
    g->camera_bob+=dt*(move_len>0.1f?(sprint?12.0f:8.0f):1.0f);
    float fwdx=sinf(g->player_yaw),fwdz=cosf(g->player_yaw);
    float sidex=cosf(g->player_yaw),sidez=-sinf(g->player_yaw);
    float nx=g->player_x+(fwdx*forward+sidex*strafe)*speed*dt;
    float nz=g->player_z+(fwdz*forward+sidez*strafe)*speed*dt;
    nx=sg_clampf(nx,-405.0f,405.0f);nz=sg_clampf(nz,-390.0f,475.0f);
    (void)world_resolve_tree_collisions(&nx,&nz,0.42f);
    if(!cabin_crossing_blocked(g,g->player_x,g->player_z,nx,nz) &&
       !tower_crossing_blocked(g,g->player_x,g->player_z,nx,nz)) {
        g->player_x=nx;g->player_z=nz;
    }

    /* Descobrir nome so acontece quando o jogador chega fisicamente ao lugar. */
    const StoryArea *areas=world_story_areas();
    for(int i=0;i<STORY_AREA_COUNT;i++) {
        unsigned int bit=1u<<(unsigned int)i;
        if(!(g->discovered_areas&bit) && sg_dist2(g->player_x,g->player_z,areas[i].x,areas[i].z)<20.0f*20.0f) {
            g->discovered_areas|=bit;
            /* Cada setor entrega uma primeira pista ambiental ao ser descoberto. */
            if(areas[i].day==g->current_day || areas[i].day==0) {
                char reveal[144];
                snprintf(reveal,sizeof(reveal),"%.48s: %.88s",areas[i].name,areas[i].clue);
                set_message(g,reveal,4.5f);
            }
        }
    }

    if(flashlight_pressed(in)) {
        if(g->flashlight_charge>0.5f)g->flashlight_on=!g->flashlight_on;
        else set_message(g,"A LANTERNA ESTA SEM BATERIA.",2.0f);
    }
    if(g->flashlight_on) {
        g->flashlight_charge=sg_clampf(g->flashlight_charge-0.055f*dt,0,100);
        if(g->flashlight_charge<=0.01f){g->flashlight_on=false;set_message(g,"A LANTERNA APAGOU.",2.5f);}
    }
    if(key_pressed(in,KEY_CTRL)||in->pad_b)g->crouched=!g->crouched;

    /* Porta da guarita e retorno obrigatorio ao posto entre os dias. */
    if(interact_pressed(in) && sg_dist2(g->player_x,g->player_z,70.0f,59.0f)<3.2f*3.2f) {
        g->tower_door_open=!g->tower_door_open;
        set_message(g,g->tower_door_open?"A PORTA DA TORRE ESTA ABERTA.":"VOCE TRANCou A PORTA DA TORRE.",2.2f);
    } else if(interact_pressed(in) && sg_dist2(g->player_x,g->player_z,70.0f,54.0f)<5.8f*5.8f) {
        if(game_story_day_complete(g)) {
            if(g->current_day<CAMPAIGN_DAY_COUNT)advance_story_day(g);
            else set_message(g,"A ULTIMA TRANSMISSAO FOI ENVIADA. AGORA SAIA DA FLORESTA.",4.0f);
        } else if(g->day_letter_collected>=g->day_letter_total && !g->day_photo_taken) {
            set_message(g,"AINDA FALTA FOTOGRAFAR A EVIDENCIA DA AREA.",3.0f);
        } else {
            set_message(g,"O RELATORIO DO DIA AINDA ESTA INCOMPLETO.",2.5f);
        }
    } else if(interact_pressed(in)) {
        bool found=false;
        const StoryLetter *letters=world_story_letters();
        for(int i=0;i<STORY_LETTER_COUNT;i++) {
            if(letters[i].day!=g->current_day || (g->letter_mask&(1ULL<<(unsigned int)i)))continue;
            if(sg_dist2(g->player_x,g->player_z,letters[i].x,letters[i].z)<2.7f*2.7f) {
                collect_story_letter(g,i);found=true;break;
            }
        }
        if(!found) {
            const GraveSite *graves=world_grave_sites();
            for(int i=0;i<GRAVE_COUNT;i++) {
                if(!(g->grave_mask&(1u<<(unsigned int)i)) && sg_dist2(g->player_x,g->player_z,graves[i].x,graves[i].z)<3.8f*3.8f) {
                    g->grave_mask|=1u<<(unsigned int)i;
                    set_message(g,graves[i].epitaph,4.0f);found=true;break;
                }
            }
        }
        if(!found)set_message(g,"NAO HA NADA PARA EXAMINAR AQUI.",1.8f);
    }
    if(camera_pressed(in) && !try_take_cabin_photo(g))try_take_photo(g);

    /* Eventos psicologicos sutis: audio, luz e objetos mudam sem mostrar monstros. */
    bool near_cabin=sg_dist2(g->player_x,g->player_z,0.0f,0.0f)<42.0f*42.0f;
    if(near_cabin && g->current_day>=4 && g->cabin_event_step<3) {
        float since=g->elapsed-g->last_cabin_event_time;
        if(g->cabin_event_step==0 && since>2.5f) {
            g->flicker_timer=1.2f;set_message(g,"O RADIO DA CASA REPETE SEU NOME, MAS NINGUEM ESTA NA FREQUENCIA.",4.0f);
            g->cabin_event_step=1;g->last_cabin_event_time=g->elapsed;
        } else if(g->cabin_event_step==1 && since>7.0f) {
            set_message(g,"HA PEGADAS MOLHADAS NO CHAO. ELAS TERMINAM NA PAREDE.",4.0f);
            g->cabin_event_step=2;g->last_cabin_event_time=g->elapsed;
        } else if(g->cabin_event_step==2 && since>8.0f) {
            g->flicker_timer=1.8f;set_message(g,"ALGUEM MEXEU NOS OBJETOS ENQUANTO VOCE ESTAVA FORA.",4.0f);
            g->cabin_event_step=3;g->last_cabin_event_time=g->elapsed;
        }
    }
    if(map_pressed(in)){g->scene=SCENE_MAP;g->scene_time=0;}
    else if(journal_pressed(in)){g->scene=SCENE_JOURNAL;g->scene_time=0;}
}

static void update_enemy(Game *g,float dt) {
    if(!g->enemy_active||!g->enemy_has_appeared)return;
    if(g->enemy_reveal_timer>0.0f)g->enemy_reveal_timer-=dt;
    float dx=g->player_x-g->enemy_x,dz=g->player_z-g->enemy_z;
    float dist=sqrtf(dx*dx+dz*dz);g->enemy_distance=dist;
    float inv=dist>0.001f?1.0f/dist:0.0f;
    float lookdot=(dx*sinf(g->player_yaw)+dz*cosf(g->player_yaw))*inv;
    g->enemy_visible=dist<70.0f&&lookdot>0.62f&&g->enemy_reveal_timer<=0.0f;
    g->scare_intensity=sg_clampf((22.0f-dist)/22.0f,0,1);
    if(g->final_chase) {
        if(dist>1.7f) {
            float step=2.75f*dt;
            float tx=g->enemy_x+dx*inv*step,tz=g->enemy_z+dz*inv*step;
            (void)world_resolve_tree_collisions(&tx,&tz,0.40f);
            g->enemy_x=tx;g->enemy_z=tz;
        }
        if(sg_dist2(g->player_x,g->player_z,70.0f,54.0f)<11.0f*11.0f) {
            g->scene=SCENE_FINISHED;g->scene_time=0;
            set_message(g,"A PORTA DA TORRE FECHA. A FLORESTA FICA DO OUTRO LADO.",8.0f);
            return;
        }
        if(dist<1.75f&&g->enemy_reveal_timer<=0.0f) {
            g->scene=SCENE_DEAD;g->scene_time=0;set_message(g,"O HOMEM ALCANCOU VOCE.",6.0f);
        }
    }
}

void game_update(Game *g,const InputState *in,float dt) {
    if(!g||!in)return;
    if(dt<0)dt=0;
    if(dt>0.08f)dt=0.08f;
    g->elapsed+=dt;
    g->scene_time+=dt;
    if(g->message_timer>0)g->message_timer-=dt;
    if(g->flicker_timer>0)g->flicker_timer=sg_clampf(g->flicker_timer-dt,0,10);
    if(g->camera_flash_timer>0)g->camera_flash_timer=sg_clampf(g->camera_flash_timer-dt,0,1);

    if(g->scene==SCENE_MENU) {
        if(key_pressed(in,KEY_UP))g->menu_selection=(g->menu_selection+4)%5;
        if(key_pressed(in,KEY_DOWN))g->menu_selection=(g->menu_selection+1)%5;
        if(key_pressed(in,KEY_ENTER)||in->pad_a||in->pad_start) {
            if(g->menu_selection==0)game_start(g);
            else if(g->menu_selection==1) set_message(g,"AINDA NAO HA UM ARQUIVO DE SALVAMENTO.",3.0f);
            else if(g->menu_selection==2) set_message(g,"OPCOES: X LANTERNA, RT CORRER.",4.0f);
            else if(g->menu_selection==3) { g->show_controls=!g->show_controls; }
            else set_message(g,"SETE FRAGMENTOS - PROJETO INDEPENDENTE.",3.0f);
        }
        return;
    }
    if(g->scene==SCENE_DRIVING) {
        update_drive(g,in,dt);
        return;
    }
    if(g->scene==SCENE_ARRIVAL) {
        if(g->scene_time>1.0f && g->drive_dialogue_step==3) {
            set_message(g,"NARRADOR: VOU FICAR NA TORRE. OBSERVAR, REGISTRAR E REPORTAR.",4.0f);g->drive_dialogue_step=4;
        }
        if(g->scene_time>5.5f) {
            g->scene=SCENE_EXPLORING;g->scene_time=0.0f;
            g->player_x=70.0f;g->player_z=62.0f;g->player_yaw=PI_F;
            g->discovered_areas|=1u<<15; /* torre/base descoberta */
            set_message(g,"DIA 01/14 — LOCALIZE O SETOR DESCONHECIDO NO MAPA.",5.0f);
        }
        return;
    }
    if(g->scene==SCENE_CHASE) {
        update_exploration(g,in,dt);
        if(g->scene==SCENE_CHASE)update_enemy(g,dt);
        return;
    }
    if(g->scene==SCENE_CRASHED) {
        if(interact_pressed(in)) {
            g->scene=SCENE_EXPLORING;
            g->scene_time=0;
            g->player_x=g->car_x+3.4f;
            g->player_z=g->car_z+1.0f;
            g->player_yaw=PI_F;
            set_message(g,"A CABANA ESTA A FRENTE. INVESTIGUE O INTERIOR.",5.5f);
        }
        return;
    }
    if(g->scene==SCENE_MAP||g->scene==SCENE_JOURNAL) {
        if(cancel_pressed(in)||map_pressed(in)||journal_pressed(in)) {
            g->scene=g->final_chase?SCENE_CHASE:SCENE_EXPLORING;
            g->scene_time=0;
        }
        return;
    }
    if(g->scene==SCENE_DEAD) {
        if(key_pressed(in,KEY_ENTER)||interact_pressed(in))game_start(g);
        if(cancel_pressed(in))g->scene=SCENE_MENU;
        return;
    }
    if(g->scene==SCENE_FINISHED) {
        if(key_pressed(in,KEY_ENTER)||interact_pressed(in))g->scene=SCENE_MENU;
        return;
    }
    if(g->scene==SCENE_EXPLORING) {
        if(pause_pressed(in)) { g->paused=!g->paused; return; }
        if(g->paused) {
            if(interact_pressed(in))g->paused=false;
            return;
        }
        update_exploration(g,in,dt);
        update_enemy(g,dt);

    }
}

static void render_man(Renderer *r,const Game *g) {
    if(!g->enemy_has_appeared)return;
    float x=g->enemy_x,z=g->enemy_z,y=world_height(x,z);
    float dist=sqrtf(sg_dist2(x,z,g->player_x,g->player_z));
    if(dist>95.0f)return;
    /* Um homem comum, de casaco de campo: nao e uma criatura sobrenatural. */
    uint32_t coat=C(31,39,35),pants=C(24,29,27),skin=C(100,91,78),shirt=C(64,68,60);
    renderer_box(r,sg_v3(x,y+1.43f,z),sg_v3(0.86f,1.22f,0.48f),coat);
    renderer_box(r,sg_v3(x,y+2.20f,z+0.025f),sg_v3(0.39f,0.48f,0.38f),skin);
    renderer_box(r,sg_v3(x,y+2.44f,z-0.01f),sg_v3(0.43f,0.20f,0.42f),C(27,30,27));
    renderer_box(r,sg_v3(x,y+1.65f,z-0.252f),sg_v3(0.22f,0.72f,0.018f),shirt);
    renderer_line3(r,sg_v3(x-0.40f,y+1.86f,z),sg_v3(x-0.58f,y+0.92f,z-0.05f),0.16f,coat);
    renderer_line3(r,sg_v3(x+0.40f,y+1.86f,z),sg_v3(x+0.56f,y+0.92f,z-0.05f),0.16f,coat);
    renderer_line3(r,sg_v3(x-0.18f,y+0.86f,z),sg_v3(x-0.22f,y+0.10f,z),0.18f,pants);
    renderer_line3(r,sg_v3(x+0.18f,y+0.86f,z),sg_v3(x+0.24f,y+0.10f,z),0.18f,pants);
}

static int map_x(float x,int x0,int w) { return x0+(int)((x+420.0f)/840.0f*w); }
static int map_y(float z,int y0,int h) { return y0+(int)((480.0f-z)/880.0f*h); }

static void render_map(Renderer *r,const Game *g) {
    const int x0=9,y0=25,w=r->width-18,h=r->height-52;
    renderer_rect(r,0,0,r->width,r->height,C(8,12,11));
    renderer_rect(r,4,4,r->width-8,r->height-8,C(29,37,31));
    renderer_rect(r,6,6,r->width-12,r->height-12,C(13,20,17));
    renderer_text(r,12,11,"CARTOGRAFIA DA RESERVA",C(224,216,190),1);
    char day[24];snprintf(day,sizeof(day),"DIA %02d/14",g->current_day);
    renderer_text(r,r->width-58,11,day,C(205,190,156),1);
    renderer_rect(r,x0,y0,w,h,C(29,43,34));
    /* Textura topografica discreta e linhas de nivel. */
    for(int k=0;k<8;k++) {
        int yy=y0+12+k*(h-24)/7;
        renderer_line2(r,x0+2,yy,x0+w-2,yy,C(39,55,42));
    }
    int nr=0;const RoadSeg *roads=world_roads(&nr);
    for(int i=0;i<nr;i++)renderer_line2(r,map_x(roads[i].ax,x0,w),map_y(roads[i].az,y0,h),map_x(roads[i].bx,x0,w),map_y(roads[i].bz,y0,h),C(135,119,84));
    const StoryArea *areas=world_story_areas();
    for(int i=0;i<STORY_AREA_COUNT;i++) {
        int sx=map_x(areas[i].x,x0,w),sy=map_y(areas[i].z,y0,h);
        bool known=(g->discovered_areas&(1u<<(unsigned int)i))!=0;
        renderer_rect(r,sx-2,sy-2,5,5,known?C(211,194,148):C(178,188,166));
        if(known) {
            if(i==0) {
                renderer_text(r,sx-25,sy+8,"ACAMPAMENTO",C(226,218,187),1);
                renderer_text(r,sx-25,sy+16,"DOS VIGIAS",C(226,218,187),1);
            } else {
                int label_x=sx+4, label_y=sy+3;
                if(i==14) { label_x=sx-68; label_y=sy-9; }
                renderer_text(r,label_x,label_y,areas[i].name,C(226,218,187),1);
            }
        } else {
            /* Marcador de interrogação legível, sem revelar o nome do lugar. */
            renderer_rect(r,sx-4,sy-5,9,11,C(39,51,42));
            renderer_rect(r,sx-4,sy-5,9,1,C(105,119,91));
            renderer_text(r,sx-2,sy-4,"?",C(238,220,172),1);
        }
    }
    /* Torre: base conhecida desde a chegada. */
    int tx=map_x(70,x0,w),ty=map_y(54,y0,h);
    renderer_rect(r,tx-3,ty-3,7,7,C(200,132,78));
    if(g->discovered_areas&(1u<<15))renderer_text(r,tx-48,ty-17,"TORRE DE VIGIA",C(238,205,150),1);
    const GraveSite *graves=world_grave_sites();
    for(int i=0;i<GRAVE_COUNT;i++) {
        int sx=map_x(graves[i].x,x0,w),sy=map_y(graves[i].z,y0,h);
        bool near=sg_dist2(g->player_x,g->player_z,graves[i].x,graves[i].z)<23.0f*23.0f;
        if(near) { renderer_rect(r,sx-2,sy-2,5,5,C(125,145,139));renderer_text(r,sx+3,sy-3,"+",C(174,190,180),1); }
    }
    /* O icone de carta so surge no mapa quando o jogador esta proximo dela. */
    const StoryLetter *letters=world_story_letters();
    for(int i=0;i<STORY_LETTER_COUNT;i++) {
        if(g->letter_mask&(1ULL<<(unsigned int)i))continue;
        if(letters[i].day!=g->current_day)continue;
        if(sg_dist2(g->player_x,g->player_z,letters[i].x,letters[i].z)>34.0f*34.0f)continue;
        int sx=map_x(letters[i].x,x0,w),sy=map_y(letters[i].z,y0,h);
        renderer_rect(r,sx-2,sy-2,5,4,C(227,215,178));
        renderer_line2(r,sx-2,sy-2,sx,sy,C(119,104,77));
    }
    int px=map_x(g->player_x,x0,w),py=map_y(g->player_z,y0,h);
    renderer_rect(r,px-3,py-3,7,7,C(247,229,177));
    renderer_line2(r,px-5,py,px+5,py,C(247,229,177));
    renderer_line2(r,px,py-5,px,py+5,C(247,229,177));
    renderer_text(r,12,r->height-17,"M/Y/B FECHA  |  PAPEL: SOMENTE QUANDO PROXIMO",C(194,202,184),1);
}

static void render_wrapped(Renderer *r,int x,int y,int max_chars,const char *text,uint32_t color) {
    char line[72];int len=0,row=0;
    while(*text && row<6) {
        while(*text==' ')text++;
        const char *word=text;int wn=0;while(word[wn]&&word[wn]!=' ')wn++;
        if(len>0 && len+1+wn>max_chars) { line[len]='\0';renderer_text(r,x,y+row*13,line,color,1);row++;len=0; }
        if(wn>max_chars)wn=max_chars;
        if(len>0)line[len++]=' ';
        memcpy(line+len,word,(size_t)wn);len+=wn;text+=wn;
    }
    if(len>0&&row<6){line[len]='\0';renderer_text(r,x,y+row*13,line,color,1);}
}

static void render_journal(Renderer *r,const Game *g) {
    renderer_rect(r,0,0,r->width,r->height,C(10,13,12));
    renderer_rect(r,19,10,r->width-38,r->height-20,C(44,37,29));
    renderer_rect(r,23,14,r->width-46,r->height-28,C(193,180,144));
    renderer_text_center(r,22,"ARQUIVO DE CAMPO",C(53,46,34),1);
    renderer_line2(r,34,39,r->width-34,39,C(112,94,65));
    if(g->last_letter_index>=0 && g->last_letter_index<STORY_LETTER_COUNT) {
        const StoryLetter *l=&world_story_letters()[g->last_letter_index];
        renderer_text(r,34,50,l->title,C(48,42,32),1);
        render_wrapped(r,34,70,43,l->body,C(52,46,37));
    } else {
        renderer_text(r,34,52,"CONTRATO DE VIGILANCIA — 14 DIAS",C(48,42,32),1);
        render_wrapped(r,34,72,43,"Sua tarefa e observar a reserva, registrar ocorrencias e enviar um relatorio ao fim de cada turno. Nao saia das trilhas sem avisar a central.",C(52,46,37));
    }
    renderer_text(r,34,r->height-31,"R: FOTOGRAFAR   E: EXAMINAR   J: FECHAR",C(52,46,37),1);
}

static void render_menu(Renderer *r,const Game *g) {
    /* The cabin remains visible on the right; only a compact title plate is opaque. */
    renderer_rect(r,7,17,132,166,C(5,9,10));
    renderer_rect(r,9,19,128,162,C(15,21,20));
    renderer_text(r,23,31,"SETE",C(190,194,174),2);
    renderer_text(r,23,49,"FRAGMENTOS",C(204,194,162),1);
    renderer_line2(r,22,66,124,66,C(68,78,66));
    renderer_text(r,22,76,"14 DIAS DE VIGILANCIA.",C(118,135,119),1);
    renderer_text(r,22,88,"40 REGISTROS PERDIDOS.",C(118,135,119),1);
    const char *items[5]={"NOVO JOGO","CONTINUAR","OPCOES","CONTROLES","CREDITOS"};
    for(int i=0;i<5;i++) {
        uint32_t c=i==g->menu_selection?C(231,215,170):C(132,143,126);
        if(i==g->menu_selection)renderer_text(r,17,111+i*13,">",C(181,79,67),1);
        renderer_text(r,27,111+i*13,items[i],c,1);
    }
    renderer_text(r,18,179,"A: SELECIONAR",C(104,119,105),1);
    if(g->show_controls) {
        renderer_rect(r,151,151,160,35,C(5,9,10));
        renderer_text(r,157,158,"E EXAMINAR  R FOTOGRAFAR",C(152,163,144),1);
        renderer_text(r,157,171,"F LANTERNA  R FOTO  M MAPA",C(152,163,144),1);
    }
}

static void render_hud(Renderer *r,const Game *g) {
    char objective[112];
    if(g->scene==SCENE_DRIVING) {
        snprintf(objective,sizeof(objective),"OBJETIVO: SIGA A ESTRADA ATE A TORRE DE VIGIA");
    } else if(g->scene==SCENE_ARRIVAL) {
        snprintf(objective,sizeof(objective),"OBJETIVO: CHEGUE A TORRE E INICIE O PRIMEIRO TURNO");
    } else if(g->scene==SCENE_CHASE) {
        snprintf(objective,sizeof(objective),"OBJETIVO: FUJA DO HOMEM E VOLTE A TORRE");
    } else {
        int ai=current_story_area(g);
        const StoryArea *areas=world_story_areas();
        if(game_story_day_complete(g))snprintf(objective,sizeof(objective),"OBJETIVO: VOLTE A TORRE E ENVIE O RELATORIO");
        else if(g->day_letter_collected>=g->day_letter_total)snprintf(objective,sizeof(objective),"OBJETIVO: FOTOGRAFE A EVIDENCIA DA AREA");
        else if(ai>=0 && (g->discovered_areas&(1u<<(unsigned int)ai)))
            snprintf(objective,sizeof(objective),"DIA %02d/14 - INVESTIGUE: %s",g->current_day,areas[ai].name);
        else snprintf(objective,sizeof(objective),"DIA %02d/14 - LOCALIZE A AREA MARCADA COM ? NO MAPA",g->current_day);
    }
    renderer_rect(r,5,5,r->width-10,17,C(7,10,10));
    renderer_text(r,10,11,objective,C(222,215,190),1);
    if(g->message_timer>0.0f) {
        int len=(int)strlen(g->message),w=len*6+12;if(w>r->width-10)w=r->width-10;
        renderer_rect(r,(r->width-w)/2,r->height-23,w,15,C(8,11,11));
        renderer_text_center(r,r->height-18,g->message,C(230,222,198),1);
    }
}

static void render_cockpit(Renderer *r) {
    int y=r->height-30;
    renderer_rect(r,0,y,r->width,30,C(16,20,20));
    renderer_rect(r,0,y,r->width,2,C(69,73,67));
    renderer_rect(r,18,y+8,74,16,C(31,38,35));
    renderer_rect(r,r->width-92,y+8,74,16,C(31,38,35));
    renderer_circle(r,r->width/2,r->height+9,23,C(43,47,43));
    renderer_circle(r,r->width/2,r->height+9,17,C(13,16,15));
    renderer_line2(r,24,y+7,52,y+2,C(81,88,78));
    renderer_line2(r,r->width-24,y+7,r->width-52,y+2,C(81,88,78));
}

void game_render(Renderer *r,const Game *g) {
    if(!r||!g)return;
    Vec3 cam;float yaw=g->player_yaw;bool flash=g->flashlight_on;
    bool in_car=(g->scene==SCENE_DRIVING||g->scene==SCENE_ARRIVAL);
    if(g->scene==SCENE_MENU) {
        cam=sg_v3(0.0f,world_height(0,0)+2.65f,19.0f);yaw=PI_F;flash=true;
    } else if(in_car) {
        cam=sg_v3(g->car_x,world_height(g->car_x,g->car_z)+1.30f,g->car_z);
        yaw=g->car_yaw;flash=false;
    } else {
        float bob=(g->scene==SCENE_EXPLORING||g->scene==SCENE_CHASE)?sinf(g->camera_bob)*0.035f:0.0f;
        cam=sg_v3(g->player_x,world_height(g->player_x,g->player_z)+(g->crouched?0.95f:1.65f)+bob,g->player_z);
    }
    float pitch=(g->scene==SCENE_EXPLORING||g->scene==SCENE_CHASE||g->scene==SCENE_MAP)?g->player_pitch:0.0f;
    renderer_begin(r,cam,yaw,pitch,flash);
    if(g->scene==SCENE_MENU||in_car||g->scene==SCENE_EXPLORING||g->scene==SCENE_MAP||g->scene==SCENE_CHASE) {
        if(g->scene!=SCENE_MAP)world_render(r,g);
        if(g->scene==SCENE_CHASE)render_man(r,g);
    }
    if((g->scene==SCENE_EXPLORING||g->scene==SCENE_CHASE)&&g->flicker_timer>0.0f&&fmodf(g->elapsed*8.0f,1.0f)<0.17f)
        renderer_rect(r,0,0,r->width,r->height,C(3,4,5));
    if(g->scene==SCENE_MENU)render_menu(r,g);
    else if(g->scene==SCENE_MAP)render_map(r,g);
    else if(g->scene==SCENE_JOURNAL)render_journal(r,g);
    else if(g->scene==SCENE_DEAD) {
        renderer_rect(r,0,0,r->width,r->height,C(7,3,5));
        renderer_text_center(r,62,"VOCE FOI ALCANCADO",C(177,83,76),2);
        renderer_text_center(r,101,"OS ARQUIVOS FICARAM NA FLORESTA.",C(152,142,129),1);
        renderer_text_center(r,132,"A: TENTAR NOVAMENTE",C(204,193,164),1);
        renderer_text_center(r,148,"B: MENU",C(125,133,122),1);
    } else if(g->scene==SCENE_FINISHED) {
        renderer_rect(r,0,0,r->width,r->height,C(4,7,8));
        renderer_text_center(r,45,"14 DIAS DE SILENCIO",C(197,207,183),2);
        renderer_text_center(r,80,"AS QUARENTA CARTAS CONTAM A VERDADE.",C(172,181,161),1);
        renderer_text_center(r,100,"O HOMEM FOI IDENTIFICADO. A TORRE ESTA FECHADA.",C(172,181,161),1);
        renderer_text_center(r,142,"A: MENU PRINCIPAL",C(204,192,160),1);
    } else {
        if(in_car)render_cockpit(r);
        render_hud(r,g);
        if(g->camera_flash_timer>0.0f)renderer_rect(r,0,0,r->width,r->height,C(245,241,218));
        if(g->paused) {
            renderer_rect(r,55,55,210,88,C(6,9,10));
            renderer_text_center(r,69,"PAUSADO",C(211,209,187),2);
            renderer_text_center(r,100,"A OU START: CONTINUAR",C(183,189,169),1);
        }
    }
}

bool game_self_test(void) {
    Game g;game_init(&g);if(g.scene!=SCENE_MENU)return false;
    game_start(&g);
    if(g.scene!=SCENE_DRIVING||g.current_day!=1||g.day_letter_total!=3)return false;
    if(game_story_day_letter_count(14)!=4||game_story_day_letter_count(11)!=2)return false;
    const StoryLetter *l=world_story_letters();
    uint64_t seen=0;int total=0;
    for(int i=0;i<STORY_LETTER_COUNT;i++) {
        if(l[i].day<1||l[i].day>14||l[i].area<0||l[i].area>=14)return false;
        if(seen&(1ULL<<(unsigned int)i))return false;
        seen|=1ULL<<(unsigned int)i;total++;
    }
    if(total!=40||seen!=((1ULL<<40)-1ULL))return false;
    g.day_letter_collected=2;g.day_photo_taken=true;
    if(game_story_day_complete(&g))return false;
    g.day_letter_collected=3;
    if(!game_story_day_complete(&g))return false;
    g.day_photo_taken=false;g.day_letter_collected=0;
    const StoryArea *a=world_story_areas();
    if(a[0].day!=1||a[13].day!=14||a[14].day!=0)return false;
    InputState in;memset(&in,0,sizeof(in));
    /* Intro reaches the tower automatically without a crash or forced exit. */
    for(int i=0;i<3000&&g.scene==SCENE_DRIVING;i++)game_update(&g,&in,0.016f);
    if(g.scene!=SCENE_ARRIVAL||g.car_z>60.0f)return false;
    for(int i=0;i<400;i++)game_update(&g,&in,0.016f);
    if(g.scene!=SCENE_EXPLORING||sg_dist2(g.player_x,g.player_z,70,62)>0.1f)return false;
    /* Map is modal, demand-opened, and closes without advancing the story. */
    memset(&in,0,sizeof(in));in.pressed[KEY_M]=true;game_update(&g,&in,1.0f/60.0f);
    if(g.scene!=SCENE_MAP||g.current_day!=1)return false;
    memset(&in,0,sizeof(in));in.pressed[KEY_M]=true;game_update(&g,&in,1.0f/60.0f);
    if(g.scene!=SCENE_EXPLORING)return false;
    /* The day cannot advance without every letter and its evidence photo. */
    if(game_story_day_complete(&g))return false;
    g.day_letter_collected=g.day_letter_total;g.day_photo_taken=false;
    if(game_story_day_complete(&g))return false;
    g.day_photo_taken=true;if(!game_story_day_complete(&g))return false;
    /* Camera trigger and campaign data contain exactly 40 story documents. */
    if(world_story_letter_count()!=40)return false;
    int grave_count=0;(void)world_grave_sites();grave_count=GRAVE_COUNT;
    if(grave_count<10)return false;
    return true;
}
