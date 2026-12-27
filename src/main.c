#include "engine/engine.h"
#include "platform/platform.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>

static void print_help(const char *exe) {
    printf("ULTIMA PARADA\n\nUso: %s [opcao]\n", exe);
    printf("  --self-test          testa as regras\n");
    printf("  --snapshot ARQ       imagem PPM da mesa\n");
#ifndef SETE_XENON
    printf("  --audio ARQ          WAV com todos os efeitos de som (para conferir)\n");
    printf("  --bench N            tempo medio de N quadros (renderizacao)\n");
#endif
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

#ifndef SETE_XENON   /* ferramentas de PC: nao entram no build do console */
/* WAV 16 bits mono: so para conferir o som no PC */
static bool write_wav(const char *path, const int16_t *s, int n) {
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    uint32_t data = (uint32_t)n * 2u, rate = AUDIO_RATE, avg = AUDIO_RATE * 2u;
    uint16_t fmt = 1, ch = 1, align = 2, bits = 16;
    uint32_t riff = 36u + data, fmtlen = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    fwrite(&fmtlen, 4, 1, f); fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&rate, 4, 1, f);
    fwrite(&avg, 4, 1, f); fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f); fwrite(s, 2, (size_t)n, f);
    return fclose(f) == 0;
}

/* toca cada efeito em sequencia (1 s cada, 0,4 s de intervalo) e mostra pico e volume medio */
static bool make_audio(const char *path) {
    enum { FRAMES = AUDIO_RATE / 60 };
    static int16_t all[AUDIO_RATE * 16];
    int total = 0;
    for (int s = SFX_UI; s < SFX_COUNT; s++) {
        audio_trigger((Sfx)s);
        int64_t sq = 0; int peak = 0, start = total;
        for (int t = 0; t < AUDIO_RATE && total + FRAMES <= (int)(sizeof(all)/sizeof(all[0])); t += FRAMES) {
            int got = audio_pull(all + total, FRAMES);
            for (int i = 0; i < got; i++) {
                int v = all[total + i] < 0 ? -all[total + i] : all[total + i];
                if (v > peak) peak = v;
                sq += (int64_t)all[total + i] * all[total + i];
            }
            total += got;
        }
        int frames = total - start;
        printf("  efeito %d: pico %d, rms %.0f\n", s, peak, frames ? sqrt((double)sq / frames) : 0.0);
        for (int z = 0; z < AUDIO_RATE * 4 / 10 && total < (int)(sizeof(all)/sizeof(all[0])); z++) all[total++] = 0;
    }
    return write_wav(path, all, total);
}

static double bench(int frames, int ss) {
    static Renderer r;
    if (!renderer_init(&r, GAME_W, GAME_H)) return -1.0;
    renderer_set_scale(&r, ss);
    Game g;
    game_init(&g); game_start(&g);
    g.phase = PH_CHOOSE; g.cursor = 0;
    double total = 0.0, worst = 0.0;
    InputState in;
    memset(&in, 0, sizeof(in));
    for (int i = 0; i < frames; i++) {
        in.move_x = (i % 120 < 60) ? 0.6f : -0.6f;       /* olhar livre se movendo */
        game_update(&g, &in, 1.0f/60.0f);
        double t0 = platform_time();
        game_render(&r, &g);
        renderer_flush(&r);
        double dt = platform_time() - t0;
        total += dt; if (dt > worst) worst = dt;
    }
    renderer_destroy(&r);
    printf("  %dx%d internos (ss=%d): medio %.2f ms, pior %.2f ms por quadro\n",
           GAME_W*ss, GAME_H*ss, ss, 1000.0*total/frames, 1000.0*worst);
    return total / frames;
}

#endif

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
#ifndef SETE_XENON
    if (argc > 1 && strcmp(argv[1], "--audio") == 0) {
        const char *path = argc > 2 ? argv[2] : "efeitos.wav";
        bool ok = make_audio(path);
        printf("Audio: %s (%s)\n", path, ok ? "OK" : "FALHOU");
        return ok ? 0 : 1;
    }
#endif
#ifndef SETE_XENON
    if (argc > 1 && strcmp(argv[1], "--bench") == 0) {
        int frames = argc > 2 ? atoi(argv[2]) : 300;
        if (frames < 10) frames = 10;
        bench(frames, 2);
        bench(frames, RENDER_SS);
        return 0;
    }
#endif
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
    renderer_set_scale(&renderer, 1);          /* comeca em 320x200 internos: 60 FPS garantido; sobe se sobrar folga */
#endif
    /* audio no relogio: gera o que o tempo pede, nao 1 quadro fixo; assim um quadro lento nao acelera o som */
    double audio_t = platform_time(), audio_carry = 0.0;
    static int16_t abuf[AUDIO_RATE / 60 + 8];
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
        /* botao do meio (Guia): abre o menu do console, o jogo fica parado atras dele */
        if (guide_menu) {
            if (input.pad_a || input.pad_b || input.pad_guide) guide_menu = false;
            else if (input.pad_x) platform_reboot();       /* volta para o inicio do Xbox (reinicia o console) */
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
            renderer_rect(&renderer, 40, 56, 240, 84, 0x000000);
            renderer_text_center(&renderer, 64, "MENU DO CONSOLE", 0xffffff, 1);
            renderer_text_center(&renderer, 84, "A - CONTINUAR", 0xffffff, 1);
            renderer_text_center(&renderer, 100, "X - IR PARA O INICIO DO XBOX", 0xffffff, 1);
            renderer_text_center(&renderer, 116, "Y - DESLIGAR", 0xffffff, 1);
        }
        if (!platform_has_pad()) renderer_text(&renderer, 40, 192, "SEM CONTROLE - APERTE UM BOTAO", 0xff5050, 1);
#endif
        renderer_flush(&renderer);
        platform_present(&platform, renderer.pixels, renderer.pw, renderer.ph);
        {   /* som: 22050 Hz, quantidade pelo tempo decorrido (limite de 0,1 s por quadro) */
            double tn = platform_time();
            double need = (tn - audio_t) * AUDIO_RATE + audio_carry;
            audio_t = tn;
            if (need > AUDIO_RATE / 10) need = AUDIO_RATE / 10;
            int want = (int)need;
            audio_carry = need - want;
            for (int done = 0; done < want; ) {
                int c = want - done < AUDIO_RATE / 60 ? want - done : AUDIO_RATE / 60;
                int n = audio_pull(abuf, c);
                platform_audio_write(abuf, n);
                done += c;
            }
        }
#ifdef SETE_XENON
        /* resolucao dinamica: cai ao primeiro sinal de atraso; sobe so depois de muito tempo com folga */
        double work = platform_time() - now;
        busy = work > 0.0150 ? busy + 1 : 0;
        idle = work < 0.0070 ? idle + 1 : 0;
        if (auto_res && busy > 4) renderer_set_scale(&renderer, 1);
        if (auto_res && idle > 600) renderer_set_scale(&renderer, 2);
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
