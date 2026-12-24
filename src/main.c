#include "engine/engine.h"
#include "platform/platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef SETE_XENON
#include <ppc/timebase.h>
#endif

static void print_help(const char *exe) {
    printf("SETE FRAGMENTOS - CAMPANHA 14 DIAS\n\n");
    printf("Uso: %s [opcao]\n",exe);
    printf("  (sem opcao)       abre o jogo\n");
    printf("  --self-test       executa testes de progressao\n");
    printf("  --snapshot ARQ    gera uma imagem PPM da cabana\n");
    printf("  --snapshot-forest ARQ gera uma imagem PPM da floresta\n");
    printf("  --snapshot-menu ARQ gera o menu com a cabana ao fundo\n");
    printf("  --snapshot-map ARQ gera o mapa em tela cheia\n");
    printf("  --snapshot-grave ARQ gera uma previa de um tumulo\n");
    printf("  --snapshot-tower ARQ gera o interior da torre\n");
    printf("  --snapshot-cabin-inside ARQ gera o interior da cabana\n");
    printf("  --snapshot-chase ARQ gera a previa da perseguição final\n");
    printf("  --snapshot-drive ARQ gera a camera em primeira pessoa do carro\n");
    printf("  --help            mostra esta ajuda\n\n");
    printf("Controles PC: WASD, mouse/setas, E interagir, F lanterna, R foto, SHIFT correr, M mapa, J diario, ESC pausa. Controle: A interage, LB foto, X lanterna, Y mapa.\n");
}

static bool make_snapshot(const char *path,bool forest) {
    Renderer r;
    if(!renderer_init(&r,GAME_W,GAME_H))return false;
    Game g;game_init(&g);game_start(&g);
    g.scene=SCENE_EXPLORING;
    g.current_day=1;g.day_letter_total=3;
    g.discovered_areas=(1u<<15);
    if(forest) {
        /* Art-review view near the new watchtower base and dense woodland. */
        g.player_x=-120.0f;g.player_z=260.0f;g.player_yaw=0.65f;
    } else {
        /* Art-review view of the cabin at the original clearing. */
        g.player_x=0.0f;g.player_z=11.0f;g.player_yaw=PI_F;
        g.door_open=true;
    }
    g.message_timer=0;
    game_render(&r,&g);
    renderer_flush(&r);
    bool ok=renderer_write_ppm(&r,path);
    renderer_destroy(&r);
    return ok;
}

static bool make_menu_snapshot(const char *path) {
    Renderer r;
    if(!renderer_init(&r,GAME_W,GAME_H))return false;
    Game g; game_init(&g);
    game_render(&r,&g);
    renderer_flush(&r);
    bool ok=renderer_write_ppm(&r,path);
    renderer_destroy(&r);
    return ok;
}

static bool make_map_snapshot(const char *path) {
    Renderer r;
    if(!renderer_init(&r,GAME_W,GAME_H))return false;
    Game g; game_init(&g);
    g.scene=SCENE_MAP;
    g.current_day=1;g.day_letter_total=3;
    g.player_x=34.0f;g.player_z=-18.0f;g.player_yaw=PI_F;
    g.discovered_areas=(1u<<15);
    g.letter_mask=0;g.grave_mask=0;
    game_render(&r,&g);
    renderer_flush(&r);
    bool ok=renderer_write_ppm(&r,path);
    renderer_destroy(&r);
    return ok;
}

static bool make_grave_snapshot(const char *path) {
    Renderer r;
    if(!renderer_init(&r,GAME_W,GAME_H))return false;
    Game g;game_init(&g);game_start(&g);
    g.scene=SCENE_EXPLORING;
    g.player_x=-116.0f;g.player_z=-101.0f;g.player_yaw=PI_F;
    g.current_day=8;g.day_letter_total=3;g.note_found=true;
    g.message_timer=0;
    game_render(&r,&g);
    renderer_flush(&r);
    bool ok=renderer_write_ppm(&r,path);
    renderer_destroy(&r);
    return ok;
}

static bool make_tower_snapshot(const char *path) {
    Renderer r;if(!renderer_init(&r,GAME_W,GAME_H))return false;
    Game g;game_init(&g);game_start(&g);
    g.scene=SCENE_EXPLORING;g.player_x=70.0f;g.player_z=57.2f;g.player_yaw=atan2f(2.4f,-4.6f);
    g.tower_door_open=true;g.current_day=1;g.day_letter_total=3;g.discovered_areas=1u<<15;
    g.message_timer=0;game_render(&r,&g);renderer_flush(&r);
    bool ok=renderer_write_ppm(&r,path);renderer_destroy(&r);return ok;
}

static bool make_cabin_inside_snapshot(const char *path) {
    Renderer r;if(!renderer_init(&r,GAME_W,GAME_H))return false;
    Game g;game_init(&g);game_start(&g);
    g.scene=SCENE_EXPLORING;g.player_x=-3.50f;g.player_z=0.40f;
    g.player_yaw=atan2f(3.6f,0.15f);g.current_day=4;g.day_letter_total=3;
    g.door_open=true;g.cabin_photo_taken=false;g.camera_flash_timer=0.0f;
    g.message_timer=0;game_render(&r,&g);renderer_flush(&r);
    bool ok=renderer_write_ppm(&r,path);renderer_destroy(&r);return ok;
}

static bool make_drive_snapshot(const char *path) {
    Renderer r;if(!renderer_init(&r,GAME_W,GAME_H))return false;
    Game g;game_init(&g);game_start(&g);
    g.scene=SCENE_DRIVING;g.car_x=67.2f;g.car_z=350.0f;
    g.car_yaw=atan2f(-0.64f,-1.0f);g.player_x=g.car_x;g.player_z=g.car_z;
    g.player_yaw=g.car_yaw;g.scene_time=12.0f;g.drive_dialogue_step=2;
    snprintf(g.message,sizeof(g.message),"A ESTRADA TERMINA NA TORRE DE VIGIA.");g.message_timer=3.0f;
    game_render(&r,&g);renderer_flush(&r);
    bool ok=renderer_write_ppm(&r,path);renderer_destroy(&r);return ok;
}

static bool make_chase_snapshot(const char *path) {
    Renderer r;if(!renderer_init(&r,GAME_W,GAME_H))return false;
    Game g;game_init(&g);game_start(&g);
    g.scene=SCENE_CHASE;g.current_day=14;g.player_x=0.0f;g.player_z=411.0f;g.player_yaw=atan2f(7.5f,-4.0f);
    g.final_chase=true;g.final_photo_taken=true;g.enemy_active=true;g.enemy_has_appeared=true;
    g.enemy_x=7.5f;g.enemy_z=407.0f;g.enemy_reveal_timer=0;g.message_timer=0;
    game_render(&r,&g);renderer_flush(&r);
    bool ok=renderer_write_ppm(&r,path);renderer_destroy(&r);return ok;
}

int main(int argc,char **argv) {
    if(argc>1 && strcmp(argv[1],"--help")==0){print_help(argv[0]);return 0;}
    if(argc>1 && strcmp(argv[1],"--self-test")==0) {
        bool ok=game_self_test();
        printf("Game progression tests: %s\n",ok?"PASS":"FAIL");
        return ok?0:1;
    }
    if(argc>1 && (strcmp(argv[1],"--snapshot")==0 || strcmp(argv[1],"--snapshot-forest")==0)) {
        bool forest=strcmp(argv[1],"--snapshot-forest")==0;
        const char *path=argc>2?argv[2]:(forest?"forest-preview.ppm":"cabin-preview.ppm");
        bool ok=make_snapshot(path,forest);
        printf("Snapshot: %s (%s)\n",path,ok?"OK":"FAILED");
        return ok?0:1;
    }
    if(argc>1 && strcmp(argv[1],"--snapshot-menu")==0) {
        const char *path=argc>2?argv[2]:"menu-preview.ppm";
        bool ok=make_menu_snapshot(path);
        printf("Menu snapshot: %s (%s)\n",path,ok?"OK":"FAILED");
        return ok?0:1;
    }
    if(argc>1 && strcmp(argv[1],"--snapshot-map")==0) {
        const char *path=argc>2?argv[2]:"map-preview.ppm";
        bool ok=make_map_snapshot(path);
        printf("Map snapshot: %s (%s)\n",path,ok?"OK":"FAILED");
        return ok?0:1;
    }
    if(argc>1 && strcmp(argv[1],"--snapshot-grave")==0) {
        const char *path=argc>2?argv[2]:"grave-preview.ppm";
        bool ok=make_grave_snapshot(path);
        printf("Grave snapshot: %s (%s)\n",path,ok?"OK":"FAILED");
        return ok?0:1;
    }
    if(argc>1 && strcmp(argv[1],"--snapshot-cabin-inside")==0) {
        const char *path=argc>2?argv[2]:"cabin-interior.ppm";
        bool ok=make_cabin_inside_snapshot(path);
        printf("Cabin interior snapshot: %s (%s)\n",path,ok?"OK":"FAILED");
        return ok?0:1;
    }
    if(argc>1 && strcmp(argv[1],"--snapshot-tower")==0) {
        const char *path=argc>2?argv[2]:"tower-interior.ppm";
        bool ok=make_tower_snapshot(path);
        printf("Tower snapshot: %s (%s)\n",path,ok?"OK":"FAILED");
        return ok?0:1;
    }
    if(argc>1 && strcmp(argv[1],"--snapshot-drive")==0) {
        const char *path=argc>2?argv[2]:"drive-first-person.ppm";
        bool ok=make_drive_snapshot(path);
        printf("Drive snapshot: %s (%s)\n",path,ok?"OK":"FAILED");
        return ok?0:1;
    }
    if(argc>1 && strcmp(argv[1],"--snapshot-chase")==0) {
        const char *path=argc>2?argv[2]:"final-chase.ppm";
        bool ok=make_chase_snapshot(path);
        printf("Chase snapshot: %s (%s)\n",path,ok?"OK":"FAILED");
        return ok?0:1;
    }

    Renderer renderer;
    if(!renderer_init(&renderer,GAME_W,GAME_H)) {
        fprintf(stderr,"Falha ao alocar framebuffer.\n");return 1;
    }
    Platform platform;
    if(!platform_init(&platform,GAME_W,GAME_H)) {
        renderer_destroy(&renderer);
        fprintf(stderr,"Falha ao iniciar plataforma desktop.\n");
        return 2;
    }
    Game game;game_init(&game);
    double previous=platform_time();
    bool running=true;
#ifdef SETE_XENON
    bool guide_menu=false;
    bool rb_before=false;
    /* Start in the faster 320x200 mode; RB enables the 640x400 quality mode. */
    renderer_set_scale(&renderer,1);
#endif
    while(running) {
        InputState input;platform_poll(&platform,&input);
        if(input.quit)running=false;
        double now=platform_time();
        float dt=(float)(now-previous);previous=now;
        if(dt>0.08f)dt=0.08f;
#ifdef SETE_XENON
        /* RB alterna entre modo nitido (640x400) e modo desempenho (320x200). */
        if(input.pad_rb&&!rb_before)renderer_set_scale(&renderer,renderer.ss==2?1:2);
        rb_before=input.pad_rb;
        if(guide_menu) {
            if(input.pad_a||input.pad_guide)guide_menu=false;
            else if(input.pad_b||input.pad_x)platform_reboot(); /* B: volta ao inicio do Xbox */
            else if(input.pad_y)platform_power_off();
        } else if(input.pad_guide)guide_menu=true;
        else game_update(&game,&input,dt);
#else
        game_update(&game,&input,dt);
#endif
        game_render(&renderer,&game);
#ifdef SETE_XENON
        if(guide_menu) {
            renderer_rect(&renderer,60,52,200,100,0x00000000u);
            renderer_text_center(&renderer,62,"MENU",0x00FFFFFFu,2);
            renderer_text_center(&renderer,88,"A - CONTINUAR",0x00FFFFFFu,1);
            renderer_text_center(&renderer,102,"B - INICIO DO XBOX",0x00FFFFFFu,1);
            renderer_text_center(&renderer,116,"X - REINICIAR CONSOLE",0x00FFFFFFu,1);
            renderer_text_center(&renderer,130,"Y - DESLIGAR",0x00FFFFFFu,1);
        }
        if(!platform_has_pad())renderer_text(&renderer,70,2,"SEM CONTROLE - LIGUE E APERTE UM BOTAO",0x00FF5050u,1);
#endif
        renderer_flush(&renderer);
        platform_present(&platform,renderer.pixels,renderer.pw,renderer.ph);
#ifdef SETE_XENON
        while(platform_time()-now<1.0/60.0)platform_idle();
#endif
    }
    platform_shutdown(&platform);
    renderer_destroy(&renderer);
    return 0;
}
