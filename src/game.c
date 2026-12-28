#include "game.h"

#include <stdio.h>
#include <string.h>

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void push_log(Game *g, int pc) {
    if (g->nlog < LOG_MAX) {
        g->log[g->nlog++] = pc;
        return;
    }
    memmove(g->log, g->log + 1, sizeof(g->log[0]) * (LOG_MAX - 1));
    g->log[LOG_MAX - 1] = pc;
}

int cond_eval(const Game *g, const Cond *c) {
    switch (c->kind) {
    case COND_FLAG: return g->flags[c->sym];
    case COND_NOTFLAG: return !g->flags[c->sym];
    case COND_REL:
        if (c->relop == REL_GE) return g->rel[c->who] >= c->val;
        if (c->relop == REL_LT) return g->rel[c->who] < c->val;
        return g->rel[c->who] == c->val;
    default: return 1;
    }
}

static void fim_erro(Game *g, const char *msg) {
    snprintf(g->msg, sizeof g->msg, "%s", msg);
    g->fim_title = -1;
    g->fim_body = -1;
    g->screen = SC_FIM;
    g->chapter_done = 1;
}

static void mostra_fala(Game *g, int pc) {
    const Op *op = &g->sp->ops[pc];
    g->speaker = op->kind == OP_SAY ? op->a : -1;
    g->ncps = utf8_decode(script_text(g->sp, op->b), g->cps, TEXT_MAX);
    g->nlines = text_layout(g->cps, g->ncps, DIALOGO_COLS, g->lines, DIALOGO_LINHAS);
    g->reveal = 0;
    g->type_acc = 0.0;
    push_log(g, pc);
    g->lines_read++;
    g->screen = SC_STORY;
}

static void entra_menu(Game *g, int pc, int tela) {
    const Op *op = &g->sp->ops[pc];
    g->menu_op = pc;
    g->sel = 0;
    g->nvis = 0;
    for (int i = 0; i < op->b && g->nvis < VIS_MAX; i++) {
        int oi = op->a + i;
        if (cond_eval(g, &g->sp->opts[oi].cond)) g->vis[g->nvis++] = oi;
    }
    if (g->nvis == 0) {
        fim_erro(g, "Nenhuma opcao disponivel neste ponto do roteiro.");
        return;
    }
    g->screen = tela;
}

/* Executa operacoes ate chegar a uma parada (fala, menu ou fim). */
static void roda(Game *g) {
    const Script *sp = g->sp;
    for (int passos = 0; passos < 100000; passos++) {
        if (g->pc < 0 || g->pc >= sp->nops) {
            fim_erro(g, "O roteiro terminou sem marcar o fim do capitulo.");
            return;
        }
        const Op *op = &sp->ops[g->pc];
        switch (op->kind) {
        case OP_SAY:
        case OP_NARR:
            mostra_fala(g, g->pc);
            return;
        case OP_CHOICE:
            entra_menu(g, g->pc, SC_CHOICE);
            return;
        case OP_VISITS:
            entra_menu(g, g->pc, SC_VISITS);
            return;
        case OP_JUMP:
            g->pc = op->a;
            break;
        case OP_IF:
            g->pc = cond_eval(g, &op->cond) ? op->a : g->pc + 1;
            break;
        case OP_SETF:
            g->flags[op->a] = 1;
            g->pc++;
            break;
        case OP_CLRF:
            g->flags[op->a] = 0;
            g->pc++;
            break;
        case OP_REL:
            g->rel[op->a] = clampi(g->rel[op->a] + op->b, 0, 4);
            g->pc++;
            break;
        case OP_CLUE:
            if (!g->got[op->a]) {
                g->got[op->a] = 1;
                g->toast_t = 2.5;
                g->toast_clue = op->a;
            }
            g->pc++;
            break;
        case OP_BG:
            g->bg = op->a;
            g->pc++;
            break;
        case OP_SHOW: {
            Sprite *slot = &g->sprites[op->c];
            slot->on = 1;
            slot->who = op->a;
            slot->expr = op->b;
            slot->pos = op->c;
            g->pc++;
            break;
        }
        case OP_HIDE:
            for (int s = 0; s < 3; s++)
                if (g->sprites[s].on && g->sprites[s].who == op->a) g->sprites[s].on = 0;
            g->pc++;
            break;
        case OP_SFX:
            if (g->au) audio_play(g->au, op->a);
            g->pc++;
            break;
        case OP_FIM:
            g->fim_title = op->a;
            g->fim_body = op->b;
            g->screen = SC_FIM;
            g->chapter_done = 1;
            return;
        default:
            fim_erro(g, "Operacao desconhecida no roteiro.");
            return;
        }
    }
    fim_erro(g, "Laco infinito no roteiro.");
}

void game_init(Game *g, Script *sp, Audio *au) {
    memset(g, 0, sizeof *g);
    g->sp = sp;
    g->au = au;
    g->screen = SC_TITLE;
    g->toast_clue = -1;
    g->note_pending = -1;
    g->speaker = -1;
}

void game_new(Game *g) {
    memset(g->flags, 0, sizeof g->flags);
    memset(g->got, 0, sizeof g->got);
    memset(g->link, 0, sizeof g->link);
    memset(g->sprites, 0, sizeof g->sprites);
    for (int i = 0; i < CH_COUNT; i++) g->rel[i] = 1;
    g->minutes = MINUTOS_INTERVALO;
    g->nlog = 0;
    g->log_top = 0;
    g->lines_read = 0;
    g->chapter_done = 0;
    g->toast_t = 0.0;
    g->toast_clue = -1;
    g->note_pending = -1;
    g->speaker = -1;
    g->bg = 0;
    int lab = script_find_label(g->sp, "inicio");
    if (lab < 0) {
        fim_erro(g, "Rotulo 'inicio' ausente no roteiro.");
        return;
    }
    g->pc = g->sp->label_op[lab];
    roda(g);
}

static void escolhe_sel(Game *g, int n, const Input *in) {
    if (n <= 0) return;
    if (in->pressed & IN_DOWN) g->sel = (g->sel + 1) % n;
    if (in->pressed & IN_UP) g->sel = (g->sel + n - 1) % n;
}

static void entrada_titulo(Game *g, const Input *in) {
    escolhe_sel(g, 3, in);
    if (!(in->pressed & IN_OK)) return;
    if (g->sel == 0) {
        game_new(g);
    } else if (g->sel == 1) {
        g->prev = SC_TITLE;
        g->screen = SC_GALLERY;
        g->sel = 0;
    } else {
        g->quit = 1;
    }
}

static void entrada_historia(Game *g, const Input *in, double dt) {
    int total = g->ncps;
    if (g->reveal < total) {
        g->type_acc += dt * ((in->held & IN_SKIP) ? 120.0 : 40.0);
        int add = (int)g->type_acc;
        if (add > 0) {
            g->type_acc -= add;
            int antes = g->reveal;
            g->reveal = clampi(g->reveal + add, 0, total);
            if (g->au && g->speaker >= 0 && g->reveal / 3 > antes / 3) audio_play(g->au, SFX_CLIQUE);
        }
    }
    if (in->pressed & IN_OK) {
        if (g->reveal < total) {
            g->reveal = total;
        } else {
            g->pc++;
            roda(g);
        }
        return;
    }
    if (in->pressed & IN_BACK) {
        g->prev = SC_STORY;
        g->screen = SC_PAUSE;
        g->sel = 0;
    } else if (in->pressed & IN_LOG) {
        g->prev = SC_STORY;
        g->screen = SC_LOG;
        g->log_top = 0;
    } else if (in->pressed & IN_NOTE) {
        g->prev = SC_STORY;
        g->screen = SC_NOTE;
        g->sel = 0;
        g->note_pending = -1;
    } else if (in->pressed & IN_GALLERY) {
        g->prev = SC_STORY;
        g->screen = SC_GALLERY;
        g->sel = 0;
    }
}

static void entrada_escolha(Game *g, const Input *in) {
    escolhe_sel(g, g->nvis, in);
    if (!(in->pressed & IN_OK) || g->nvis == 0) return;
    g->pc = g->sp->opts[g->vis[g->sel]].target;
    roda(g);
}

static void entrada_visitas(Game *g, const Input *in) {
    escolhe_sel(g, g->nvis, in);
    if (!(in->pressed & IN_OK) || g->nvis == 0) return;
    const Option *o = &g->sp->opts[g->vis[g->sel]];
    if (o->cost > g->minutes) return; /* sem tempo: a opcao fica desativada */
    g->minutes -= o->cost;
    g->pc = o->target;
    roda(g);
}

static void entrada_caderno(Game *g, const Input *in) {
    int total = g->sp->nclues;
    if (in->pressed & (IN_BACK | IN_NOTE)) {
        g->screen = g->prev;
        return;
    }
    escolhe_sel(g, total, in);
    if (!(in->pressed & IN_OK) || total == 0) return;
    int i = g->sel;
    if (!g->got[i]) return;
    if (g->note_pending < 0) {
        g->note_pending = i;
        return;
    }
    if (g->note_pending == i) {
        g->note_pending = -1;
        return;
    }
    int a = g->note_pending;
    g->link[a][i] = g->link[a][i] ? 0 : 1;
    g->link[i][a] = g->link[a][i];
    g->note_pending = -1;
}

static void entrada_log(Game *g, const Input *in) {
    if (in->pressed & IN_DOWN && g->log_top > 0) g->log_top--;
    if (in->pressed & IN_UP && g->log_top < g->nlog - 1) g->log_top++;
    if (in->pressed & (IN_BACK | IN_LOG | IN_OK)) g->screen = g->prev;
}

static void entrada_galeria(Game *g, const Input *in) {
    escolhe_sel(g, CH_COUNT - 1, in);
    if (in->pressed & (IN_BACK | IN_GALLERY | IN_OK)) {
        g->screen = g->prev;
        if (g->prev == SC_TITLE) g->sel = 1;
    }
}

static void entrada_pausa(Game *g, const Input *in) {
    escolhe_sel(g, 2, in);
    if (in->pressed & IN_BACK) {
        g->screen = SC_STORY;
        return;
    }
    if (!(in->pressed & IN_OK)) return;
    if (g->sel == 0) {
        g->screen = SC_STORY;
    } else {
        g->screen = SC_TITLE;
        g->sel = 0;
    }
}

void game_update(Game *g, const Input *in, double dt) {
    g->frames++;
    if (g->toast_t > 0.0) g->toast_t -= dt;
    switch (g->screen) {
    case SC_TITLE: entrada_titulo(g, in); break;
    case SC_STORY: entrada_historia(g, in, dt); break;
    case SC_CHOICE: entrada_escolha(g, in); break;
    case SC_VISITS: entrada_visitas(g, in); break;
    case SC_NOTE: entrada_caderno(g, in); break;
    case SC_LOG: entrada_log(g, in); break;
    case SC_GALLERY: entrada_galeria(g, in); break;
    case SC_PAUSE: entrada_pausa(g, in); break;
    case SC_FIM:
        if (in->pressed & (IN_OK | IN_BACK)) {
            g->screen = SC_TITLE;
            g->sel = 0;
        }
        break;
    default: break;
    }
}

static uint32_t xs(uint32_t *s) {
    uint32_t x = *s ? *s : 2463534242u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

unsigned game_autopilot(const Game *g, uint32_t *rng) {
    uint32_t r = xs(rng);
    switch (g->screen) {
    case SC_TITLE: return IN_OK;
    case SC_STORY: return (r % 4 == 0) ? IN_OK : 0u;
    case SC_CHOICE:
    case SC_VISITS:
        if (r % 9 == 0) return IN_DOWN;
        if (r % 13 == 0) return IN_OK;
        return 0u;
    case SC_FIM: return IN_OK;
    default: return 0u;
    }
}

int game_autoplay(Game *g, uint32_t seed, int max_frames, GameStats *st) {
    uint32_t rng = seed ? seed : 1u;
    int f;
    for (f = 0; f < max_frames; f++) {
        Input in;
        in.held = 0;
        in.pressed = game_autopilot(g, &rng);
        game_update(g, &in, 1.0 / 60.0);
        if (g->chapter_done && g->screen == SC_TITLE) break;
    }
    int pistas = 0, visitas = 0;
    for (int i = 0; i < g->sp->nclues; i++) pistas += g->got[i] ? 1 : 0;
    for (int i = 0; i < g->sp->nsyms; i++)
        if (!strncmp(g->sp->syms[i], "visitou_", 8) && g->flags[i]) visitas++;
    if (st) {
        st->frames = f;
        st->lines = g->lines_read;
        st->clues = pistas;
        st->visits = visitas;
        st->fim = g->chapter_done;
    }
    return g->chapter_done ? 0 : 1;
}
