/* Ponto de entrada: janela, laco principal e modos de verificacao sem janela.
   Modos:
     (padrao)                 janela X11
     --snapshot ARQ.ppm CENA  renderiza uma cena fixa para inspecao visual
     --run N                  executa N quadros com entrada aleatoria (estabilidade)
     --demo-audio ARQ.wav     exporta um trecho do motor de audio em WAV */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "platform.h"
#include "audio.h"

#define W 320
#define H 200
#define SCALE 3
#define FIXED_DT (1.0f / 30.0f)

static void write_ppm(const char *path, const uint32_t *px, int w, int h) {
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return; }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        uint8_t c[3] = { (uint8_t)(px[i] >> 16), (uint8_t)(px[i] >> 8), (uint8_t)px[i] };
        fwrite(c, 1, 3, f);
    }
    fclose(f);
}

static void write_u32le(FILE *f, uint32_t v) { for (int i = 0; i < 4; i++) fputc((int)((v >> (8 * i)) & 255), f); }
static void write_u16le(FILE *f, uint16_t v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); }

static int write_wav(const char *path, const int16_t *s, int n) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    uint32_t data = (uint32_t)n * 2u;
    fwrite("RIFF", 1, 4, f); write_u32le(f, 36u + data);
    fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); write_u32le(f, 16u);
    write_u16le(f, 1); write_u16le(f, 1);
    write_u32le(f, AUDIO_RATE); write_u32le(f, AUDIO_RATE * 2u);
    write_u16le(f, 2); write_u16le(f, 16);
    fwrite("data", 1, 4, f); write_u32le(f, data);
    for (int i = 0; i < n; i++) write_u16le(f, (uint16_t)s[i]);
    fclose(f);
    return 0;
}

/* Cenas fixas para a inspecao visual. */
static int apply_scene(Game *g, const char *name) {
    if (strcmp(name, "menu") == 0) {
        return 0;
    } else if (strcmp(name, "outside") == 0) {
        game_debug_pose(g, 7.0f, 12.5f, atan2f(-7.0f, -12.5f), -0.05f, 0);
        game_debug_clock(g, 40.0f);
        game_debug_flags(g, F_TRUCK_READ | F_FOOTPRINTS);
        game_debug_settle(g);
    } else if (strcmp(name, "cabin") == 0) {
        game_debug_pose(g, 0.0f, 1.2f, 3.14159f, -0.08f, 0);
        game_debug_clock(g, 70.0f);
        game_debug_flags(g, F_TRUCK_READ | F_GENERATOR_ON | F_LAMP_ON | F_FOOTPRINTS);
        game_debug_settle(g);
    } else if (strcmp(name, "tower") == 0) {
        game_debug_pose(g, TOWER_X, TOWER_Z + 0.4f, atan2f(CABIN_X - TOWER_X, CABIN_Z - TOWER_Z), -0.2f, 1);
        game_debug_clock(g, 200.0f);
        game_debug_flags(g, F_TOWER_VISITED | F_GENERATOR_ON | F_TRUCK_READ);
        game_debug_settle(g);
    } else if (strcmp(name, "map") == 0) {
        game_debug_pose(g, 2.0f, 8.0f, 0.0f, 0.0f, 0);
        game_debug_clock(g, 90.0f);
        game_debug_flags(g, F_TRUCK_READ | F_TOWER_VISITED);
        game_debug_settle(g);
        g->mode = GS_MAP;
    } else {
        return -1;
    }
    return 0;
}

static int snapshot(const char *path, const char *scene, uint32_t seed) {
    Renderer ren;
    if (render_init(&ren, W, H) != 0) return 1;
    Game g;
    game_init(&g, &ren, seed);
    if (apply_scene(&g, scene) != 0) { fprintf(stderr, "cena desconhecida: %s\n", scene); return 2; }
    if (strcmp(scene, "menu") == 0) g.mode = GS_MENU;
    Input in = { 0, 0 };
    for (int i = 0; i < 30; i++) game_update(&g, &in, FIXED_DT);
    game_render(&g, 1u);
    write_ppm(path, ren.color, W, H);
    long tris = ren.tris_drawn;
    render_free(&ren);
    printf("snapshot %s: %s, tris=%ld\n", path, scene, tris);
    return 0;
}

static int run_frames(long n, uint32_t seed) {
    Renderer ren;
    if (render_init(&ren, W, H) != 0) return 1;
    Game g;
    game_init(&g, &ren, seed);
    Input in = { 0, 0 };
    Rng rng = { seed * 2654435761u + 1u };
    /* entra no jogo e explora de forma aleatoria, com interacoes ocasionais */
    in.pressed = IN_ENTER; in.held = IN_ENTER;
    game_update(&g, &in, FIXED_DT);
    game_update(&g, &(Input){0,0}, FIXED_DT);
    g.mode = GS_PLAY;
    unsigned prev = 0;
    for (long i = 0; i < n; i++) {
        unsigned held = 0;
        if (g.mode == GS_NOTE || g.mode == GS_MAP) held = 0;
        else {
            if (rng_next(&rng) % 90 == 0) {
                static const unsigned MOVES[] = { IN_UP, IN_DOWN, IN_LEFT, IN_RIGHT, IN_LOOK_L, IN_LOOK_R, IN_LOOK_U, IN_LOOK_D, IN_RUN };
                held = MOVES[rng_next(&rng) % (sizeof(MOVES) / sizeof(MOVES[0]))];
            }
            if (rng_next(&rng) % 45 == 0) held |= IN_UP;
        }
        in.held = held;
        in.pressed = held & ~prev;
        if (rng_next(&rng) % 150 == 0) in.pressed |= IN_USE;
        if (rng_next(&rng) % 300 == 0) in.pressed |= IN_OPT1 | IN_OPT2 | IN_OPT3 | IN_ENTER | IN_BACK;
        if (rng_next(&rng) % 500 == 0) in.pressed |= IN_LANTERN;
        prev = held;
        game_update(&g, &in, FIXED_DT);
        if (g.mode == GS_NOTE) { in.pressed = IN_ENTER; game_update(&g, &in, FIXED_DT); }
        if (g.mode == GS_ENDING && game_wants_quit(&g)) break;
        if (g.mode == GS_ENDING) { in.pressed = IN_ENTER; game_update(&g, &in, FIXED_DT); }
        game_render(&g, (uint32_t)i);
    }
    char clk[8];
    game_clock_text(&g, clk, sizeof(clk));
    printf("run ok: quadros=%ld relogio=%s figuras=%d flags=0x%x nivel=%d modo=%d final=%d\n",
           n, clk, g.figure_count, g.flags, g.level, (int)g.mode, (int)g.ending);
    render_free(&ren);
    return 0;
}

static int demo_audio(const char *path) {
    Audio a;
    audio_init(&a, 12345u);
    audio_set_wind(&a, 0.6f);
    audio_set_drone(&a, 0.2f);
    enum { SECS = 20 };
    static int16_t buf[AUDIO_RATE * SECS];
    int per = AUDIO_RATE / 10;
    for (int t = 0; t < SECS * 10; t++) {
        /* sequencia de eventos sonoros usada pelo jogo */
        float tt = t * 0.1f;
        if (t == 20) audio_trigger(&a, SFX_STEP, 0.6f);
        if (t == 36) audio_trigger(&a, SFX_STEP, 0.6f);
        if (t == 52) audio_trigger(&a, SFX_STEP, 0.6f);
        if (t == 60) audio_trigger(&a, SFX_DOOR, 0.9f);
        if (t == 100) audio_trigger(&a, SFX_STATIC, 0.5f);
        if (t == 130) audio_trigger(&a, SFX_DISTANT, 0.8f);
        if (t == 150) audio_trigger(&a, SFX_CREAK, 0.6f);
        if (t == 170) audio_trigger(&a, SFX_CLICK, 0.9f);
        if (t == 180) audio_trigger(&a, SFX_TENSION, 0.8f);
        audio_set_drone(&a, 0.2f + 0.5f * (tt / (SECS)));
        audio_render(&a, buf + t * per, per);
    }
    if (write_wav(path, buf, AUDIO_RATE * SECS) != 0) { perror(path); return 1; }
    printf("audio: %s (%d s, %d Hz, mono 16 bits)\n", path, SECS, AUDIO_RATE);
    return 0;
}

int main(int argc, char **argv) {
    uint32_t seed = 20261224u;
    if (argc >= 4 && strcmp(argv[1], "--snapshot") == 0) return snapshot(argv[2], argv[3], seed);
    if (argc >= 3 && strcmp(argv[1], "--run") == 0) return run_frames(atol(argv[2]), seed);
    if (argc >= 3 && strcmp(argv[1], "--demo-audio") == 0) return demo_audio(argv[2]);
    if (argc >= 2 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) {
        printf("uso: %s | --snapshot ARQ.ppm CENA | --run N | --demo-audio ARQ.wav\n", argv[0]);
        return 0;
    }

    Renderer ren;
    if (render_init(&ren, W, H) != 0) { fprintf(stderr, "sem memoria\n"); return 1; }
    if (platform_open("Posto Corvo", W, H, SCALE) != 0) {
        fprintf(stderr, "nao foi possivel abrir a janela X11 (verifique DISPLAY)\n");
        render_free(&ren);
        return 1;
    }
    Game g;
    game_init(&g, &ren, seed);

    unsigned prev = 0;
    double last = platform_now();
    uint32_t frame = 0;
    for (;;) {
        Input in;
        if (!platform_poll(&in, prev)) break;
        prev = in.held;
        if (g.mode == GS_MENU && (in.pressed & IN_BACK)) break;
        if (in.pressed & IN_QUIT) break;

        double now = platform_now();
        float dt = (float)(now - last);
        last = now;
        game_update(&g, &in, dt);
        if (game_wants_quit(&g)) break;
        game_render(&g, frame++);
        platform_present(ren.color, W, H);

        double spent = platform_now() - now;
        if (spent < FIXED_DT) platform_sleep(FIXED_DT - spent);
    }
    platform_close();
    render_free(&ren);
    return 0;
}
