/* Desenho de todas as telas. Le o estado do jogo e nao altera nada. */
#include <stdio.h>
#include <string.h>

#include "chars.h"
#include "game.h"
#include "scenes.h"
#include "text.h"

#define C_TEXTO 0xF4F7FA
#define C_NARR 0xC9D6DF
#define C_DESTAQUE 0xFFD27A
#define C_FRACO 0x5F6B73
#define C_PAINEL 0x0A1116
#define C_BORDA 0x3E5F73

/* Copia no maximo max_cp caracteres UTF-8 (nao bytes) de src para dst. */
static void copia_cp(char *dst, size_t cap, const char *src, int max_cp) {
    size_t o = 0;
    int n = 0;
    for (const char *p = src; *p; p++) {
        unsigned char b = (unsigned char)*p;
        if ((b & 0xC0) != 0x80) {
            if (n == max_cp) break;
            n++;
        }
        if (o + 1 >= cap) break;
        dst[o++] = *p;
    }
    dst[o] = 0;
}

/* Quebra um texto UTF-8 em linhas e desenha. Retorna a linha seguinte. */
static int desenha_quebrado(Canvas *c, int x, int y, const char *s, int cols, int max_l, uint32_t col) {
    uint16_t cps[TEXT_MAX];
    TextLine ln[16];
    int n = utf8_decode(s, cps, TEXT_MAX);
    int lim = max_l < 16 ? max_l : 16;
    int nl = text_layout(cps, n, cols, ln, lim);
    text_draw(c, x, y, cps, ln, nl, 100000, col, 12);
    return y + nl * 12;
}

static void ui_titulo(const Game *g, Canvas *c) {
    scene_draw_bg(c, BG_PORTAO);
    gfx_darken(c, 0, 0, SCR_W, SCR_H, 120);
    const char *t = "INTERVALO";
    gfx_text(c, (SCR_W - gfx_text_width(t, 3)) / 2, 34, t, C_DESTAQUE, 3);
    const char *sub = "Alta Frequência 98,7 MHz - Serra Alta, MG";
    gfx_text(c, (SCR_W - gfx_text_width(sub, 1)) / 2, 78, sub, C_NARR, 1);
    static const char *ITENS[3] = { "Novo intervalo", "Galeria", "Sair" };
    for (int i = 0; i < 3; i++) {
        char buf[48];
        snprintf(buf, sizeof buf, "%s%s", i == g->sel ? "> " : "  ", ITENS[i]);
        gfx_text(c, 110, 110 + i * 16, buf, i == g->sel ? C_DESTAQUE : C_TEXTO, 1);
    }
    gfx_text(c, 36, 184, "W/S: mover   E: confirmar   Esc: voltar", C_FRACO, 1);
}

static void ui_historia(const Game *g, Canvas *c) {
    scene_draw_bg(c, g->bg);
    for (int s = 0; s < 3; s++) {
        const Sprite *sp = &g->sprites[s];
        if (!sp->on) continue;
        int cx = sp->pos == 0 ? 72 : sp->pos == 1 ? 160 : 248;
        int dim = g->speaker >= 0 && sp->who != g->speaker;
        scene_draw_char(c, cx, 132, sp->who, sp->expr, dim);
    }
    gfx_blend_rect(c, 6, 136, 308, 58, 0x081015, 210);
    gfx_frame(c, 6, 136, 308, 58, C_BORDA);
    if (g->speaker >= 0) {
        const CharInfo *ci = &CHARS[g->speaker];
        int w = gfx_text_width(ci->nome, 1) + 10;
        gfx_rect(c, 12, 126, w, 12, ci->detalhe);
        gfx_text(c, 17, 128, ci->nome, 0x0A0F14, 1);
    }
    uint32_t col = g->speaker >= 0 ? C_TEXTO : C_NARR;
    text_draw(c, 14, 141, g->cps, g->lines, g->nlines, g->reveal, col, 13);
    if (g->reveal >= g->ncps && (g->frames / 24) % 2 == 0) gfx_rect(c, 296, 182, 6, 6, C_DESTAQUE);

    char rel[40];
    snprintf(rel, sizeof rel, "Programa volta em %d min", g->minutes);
    gfx_text(c, SCR_W - gfx_text_width(rel, 1) - 6, 6, rel, C_NARR, 1);
    if (g->toast_t > 0.0 && g->toast_clue >= 0) {
        char buf[80];
        snprintf(buf, sizeof buf, "Pista anotada: %s",
                 script_text(g->sp, g->sp->clues[g->toast_clue].titulo));
        gfx_blend_rect(c, 6, 6, gfx_text_width(buf, 1) + 8, 12, 0x081015, 200);
        gfx_text(c, 10, 8, buf, C_DESTAQUE, 1);
    }
}

static void ui_menu(const Game *g, Canvas *c, int visitas) {
    scene_draw_bg(c, g->bg);
    gfx_darken(c, 0, 0, SCR_W, SCR_H, 150);
    int h = 30 + g->nvis * 16 + 10;
    gfx_blend_rect(c, 16, 28, 288, h, C_PAINEL, 235);
    gfx_frame(c, 16, 28, 288, h, C_BORDA);
    gfx_text(c, 26, 36, visitas ? "Quem visitar antes do programa?" : "Escolha", C_DESTAQUE, 1);
    if (visitas) {
        char tb[32];
        snprintf(tb, sizeof tb, "%d min", g->minutes);
        gfx_text(c, 16 + 288 - 8 - gfx_text_width(tb, 1), 36, tb, C_NARR, 1);
    }
    for (int i = 0; i < g->nvis; i++) {
        const Option *o = &g->sp->opts[g->vis[i]];
        int semtempo = visitas && o->cost > g->minutes;
        char buf[96];
        const char *prefixo = i == g->sel ? "> " : "  ";
        if (visitas && o->cost > 0)
            snprintf(buf, sizeof buf, "%s%s (%d min)", prefixo, script_text(g->sp, o->text), o->cost);
        else
            snprintf(buf, sizeof buf, "%s%s", prefixo, script_text(g->sp, o->text));
        uint32_t col = semtempo ? C_FRACO : (i == g->sel ? C_DESTAQUE : C_TEXTO);
        gfx_text(c, 26, 56 + i * 16, buf, col, 1);
    }
}

static void ui_caderno(const Game *g, Canvas *c) {
    gfx_clear(c, 0x0C1319);
    gfx_text(c, 8, 6, "CADERNO DE PISTAS", C_DESTAQUE, 1);
    gfx_text(c, 8, 18, "E: marca, E na outra liga", C_FRACO, 1);
    gfx_blend_rect(c, 6, 30, 118, 164, C_PAINEL, 255);
    gfx_frame(c, 6, 30, 118, 164, C_BORDA);
    const int total = g->sp->nclues;
    const int linhas = 12;
    int top = g->sel >= linhas ? g->sel - linhas + 1 : 0;
    for (int r = 0; r < linhas && top + r < total; r++) {
        int i = top + r;
        int ligada = 0;
        for (int j = 0; j < total; j++) ligada |= g->link[i][j];
        const char *tit = g->got[i] ? script_text(g->sp, g->sp->clues[i].titulo) : "??????????";
        char corte[64], buf[80];
        copia_cp(corte, sizeof corte, tit, 17);
        snprintf(buf, sizeof buf, "%s%s%s", i == g->sel ? ">" : " ",
                 g->note_pending == i ? "#" : (ligada ? "*" : " "), corte);
        gfx_text(c, 10, 34 + r * 13, buf, g->got[i] ? C_TEXTO : C_FRACO, 1);
    }
    gfx_blend_rect(c, 130, 30, 182, 164, C_PAINEL, 255);
    gfx_frame(c, 130, 30, 182, 164, C_BORDA);
    int i = g->sel;
    if (total == 0 || !g->got[i]) {
        gfx_text(c, 138, 40, "Pista ainda não encontrada.", C_FRACO, 1);
        return;
    }
    const Clue *cl = &g->sp->clues[i];
    int y = desenha_quebrado(c, 138, 38, script_text(g->sp, cl->titulo), 28, 2, C_DESTAQUE);
    y = desenha_quebrado(c, 138, y + 2, script_text(g->sp, cl->fonte), 28, 2, C_NARR);
    y = desenha_quebrado(c, 138, y + 2, script_text(g->sp, cl->horario), 28, 1, C_NARR);
    y = desenha_quebrado(c, 138, y + 4, script_text(g->sp, cl->texto), 28, 5, C_TEXTO);
    const Clue *cf = &g->sp->clues[cl->conflito];
    char conf[80];
    snprintf(conf, sizeof conf, "Conflita com: %s", g->got[cl->conflito] ? script_text(g->sp, cf->titulo) : "???");
    y = desenha_quebrado(c, 138, y + 6, conf, 28, 2, 0xE07A6A);
    int ligadas = 0;
    for (int j = 0; j < total; j++) ligadas += g->link[i][j];
    char lg[40];
    snprintf(lg, sizeof lg, "Ligadas a %d pista(s)", ligadas);
    gfx_text(c, 138, y + 4, lg, C_NARR, 1);
}

static void ui_log(const Game *g, Canvas *c) {
    gfx_clear(c, 0x0C1319);
    gfx_text(c, 8, 6, "HISTORICO DE FALAS", C_DESTAQUE, 1);
    gfx_text(c, 8, 18, "W/S: rolar   Esc: voltar", C_FRACO, 1);
    int y = 32;
    for (int e = g->nlog - 1 - g->log_top; e >= 0 && y < 186; e--) {
        const Op *op = &g->sp->ops[g->log[e]];
        if (op->kind == OP_SAY) {
            gfx_text(c, 8, y, CHARS[op->a].nome, CHARS[op->a].detalhe, 1);
            y = desenha_quebrado(c, 14, y + 12, script_text(g->sp, op->b), 44, 6, C_TEXTO);
        } else {
            y = desenha_quebrado(c, 8, y, script_text(g->sp, op->b), 46, 6, C_NARR);
        }
        y += 4;
    }
}

static void ui_galeria(const Game *g, Canvas *c) {
    scene_draw_bg(c, BG_RADIO);
    gfx_darken(c, 0, 0, SCR_W, SCR_H, 160);
    int who = g->sel + 1;
    const CharInfo *ci = &CHARS[who];
    gfx_blend_rect(c, 8, 8, 304, 188, C_PAINEL, 220);
    gfx_frame(c, 8, 8, 304, 188, C_BORDA);
    gfx_text(c, 16, 14, "GALERIA DE PERSONAGENS", C_DESTAQUE, 1);
    char cont[16];
    snprintf(cont, sizeof cont, "%d/%d", g->sel + 1, CH_COUNT - 1);
    gfx_text(c, 304 - gfx_text_width(cont, 1), 14, cont, C_NARR, 1);
    gfx_rect(c, 16, 30, 120, 150, 0x0E1A22);
    scene_draw_char(c, 76, 172, who, EX_NEUTRA, 0);
    gfx_text(c, 146, 34, ci->nome, C_DESTAQUE, 1);
    int y = desenha_quebrado(c, 146, 48, ci->papel, 26, 2, C_NARR);
    char conf[48];
    snprintf(conf, sizeof conf, "Confiança: %s", rel_nome(g->rel[who]));
    gfx_text(c, 146, y + 4, conf, C_TEXTO, 1);
    desenha_quebrado(c, 146, y + 22, ci->ficha, 26, 5, C_TEXTO);
    gfx_text(c, 146, 182, "W/S: trocar   Esc: voltar", C_FRACO, 1);
}

static void ui_fim(const Game *g, Canvas *c) {
    scene_draw_bg(c, BG_RADIO);
    gfx_darken(c, 0, 0, SCR_W, SCR_H, 170);
    const char *t = g->fim_title >= 0 ? script_text(g->sp, g->fim_title) : "Fim do intervalo";
    const char *b = g->fim_body >= 0 ? script_text(g->sp, g->fim_body) : g->msg;
    gfx_text(c, (SCR_W - gfx_text_width(t, 2)) / 2, 46, t, C_DESTAQUE, 2);
    desenha_quebrado(c, 30, 96, b, 42, 6, C_TEXTO);
    gfx_text(c, 60, 182, "E: voltar ao menu", C_FRACO, 1);
}

void ui_render(const Game *g, Canvas *c) {
    gfx_clear(c, 0);
    switch (g->screen) {
    case SC_TITLE: ui_titulo(g, c); break;
    case SC_STORY: ui_historia(g, c); break;
    case SC_CHOICE: ui_menu(g, c, 0); break;
    case SC_VISITS: ui_menu(g, c, 1); break;
    case SC_NOTE: ui_caderno(g, c); break;
    case SC_LOG: ui_log(g, c); break;
    case SC_GALLERY: ui_galeria(g, c); break;
    case SC_PAUSE: {
        ui_historia(g, c);
        gfx_darken(c, 0, 0, SCR_W, SCR_H, 140);
        gfx_blend_rect(c, 100, 70, 120, 56, C_PAINEL, 240);
        gfx_frame(c, 100, 70, 120, 56, C_BORDA);
        gfx_text(c, 118, 80, g->sel == 0 ? "> Continuar" : "  Continuar", g->sel == 0 ? C_DESTAQUE : C_TEXTO, 1);
        gfx_text(c, 118, 98, g->sel == 1 ? "> Menu principal" : "  Menu principal", g->sel == 1 ? C_DESTAQUE : C_TEXTO, 1);
        break;
    }
    case SC_FIM: ui_fim(g, c); break;
    default: break;
    }
}
