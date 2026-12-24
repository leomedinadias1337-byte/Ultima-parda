#include "engine/engine.h"
#include "platform/platform.h"
#include <stdio.h>
#include <string.h>

static void print_help(const char *exe) {
    printf("ULTIMA PARADA\n\nUso: %s [opcao]\n", exe);
    printf("  --self-test          testa as regras\n");
    printf("  --snapshot ARQ       imagem PPM da mesa\n");
    printf("  --help               esta ajuda\n");
}

static bool make_snapshot(const char *path) {
    Renderer r;
    if (!renderer_init(&r, GAME_W, GAME_H)) return false;
    Game g;
    game_init(&g); game_start(&g);
    g.round = 2; g.phase = PH_CHOOSE; g.cursor = 2; g.elapsed = 1.0f;
    for (int i = 0; i < 6; i++) {
        g.side[YOU].items[i] = (Item)(i + 1);
        g.side[DEALER].items[i + 2] = (Item)(IT_COUNT - 1 - i);
    }
    g.side[YOU].hp = g.side[YOU].max_hp = g.side[DEALER].max_hp = 5; g.side[DEALER].hp = 4;
    game_render(&r, &g);
    renderer_flush(&r);
    bool ok = renderer_write_ppm(&r, path);
    renderer_destroy(&r);
    return ok;
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--help") == 0) { print_help(argv[0]); return 0; }
    if (argc > 1 && strcmp(argv[1], "--self-test") == 0) {
        bool ok = game_self_test();
        printf("Testes de regras: %s\n", ok ? "PASS" : "FAIL");
        return ok ? 0 : 1;
    }
    if (argc > 1 && strcmp(argv[1], "--snapshot") == 0) {
        const char *path = argc > 2 ? argv[2] : "preview.ppm";
        bool ok = make_snapshot(path);
        printf("Snapshot: %s (%s)\n", path, ok ? "OK" : "FALHOU");
        return ok ? 0 : 1;
    }
    static Renderer renderer;
    if (!renderer_init(&renderer, GAME_W, GAME_H)) { fprintf(stderr, "Falha ao alocar framebuffer.\n"); return 1; }
    Platform platform;
    if (!platform_init(&platform, GAME_W, GAME_H)) {
        renderer_destroy(&renderer);
        fprintf(stderr, "Falha ao iniciar plataforma.\n");
        return 2;
    }
#ifndef SETE_XENON
    void threads_start(void); threads_start();
    int slow = 0;
#endif
    Game game;
    game_init(&game);
    double previous = platform_time();
    bool running = true;
#ifdef SETE_XENON
    bool guide_menu = false, rb_before = false, auto_res = true;
    int busy = 0, idle = 0;
#endif
    while (running) {
        InputState input;
        platform_poll(&platform, &input);
        if (input.quit) running = false;
        double now = platform_time();
        float dt = (float)(now - previous);
        previous = now;
#ifdef SETE_XENON
        if (input.pad_rb && !rb_before) { auto_res = false; renderer_set_scale(&renderer, renderer.ss == 2 ? 1 : 2); }
        rb_before = input.pad_rb;
        if (guide_menu) {
            if (input.pad_a || input.pad_b || input.pad_guide) guide_menu = false;
            else if (input.pad_x) platform_reboot();
            else if (input.pad_y) platform_power_off();
        } else if (input.pad_guide) guide_menu = true;
        else game_update(&game, &input, dt);
#else
        game_update(&game, &input, dt);
#endif
        if (game.quit_requested) running = false;
        game_render(&renderer, &game);
#ifdef SETE_XENON
        if (guide_menu) {
            renderer_rect(&renderer, 60, 60, 200, 80, 0x000000);
            renderer_text_center(&renderer, 70, "MENU", 0xffffff, 2);
            renderer_text_center(&renderer, 96, "A - CONTINUAR", 0xffffff, 1);
            renderer_text_center(&renderer, 110, "X - REINICIAR CONSOLE", 0xffffff, 1);
            renderer_text_center(&renderer, 124, "Y - DESLIGAR", 0xffffff, 1);
        }
        if (!platform_has_pad()) renderer_text(&renderer, 40, 192, "SEM CONTROLE - APERTE UM BOTAO", 0xff5050, 1);
#endif
        renderer_flush(&renderer);
        platform_present(&platform, renderer.pixels, renderer.pw, renderer.ph);
#ifdef SETE_XENON
        /* resolucao dinamica: cai rapido se perder 60 FPS, sobe com folga */
        double work = platform_time() - now;
        busy = work > 0.0162 ? busy + 1 : 0;
        idle = work < 0.0060 ? idle + 1 : 0;
        if (auto_res && busy > 10) renderer_set_scale(&renderer, 1);
        if (auto_res && idle > 180) renderer_set_scale(&renderer, 2);
#else
        /* PC fraco: reduz a resolucao interna em vez de travar */
        slow = platform_time() - now > 0.040 ? slow + 1 : 0;
        if (slow > 20 && renderer.ss > 2) renderer_set_scale(&renderer, 2);
#endif
        while (platform_time() - now < 1.0/60.0) {
#ifdef SETE_XENON
            platform_idle();
#else
            platform_sleep_ms(1);
#endif
        }
    }
    platform_shutdown(&platform);
    renderer_destroy(&renderer);
    return 0;
}
