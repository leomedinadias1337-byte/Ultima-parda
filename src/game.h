/* Estado do jogo e maquina de telas. Nao depende de plataforma nem de desenho direto. */
#ifndef INTERVALO_GAME_H
#define INTERVALO_GAME_H

#include <stdint.h>

#include "audio.h"
#include "chars.h"
#include "gfx.h"
#include "platform.h"
#include "script.h"
#include "text.h"

enum { SC_TITLE, SC_STORY, SC_CHOICE, SC_VISITS, SC_NOTE, SC_LOG, SC_GALLERY, SC_PAUSE, SC_FIM };

#define MINUTOS_INTERVALO 15
#define LOG_MAX 96
#define VIS_MAX 8

typedef struct {
    int on, who, expr, pos;
} Sprite;

typedef struct {
    Script *sp;
    Audio *au;
    int screen, prev, sel;
    int pc, menu_op, nvis, vis[VIS_MAX];
    /* texto em exibicao */
    uint16_t cps[TEXT_MAX];
    int ncps;
    TextLine lines[DIALOGO_LINHAS];
    int nlines;
    int speaker, reveal;
    double type_acc;
    /* cena */
    int bg;
    Sprite sprites[3];
    /* estado narrativo */
    uint8_t flags[SYM_MAX];
    int rel[CH_COUNT];
    uint8_t got[CLUE_MAX];
    uint8_t link[CLUE_MAX][CLUE_MAX];
    int minutes, note_pending;
    int log[LOG_MAX];
    int nlog, log_top;
    double toast_t;
    int toast_clue;
    int fim_title, fim_body;
    int lines_read, frames, chapter_done, quit;
    char msg[160];
} Game;

typedef struct {
    int frames, lines, clues, visits, fim;
} GameStats;

void game_init(Game *g, Script *sp, Audio *au);
void game_new(Game *g);
void game_update(Game *g, const Input *in, double dt);
/* Entrada sintetica para testes e capturas: escolhe teclas pela tela atual. */
unsigned game_autopilot(const Game *g, uint32_t *rng);
/* Joga um capitulo inteiro com o autopiloto. Retorna 0 se o capitulo terminou. */
int game_autoplay(Game *g, uint32_t seed, int max_frames, GameStats *st);
int cond_eval(const Game *g, const Cond *c);
/* Desenha a tela atual (ui.c). */
void ui_render(const Game *g, Canvas *c);

#endif
