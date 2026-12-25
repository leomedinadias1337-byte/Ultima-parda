#include "engine/engine.h"
#include "platform/platform.h"
#include <stdio.h>
#include <string.h>

static void print_help(const char *exe) {
    printf("ULTIMA PARADA - PLANTAO NOTURNO\n\nUso: %s [opcao]\n",exe);
    printf("  --self-test          testa progressao e interacoes\n");
    printf("  --snapshot ARQ [AREA] gera imagem PPM (recepcao, corredor ou sala)\n");
    printf("  --help               esta ajuda\n");
}

static bool make_snapshot(const char *path,const char *area) {
    Renderer r;
    if (!renderer_init(&r,GAME_W,GAME_H)) return false;
    Game g; game_init(&g); game_start(&g);
    g.elapsed=1.7f;
    if (area && strcmp(area,"corredor")==0) {
        g.player=sg_v3(1.50f,1.62f,4.35f); g.yaw=0.0f; g.pitch=-0.02f;
        g.objective=3; g.ghost_visible=true; g.scare_timer=3.0f;
        snprintf(g.objective_text,sizeof(g.objective_text),"INVESTIGUE A SALA DE OBSERVACAO");
    } else if (area && strcmp(area,"sala")==0) {
        g.player=sg_v3(-2.10f,1.62f,7.00f); g.yaw=0.0f; g.pitch=-0.48f;
        g.objective=4;
        snprintf(g.objective_text,sizeof(g.objective_text),"RESTABELECA A ENERGIA NO PAINEL");
    }
    game_render(&r,&g);
    renderer_flush(&r);
    bool ok=renderer_write_ppm(&r,path);
    renderer_destroy(&r);
    return ok;
}

int main(int argc,char **argv) {
    if (argc>1 && strcmp(argv[1],"--help")==0) { print_help(argv[0]); return 0; }
    if (argc>1 && strcmp(argv[1],"--self-test")==0) {
        bool ok=game_self_test();
        printf("Testes do jogo hospitalar: %s\n",ok?"PASS":"FAIL");
        return ok?0:1;
    }
    if (argc>1 && strcmp(argv[1],"--snapshot")==0) {
        const char *path=argc>2?argv[2]:"build/hospital_preview.ppm";
        const char *area=argc>3?argv[3]:"recepcao";
        bool ok=make_snapshot(path,area);
        printf("Snapshot hospital: %s (%s)\n",path,ok?"OK":"FALHOU");
        return ok?0:1;
    }
    static Renderer renderer;
    if (!renderer_init(&renderer,GAME_W,GAME_H)) { fprintf(stderr,"Falha ao alocar framebuffer.\n"); return 1; }
    Platform platform;
    if (!platform_init(&platform,GAME_W,GAME_H)) {
        renderer_destroy(&renderer);
        fprintf(stderr,"Falha ao iniciar plataforma.\n");
        return 2;
    }
#ifndef SETE_XENON
    void threads_start(void); threads_start();
    int slow=0;
#endif
    Game game; game_init(&game);
    double previous=platform_time();
    bool running=true;
#ifdef SETE_XENON
    bool guide_menu=false,rb_before=false;
#endif
    while (running) {
        InputState input; platform_poll(&platform,&input);
        if (input.quit) running=false;
        double now=platform_time();
        float dt=(float)(now-previous); previous=now;
#ifdef SETE_XENON
        if (input.pad_rb && !rb_before) renderer_set_scale(&renderer,renderer.ss==2?1:2);
        rb_before=input.pad_rb;
        if (guide_menu) {
            if (input.pad_a || input.pad_b || input.pad_guide) guide_menu=false;
            else if (input.pad_x) platform_reboot();
            else if (input.pad_y) platform_power_off();
        } else if (input.pad_guide) guide_menu=true;
        else game_update(&game,&input,dt);
#else
        game_update(&game,&input,dt);
#endif
        if (game.quit_requested) running=false;
        game_render(&renderer,&game);
#ifdef SETE_XENON
        if (guide_menu) {
            renderer_rect(&renderer,60,60,200,80,0x000000);
            renderer_text_center(&renderer,70,"MENU XBOX",0xffffff,2);
            renderer_text_center(&renderer,96,"A - CONTINUAR",0xffffff,1);
            renderer_text_center(&renderer,110,"X - REINICIAR CONSOLE",0xffffff,1);
            renderer_text_center(&renderer,124,"Y - DESLIGAR",0xffffff,1);
        }
        if (!platform_has_pad()) renderer_text(&renderer,40,192,"SEM CONTROLE - APERTE UM BOTAO",0xff5050,1);
#endif
        renderer_flush(&renderer);
        platform_present(&platform,renderer.pixels,renderer.pw,renderer.ph);
#ifndef SETE_XENON
        slow=platform_time()-now>0.040?slow+1:0;
        if (slow>20 && renderer.ss>2) renderer_set_scale(&renderer,2);
#endif
        while (platform_time()-now<1.0/30.0) {
#ifdef SETE_XENON
            platform_idle();
#else
            platform_sleep_ms(2);
#endif
        }
    }
    platform_shutdown(&platform);
    renderer_destroy(&renderer);
    return 0;
}
