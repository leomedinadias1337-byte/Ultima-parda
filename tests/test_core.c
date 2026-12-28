/* Testes do nucleo (sem X11). Compilado com make test. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio.h"
#include "font.h"
#include "game.h"
#include "gfx.h"
#include "script.h"
#include "script_data.h"
#include "text.h"

static int falhas = 0, total = 0;
#define CHECK(c, msg) do { total++; if (!(c)) { falhas++; printf("FALHOU: %s (%s:%d)\n", msg, __FILE__, __LINE__); } } while (0)

static Script sp;
static Audio au;
static Game g;
static uint32_t fb[SCR_W * SCR_H];

static void testa_utf8(void) {
    uint16_t out[16];
    int n = utf8_decode("ção", out, 16);
    CHECK(n == 3 && out[0] == 0xE7 && out[1] == 0xE3 && out[2] == 'o', "utf8 decodifica ç, ã e o");
    CHECK(utf8_len("Intervalo") == 9, "utf8_len conta caracteres");
    CHECK(utf8_len("Lívia") == 5, "utf8_len nao conta bytes de acento");
    n = utf8_decode("—x", out, 16);
    CHECK(out[0] == '?', "caractere fora do Latin-1 vira '?'");
}

static void testa_layout(void) {
    uint16_t cps[64];
    TextLine ln[4];
    int n = utf8_decode("aaa bbb ccc", cps, 64);
    int nl = text_layout(cps, n, 7, ln, 4);
    CHECK(nl == 2 && ln[0].len == 7 && ln[1].len == 3, "quebra no espaco antes do limite");
    n = utf8_decode("abcdefghijklmnop", cps, 64);
    nl = text_layout(cps, n, 5, ln, 4);
    CHECK(nl == 4 && ln[0].len == 5, "palavra longa e quebrada no limite");
    CHECK(nl <= 4, "nunca passa do maximo de linhas");
}

static void testa_fonte(void) {
    Canvas c = { fb, SCR_W, SCR_H };
    gfx_clear(&c, 0);
    gfx_glyph(&c, 0, 0, 'A', 0xFFFFFF, 1);
    int acesos = 0;
    for (int i = 0; i < SCR_W * SCR_H; i++) acesos += fb[i] != 0;
    CHECK(acesos > 10, "glifo A tem pixels");
    gfx_clear(&c, 0);
    gfx_glyph(&c, 0, 0, ' ', 0xFFFFFF, 1);
    acesos = 0;
    for (int i = 0; i < SCR_W * SCR_H; i++) acesos += fb[i] != 0;
    CHECK(acesos == 0, "espaco nao desenha nada");
    gfx_clear(&c, 0);
    gfx_glyph(&c, 0, 0, 0xE7, 0xFFFFFF, 1);
    acesos = 0;
    for (int i = 0; i < SCR_W * SCR_H; i++) acesos += fb[i] != 0;
    CHECK(acesos > 4, "c-cedilha (ç) tem pixels");
    CHECK(gfx_text_width("Lívia", 1) == 5 * FONT_W, "largura de texto em caracteres");
}

static void testa_audio(void) {
    static int16_t buf[AUDIO_RATE];
    Audio a;
    audio_init(&a, 9);
    memset(buf, 0, sizeof buf);
    audio_render(&a, buf, AUDIO_RATE / 2);
    int silencio = 1;
    for (int i = 0; i < AUDIO_RATE / 2; i++) if (buf[i]) silencio = 0;
    CHECK(silencio, "sem evento nem zumbido, o som e silencio");

    audio_play(&a, SFX_SINO);
    audio_render(&a, buf, AUDIO_RATE / 2);
    long energia = 0;
    for (int i = 0; i < AUDIO_RATE / 2; i++) energia += (long)buf[i] * buf[i];
    CHECK(energia > 1000000L, "sino produz energia audivel");

    audio_play(&a, SFX_HUM_ON);
    audio_render(&a, buf, AUDIO_RATE);
    int max = 0;
    for (int i = 0; i < AUDIO_RATE; i++) if (abs(buf[i]) > max) max = abs(buf[i]);
    CHECK(max > 0 && max < 32768, "zumbido de fundo fica dentro da faixa");
    CHECK(sfx_by_name("sino") == SFX_SINO && sfx_by_name("nada") == -1, "nomes de som do roteiro");
}

static void testa_roteiro_erro(void) {
    static Script ruim;
    int r = script_load(&ruim, "lia: oi\n@comando_inexistente x\n", "teste");
    CHECK(r != 0, "diretiva desconhecida e rejeitada");
    CHECK(strstr(ruim.err, "linha 2") != NULL, "erro informa a linha");
    r = script_load(&ruim, "> texto\n- opcao solta | destino\n", "teste");
    CHECK(r != 0, "opcao fora de bloco e rejeitada");
    r = script_load(&ruim, ":inicio\n@ir nao_existe\n", "teste");
    CHECK(r != 0, "rotulo nao definido e rejeitado");
    r = script_load(&ruim, ":inicio\n> ok\n@pista p1 | Titulo | Texto | Fonte | Hora | fantasma\n", "teste");
    CHECK(r != 0, "pista com conflito inexistente e rejeitada");
}

static void testa_condicoes(void) {
    Game t;
    static Script s2;
    memset(&t, 0, sizeof t);
    t.sp = &s2;
    t.rel[CH_ALINE] = 2;
    Cond c;
    memset(&c, 0, sizeof c);
    c.kind = COND_REL; c.who = CH_ALINE; c.relop = REL_GE; c.val = 2;
    CHECK(cond_eval(&t, &c) == 1, "relacao >= 2 verdadeira quando vale 2");
    c.relop = REL_LT;
    CHECK(cond_eval(&t, &c) == 0, "relacao < 2 falsa quando vale 2");
    c.kind = COND_NOTFLAG; c.sym = 3;
    CHECK(cond_eval(&t, &c) == 1, "!flag verdadeira quando a flag nao existe");
}

static void testa_roteiro_real(void) {
    int r = script_load(&sp, (const char *)CAPITULO_FONTE[0], CAPITULO_NOME[0]);
    CHECK(r == 0, "capitulo 1 carrega sem erros");
    CHECK(sp.nlines >= 60, "capitulo 1 tem falas suficientes");
    CHECK(sp.nclues == 8, "capitulo 1 tem 8 pistas");
    for (int i = 0; i < sp.nclues; i++) {
        CHECK(sp.clues[i].conflito >= 0 && sp.clues[i].conflito != i, "cada pista tem conflito valido");
    }
    CHECK(script_find_label(&sp, "inicio") >= 0, "rotulo de inicio existe");
}

static void testa_autoplay(void) {
    int ok = 0;
    for (uint32_t seed = 1; seed <= 40; seed++) {
        game_init(&g, &sp, &au);
        GameStats st;
        if (game_autoplay(&g, seed, 200000, &st) == 0) ok++;
    }
    CHECK(ok == 40, "40 sementes chegam ao fim do capitulo");

    game_init(&g, &sp, &au);
    GameStats a1, a2;
    game_autoplay(&g, 12345, 200000, &a1);
    game_init(&g, &sp, &au);
    game_autoplay(&g, 12345, 200000, &a2);
    CHECK(a1.frames == a2.frames && a1.lines == a2.lines && a1.clues == a2.clues,
          "mesma semente gera a mesma partida");
}

static void testa_telas(void) {
    Canvas c = { fb, SCR_W, SCR_H };
    int telas[] = { SC_TITLE, SC_STORY, SC_CHOICE, SC_VISITS, SC_NOTE, SC_LOG, SC_GALLERY, SC_PAUSE, SC_FIM };
    game_init(&g, &sp, &au);
    game_new(&g);
    for (int i = 0; i < 300 && g.screen != SC_VISITS; i++) {
        Input in = { 0, IN_OK };
        game_update(&g, &in, 1.0 / 60.0);
    }
    for (size_t i = 0; i < sizeof telas / sizeof telas[0]; i++) {
        g.screen = telas[i];
        g.frames = 17;
        ui_render(&g, &c);
    }
    CHECK(1, "todas as telas renderizam sem falhar");
}

static void testa_sem_tempo(void) {
    game_init(&g, &sp, &au);
    game_new(&g);
    for (int i = 0; i < 300 && g.screen != SC_VISITS; i++) {
        Input in = { 0, IN_OK };
        game_update(&g, &in, 1.0 / 60.0);
    }
    g.minutes = 0;
    int antes = g.pc;
    Input in = { 0, IN_OK };
    game_update(&g, &in, 1.0 / 60.0);
    CHECK(g.screen == SC_VISITS && g.pc == antes, "sem minutos, visita nao e aceita");
}

static void testa_som_de_jogo(void) {
    /* A abertura do capitulo liga o zumbido e toca a vinheta; o som precisa sair do motor. */
    static int16_t buf[AUDIO_RATE];
    Audio a;
    audio_init(&a, 5);
    game_init(&g, &sp, &a);
    game_new(&g);
    audio_render(&a, buf, AUDIO_RATE / 2);
    long energia = 0;
    for (int i = 0; i < AUDIO_RATE / 2; i++) energia += (long)buf[i] * buf[i];
    CHECK(energia > 1000000L, "abertura do capitulo produz som (vinheta e zumbido)");
}

int main(void) {
    testa_utf8();
    testa_layout();
    testa_fonte();
    testa_audio();
    testa_roteiro_erro();
    testa_condicoes();
    testa_roteiro_real();
    testa_autoplay();
    testa_telas();
    testa_sem_tempo();
    testa_som_de_jogo();
    printf("%d/%d verificacoes passaram\n", total - falhas, total);
    return falhas ? 1 : 0;
}
