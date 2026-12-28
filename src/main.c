/* Ponto de entrada. Modos:
     intervalo                          abre a janela
     intervalo --autoplay SEMENTE       joga o capitulo sem janela e mostra o resultado
     intervalo --snapshot ARQ.ppm TELA  salva uma tela (titulo, historia, escolha, visitas,
                                        caderno, log, galeria, fim)
     intervalo --export-audio ARQ.wav   exporta 10 s de som sintetizado
     intervalo --info                   resumo do roteiro carregado */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio.h"
#include "game.h"
#include "platform.h"
#include "script.h"
#include "script_data.h"

#ifdef INTERVALO_XENON
#define ERRP(...) printf(__VA_ARGS__)     /* no console: a saida de erro vai para a tela */
#else
#define ERRP(...) fprintf(stderr, __VA_ARGS__)
/* Salvar arquivos (capturas e WAV) so existe no PC: o console nao tem sistema de arquivos. */
#endif

static Script g_sp;
static Audio g_au;
static Game g_game;
static uint32_t g_fb[SCR_W * SCR_H];

static int carrega(void) {
    if (script_load(&g_sp, (const char *)CAPITULO_FONTE[0], CAPITULO_NOME[0]) != 0) {
        ERRP("erro no roteiro: %s\n", g_sp.err);
        return -1;
    }
    return 0;
}

#ifndef INTERVALO_XENON
static int salva_ppm(const char *path, const uint32_t *px, int w, int h) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        unsigned char rgb[3] = { (unsigned char)(px[i] >> 16), (unsigned char)(px[i] >> 8),
                                 (unsigned char)px[i] };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    return 0;
}

static void w16(FILE *f, unsigned v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); }
static void w32(FILE *f, unsigned long v) { w16(f, v & 0xFFFF); w16(f, (v >> 16) & 0xFFFF); }

static int salva_wav(const char *path, const int16_t *pcm, int n) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    unsigned long data = (unsigned long)n * 2;
    fwrite("RIFF", 1, 4, f);
    w32(f, 36 + data);
    fwrite("WAVEfmt ", 1, 8, f);
    w32(f, 16);
    w16(f, 1);
    w16(f, 1);
    w32(f, AUDIO_RATE);
    w32(f, AUDIO_RATE * 2);
    w16(f, 2);
    w16(f, 16);
    fwrite("data", 1, 4, f);
    w32(f, data);
    fwrite(pcm, sizeof(int16_t), (size_t)n, f);
    fclose(f);
    return 0;
}

#endif /* INTERVALO_XENON */

static int modo_info(void) {
    int linhas = g_sp.nlines, falas[CH_COUNT] = { 0 }, escolhas = 0, visitas = 0;
    for (int i = 0; i < g_sp.nops; i++) {
        if (g_sp.ops[i].kind == OP_SAY) falas[g_sp.ops[i].a]++;
        if (g_sp.ops[i].kind == OP_CHOICE) escolhas++;
        if (g_sp.ops[i].kind == OP_VISITS) visitas++;
    }
    printf("capitulo: %s\nlinhas de dialogo e narracao: %d\noperacoes: %d\n", CAPITULO_NOME[0], linhas, g_sp.nops);
    printf("pistas: %d\nrotulos: %d\nbloco de escolha: %d, bloco de visitas: %d\n",
           g_sp.nclues, g_sp.nlabels, escolhas, visitas);
    for (int c = 1; c < CH_COUNT; c++) printf("  falas de %-16s %d\n", CHARS[c].nome, falas[c]);
    return 0;
}

static int modo_autoplay(uint32_t seed) {
    game_init(&g_game, &g_sp, &g_au);
    GameStats st;
    int r = game_autoplay(&g_game, seed, 200000, &st);
    printf("semente=%u quadros=%d linhas_lidas=%d pistas=%d visitas=%d fim=%d\n",
           seed, st.frames, st.lines, st.clues, st.visits, st.fim);
    return r;
}

#ifndef INTERVALO_XENON
static int modo_snapshot(const char *arq, const char *tela) {
    audio_init(&g_au, 1);
    game_init(&g_game, &g_sp, &g_au);
    Game *g = &g_game;
    uint32_t rng = 7;
    if (!strcmp(tela, "titulo")) {
        g->screen = SC_TITLE;
    } else if (!strcmp(tela, "galeria")) {
        g->screen = SC_GALLERY;
        g->prev = SC_TITLE;
        g->sel = 2;
    } else {
        /* conduz a historia com o autopiloto ate a tela pedida */
        int alvo = !strcmp(tela, "historia") ? SC_STORY : !strcmp(tela, "escolha") ? SC_CHOICE
                 : !strcmp(tela, "visitas") ? SC_VISITS : SC_STORY;
        game_new(g);
        for (int f = 0; f < 200000; f++) {
            if (g->screen == alvo && (alvo != SC_STORY || g->lines_read >= 6)) break;
            Input in = { 0, game_autopilot(g, &rng) };
            game_update(g, &in, 1.0 / 60.0);
        }
        if (!strcmp(tela, "caderno")) {
            g->screen = SC_NOTE;
            g->prev = SC_VISITS;
            for (int i = 0; i < g->sp->nclues && i < 3; i++) g->got[i] = 1;
            g->sel = 1;
        } else if (!strcmp(tela, "log")) {
            g->screen = SC_LOG;
            g->prev = SC_STORY;
        }
    }
    g->frames = 30;
    if (g->screen == SC_STORY) g->reveal = g->ncps; /* captura com a fala completa */
    gfx_clear(&(Canvas){ g_fb, SCR_W, SCR_H }, 0);
    Canvas cv = { g_fb, SCR_W, SCR_H };
    ui_render(g, &cv);
    return salva_ppm(arq, g_fb, SCR_W, SCR_H);
}

static int modo_audio(const char *arq) {
    static int16_t pcm[AUDIO_RATE * 10];
    Audio au;
    audio_init(&au, 3);
    int n = AUDIO_RATE * 10;
    for (int i = 0; i < n; i += 441) {
        float t = (float)i / AUDIO_RATE;
        static int evt = 0;
        if (t >= 0.0f && evt == 0) { audio_play(&au, SFX_VINHETA); evt++; }
        if (t >= 1.0f && evt == 1) { audio_play(&au, SFX_SINO); evt++; }
        if (t >= 2.5f && evt == 2) { for (int k = 0; k < 3; k++) audio_play(&au, SFX_CLIQUE); evt++; }
        if (t >= 3.0f && evt == 3) { audio_play(&au, SFX_ESTATICA); evt++; }
        if (t >= 5.0f && evt == 4) { audio_play(&au, SFX_HUM_ON); evt++; }
        if (t >= 8.0f && evt == 5) { audio_play(&au, SFX_HUM_OFF); evt++; }
        audio_render(&au, pcm + i, (n - i) < 441 ? (n - i) : 441);
    }
    return salva_wav(arq, pcm, n);
}

#endif /* INTERVALO_XENON */

static int modo_janela(void) {
    if (platform_open("Intervalo", SCR_W, SCR_H, 3) != 0) {
        ERRP("nao foi possivel abrir a janela (sem DISPLAY?)\n");
        return 1;
    }
    int audio_ok = platform_audio_open() == 0;
    static int16_t pcm[AUDIO_RATE / 60 + 16];
    audio_init(&g_au, (uint32_t)platform_now());
    game_init(&g_game, &g_sp, &g_au);
    Canvas cv = { g_fb, SCR_W, SCR_H };
    unsigned held = 0;
    const double dt = 1.0 / 60.0;
    while (!g_game.quit) {
        double t0 = platform_now();
        Input in;
        if (!platform_poll(&in, held)) break;
        held = in.held;
        game_update(&g_game, &in, dt);
        if (g_game.quit) break;
        ui_render(&g_game, &cv);
        platform_present(g_fb, SCR_W, SCR_H);
        if (audio_ok) {
            audio_render(&g_au, pcm, AUDIO_RATE / 60);
            platform_audio_write(pcm, AUDIO_RATE / 60);
        }
        platform_sleep(dt - (platform_now() - t0));
    }
    if (audio_ok) platform_audio_close();
    platform_close();
    return 0;
}

int main(int argc, char **argv) {
    if (carrega() != 0) return 1;
    if (argc >= 2 && !strcmp(argv[1], "--info")) return modo_info();
    if (argc >= 3 && !strcmp(argv[1], "--autoplay")) return modo_autoplay((uint32_t)strtoul(argv[2], NULL, 10)) ? 1 : 0;
#ifndef INTERVALO_XENON
    if (argc >= 4 && !strcmp(argv[1], "--snapshot")) return modo_snapshot(argv[2], argv[3]);
    if (argc >= 3 && !strcmp(argv[1], "--export-audio")) return modo_audio(argv[2]);
#endif
    return modo_janela();
}
