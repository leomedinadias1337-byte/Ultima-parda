/* Port de tests/logic.test.js + testes da lógica nova (cabine, rádio, salvar, áudio).
   Roda no PC: make test */
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "data_gen.h"
#include "route.h"
#include "cabin.h"
#include "game.h"
#include "audio.h"
#include "audio_out.h"

static int fails = 0, checks = 0;

/* Aperta um botão por um quadro e solta. */
static void tap(Game* g, Input* in, uint32_t b) {
    in->pressed = b; in->held = b;
    game_frame(g, in, 0.016f);
    in->pressed = 0; in->held = 0;
}
#define OK(c, ...) do { checks++; if (!(c)) { fails++; printf("FALHOU: " __VA_ARGS__); printf("\n"); } } while (0)

static void test_graph(void) {
    int cab = -1;
    for (int i = 0; i < NNODES; i++) if (NODES[i].cabin) cab = i;
    OK(cab >= 0, "existe o local Cabine");
    int none[NNODES] = {0};
    Route r;
    for (int i = 0; i < NNODES; i++) {
        OK(route_find(cab, i, none, &r), "alcançável: %s", NODES[i].name);
    }
    for (int b = 0; b < NBLOCKS; b++) {
        int blk[NNODES] = {0};
        blk[BLOCKS[b].node] = 1;
        for (int i = 0; i < NNODES; i++) {
            if (i == BLOCKS[b].node) continue;
            OK(route_find(cab, i, blk, &r), "alcançável com %s bloqueada: %s",
               NODES[BLOCKS[b].node].name, NODES[i].name);
        }
    }
}

static void test_cases(void) {
    for (int c = 0; c < NCASES; c++) {
        const Case* cs = &CASES[c];
        OK(cs->at >= 0 && cs->at < NNODES, "local do caso existe (%d)", c);
        OK(cs->clue && cs->clue[0], "caso tem pista (%d)", c);
        OK(cs->nstages >= 1, "caso tem etapas (%d)", c);
        for (int s = 0; s < cs->nstages; s++) {
            const Stage* st = &cs->stages[s];
            OK(st->nopts >= 2 && st->nopts <= 4, "2 a 4 opções: caso %d etapa %d", c, s);
            int good = 0;
            for (int o = 0; o < st->nopts; o++) if (st->opts[o].good == 1) good = 1;
            OK(good, "há escolha boa: caso %d etapa %d", c, s);
            OK(st->secs > 0 && st->text && st->q, "etapa completa: caso %d etapa %d", c, s);
        }
    }
    for (int l = 0; l < NLETTERS; l++)
        OK(LETTERS[l].text && LETTERS[l].clue, "carta completa");
}

static void test_route_text(void) {
    int cab = -1, amora = node_by_name("Rua Amora");
    for (int i = 0; i < NNODES; i++) if (NODES[i].cabin) cab = i;
    int none[NNODES] = {0};
    Route r;
    OK(route_find(cab, amora, none, &r), "rota para Rua Amora");
    char buf[200];
    route_text(&r, buf, sizeof buf);
    OK(strlen(buf) > 0, "texto de rota não vazio");
    OK(route_find(cab, cab, none, &r) && route_text(&r, buf, sizeof buf) > 0 &&
       strcmp(buf, "já está aqui") == 0, "rota vazia diz \"já está aqui\"");
}

static void test_cabin_collision(void) {
    OK(!cabin_blocked(0.0f, 0.8f), "posição inicial livre");
    OK(cabin_blocked(0.0f, -1.2f), "mesa bloqueia");
    OK(cabin_blocked(2.0f, 0.0f), "parede direita bloqueia");
    float x = 0, z = 0.8f;
    for (int i = 0; i < 200; i++) cabin_move(&x, &z, 0, -0.05f);
    OK(z > -0.9f, "andar para a mesa para antes dela (z=%.3f)", z);
}

static void test_cabin_pick(void) {
    CabinView v = {0};
    v.px = 0; v.pz = 0.8f; v.yaw = 0; v.pitch = -0.34f; v.lampOn = 1; v.flick = 1;
    v.mask = 0x3F; v.hov = -1; v.crosshair = 1;
    OK(cabin_pick(&v, v.mask) == OBJ_RADIO, "mirando para baixo acerta o rádio");
    v.pitch = 0;
    OK(cabin_pick(&v, v.mask) == OBJ_NONE, "olhando reto não acerta nada interativo");
    v.yaw = 3.1415f; v.pitch = 0;
    OK(cabin_pick(&v, v.mask) == OBJ_DOOR, "de costas para o fundo, a mira acerta a porta (interativa)");
    v.yaw = 1.5708f;
    OK(cabin_pick(&v, v.mask) == OBJ_NONE, "virado para a parede lateral, nada interativo ao alcance");
}

static void test_render(void) {
    static uint32_t fb[320 * 240];
    CabinView v = {0};
    v.px = 0; v.pz = 0.8f; v.pitch = -0.34f; v.lampOn = 1; v.flick = 1;
    v.mask = 0x3F; v.hov = OBJ_RADIO; v.crosshair = 1;
    cabin_render(fb, 320, 240, &v);
    int nonbg = 0, white_edges = 0;
    for (int i = 0; i < 320 * 240; i++) {
        if (fb[i] != 0x020203u) nonbg++;
        if (fb[i] == 0xffffffu) white_edges++;
    }
    OK(nonbg > 320 * 240 / 2, "render da cabine ocupa a maior parte da tela");
    OK(white_edges > 0, "contorno branco aparece sobre o objeto sob a mira");
}

static void test_scenario(void) {
    static Game g;
    Input in; memset(&in, 0, sizeof in);
    game_init(&g, 7);
    game_new(&g);
    g.min = 22 * 60 + 10;                 /* 22:10: chega a primeira ligação */
    game_frame(&g, &in, 0.016f);
    OK(g.cases[0].state == CS_RINGING, "ligação de Dona Marta chega às 22:10");
    g.pitch = -0.34f;
    game_frame(&g, &in, 0.016f);
    OK(g.hov == OBJ_RADIO, "rádio fica sob a mira");
    tap(&g, &in, IN_A);
    OK(g.mode == MODE_RADIO && g.dlg.phase == PH_TYPE, "A abre o rádio, texto sendo digitado");
    tap(&g, &in, IN_A);
    OK(g.dlg.phase == PH_CHOOSE, "A mostra o texto inteiro e passa para a escolha");
    tap(&g, &in, IN_A);
    OK(g.dlg.phase == PH_RESULT && g.lives == 3, "opção 1 é boa: nenhuma vida perdida");
    tap(&g, &in, IN_A);
    OK(g.cases[0].si == 1 && g.cases[0].state == CS_TRAVEL && g.mode == MODE_CABIN,
       "2ª etapa fica para o local: pessoa em Rua Amora, jogador na Cabine (viagem de 30 min)");
    OK(g.cases[0].deadline > g.min, "prazo de viagem está no futuro");
}

static void test_wrong_answer_costs_life(void) {
    static Game g;
    Input in; memset(&in, 0, sizeof in);
    game_init(&g, 9);
    game_new(&g);
    g.min = 22 * 60 + 10;
    game_frame(&g, &in, 0.016f);
    g.pitch = -0.34f;
    game_frame(&g, &in, 0.016f);
    tap(&g, &in, IN_A);                   /* abre */
    tap(&g, &in, IN_A);                   /* texto inteiro */
    OK(g.dlg.phase == PH_CHOOSE, "pronto para escolher");
    tap(&g, &in, IN_DOWN);                /* segunda opção: "Pular pela janela" (errada) */
    tap(&g, &in, IN_A);
    OK(g.lives == 2 && g.cases[0].fails == 1, "resposta errada na 1ª etapa perde vida");
    OK(g.dlg.lost == 1, "na 1ª etapa, erro encerra a ligação");
    tap(&g, &in, IN_A);
    OK(g.cases[0].state == CS_DONE && g.mode == MODE_CABIN, "ligação perdida volta para a cabine");
}

static void test_save_roundtrip(void) {
    static Game a, b;
    static uint8_t buf[512];
    Input in; memset(&in, 0, sizeof in);
    game_init(&a, 3);
    game_new(&a);
    a.min = 23 * 60 + 5;
    a.cases[1].state = CS_DONE; a.solved = 1;
    a.blocked[node_by_name("Av. Central")] = 1;
    a.clues[0] = 0; a.nclues = 1;
    int n = game_save_bytes(&a, buf, sizeof buf);
    OK(n > 0, "salvar gera bytes");
    game_init(&b, 4);
    OK(game_load_bytes(&b, buf, n) == 0, "carregar bytes válidos");
    OK(fabsf(b.min - a.min) < 0.01f && b.solved == 1 && b.cases[1].state == CS_DONE &&
       b.blocked[node_by_name("Av. Central")] == 1 && b.nclues == 1, "progresso preservado");
    buf[0] ^= 0xFF;
    OK(game_load_bytes(&b, buf, n) != 0, "bytes com cabeçalho errado são recusados");
}

static void test_audio(void) {
    audio_init(1);
    audio_play(SFX_BELL);
    static int16_t s[22050];
    audio_render(s, 22050);
    double e = 0; int peak = 0;
    for (int i = 0; i < 22050; i++) {
        e += (double)s[i] * s[i];
        if (abs(s[i]) > peak) peak = abs(s[i]);
    }
    double rms = sqrt(e / 22050.0);
    OK(rms > 100.0, "sino produz som (rms=%.1f)", rms);
    OK(peak < 32768, "sem estouro");
    static uint8_t out[4096];
    Resampler r; resampler_reset(&r);
    int nb = resampler_run(&r, s, 1000, out, sizeof out);
    OK(nb > 0 && nb % 4 == 0, "reamostragem gera estéreo 16 bits");
    int16_t first = s[0];
    OK((int16_t)(out[0] | (out[1] << 8)) == first, "bytes em little endian (esquerda)");
    OK((int16_t)(out[2] | (out[3] << 8)) == first, "bytes em little endian (direita)");
}

static void test_endings(void) {
    static Game g;
    Input in; memset(&in, 0, sizeof in);
    game_init(&g, 11);
    game_new(&g);
    g.lives = 0;
    game_frame(&g, &in, 0.016f);
    OK(g.mode == MODE_OVER && strstr(g.overTitle, "SINAL PERDIDO") != NULL,
       "sem vidas: fim \"SINAL PERDIDO\"");
    game_init(&g, 11);
    game_new(&g);
    g.min = 30 * 60;
    game_frame(&g, &in, 0.016f);
    OK(g.mode == MODE_OVER && strstr(g.overTitle, "SINAL PERDIDO") != NULL,
       "06:00 sem nenhuma pessoa salva: fim \"SINAL PERDIDO\"");
}

int main(void) {
    test_graph();
    test_cases();
    test_route_text();
    test_cabin_collision();
    test_cabin_pick();
    test_render();
    test_scenario();
    test_wrong_answer_costs_life();
    test_save_roundtrip();
    test_audio();
    test_endings();
    if (fails) { printf("%d falha(s) de %d verificações\n", fails, checks); return 1; }
    printf("OK: %d verificações, %d casos, %d locais, grafo conexo\n", checks, NCASES, NNODES);
    return 0;
}
