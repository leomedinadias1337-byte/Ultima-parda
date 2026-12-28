#include <stdio.h>
#include <string.h>
#include <math.h>
#include "game.h"
#include "route.h"

#define START_MIN (22 * 60)
#define END_MIN (30 * 60)
#define TRAVEL_MIN 30
#define RING_TIMEOUT 20
#define CLOCK_RATE 0.3f       /* minutos de jogo por segundo na cabine */
#define WALK_SPEED 1.6f
#define WALK_SLOW 0.8f
#define TYPE_CPS 38.0f
#define TYPE_CPS_FAST 90.0f

const char* const GAME_MENU[4] = {"Continuar", "Novo jogo", "Como jogar", "Sair"};

/* Textos da tela. HELP foi adaptado aos controles do Xbox 360 (o original cita teclado). */
static const char* const HELP =
    "Andar: analógico esquerdo ou direcional (RB anda devagar). Olhar: analógico direito.\n"
    "A: interagir com o que tem borda branca. Y: mapa. X: pistas. LB: cartilha. B: voltar. Start: menu.\n"
    "No rádio: direcional ou analógico escolhem a opção, A confirma. A também mostra o texto inteiro. "
    "O tempo corre em cada escolha.";

static const char* const DOOR_TEXT[3] = {
    "Nada. Só o vento batendo na madeira.",
    "Alguém respira do outro lado. Depois, passos que se afastam.",
    "Um sussurro: \"abre\". Você não reconhece a voz."
};

static const char* const OBJ_LABEL[6] = {
    "Usar o rádio", "Ver o mapa da cidade", "Ler a cartilha",
    "Acender ou apagar a luz", "Escutar a porta", "Abrir o armário"
};

static const char* const RESULT_GOOD = "Boa escolha.";
static const char* const RESULT_BAD = "Escolha errada. Você perdeu uma vida.";
static const char* const RESULT_LOST = " A pessoa não foi ajudada a tempo.";

/* ---------- utilitários ---------- */

static float rnd(Game* g) {       /* [0, 1) — xorshift32 */
    uint32_t x = g->rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    g->rng = x;
    return (x & 0xFFFFFFu) / 16777216.0f;
}

static void sfx(Game* g, int id) {
    if (g->nsfx < SFX_QUEUE) g->sfxq[g->nsfx++] = (uint32_t)id;
}

static void say(Game* g, const char* text, float secs) {
    snprintf(g->msg, sizeof g->msg, "%s", text);
    g->msgT = secs;
}

static void clock_str(float min, char* out, int cap) {
    int m = (int)min;
    snprintf(out, cap, "%02d:%02d", (m / 60) % 24, m % 60);
}

static int cabin_node(void) {
    for (int i = 0; i < NNODES; i++) if (NODES[i].cabin) return i;
    return 0;
}

static int find_node(int c, int r) {
    for (int i = 0; i < NNODES; i++) if (NODES[i].c == c && NODES[i].r == r) return i;
    return -1;
}

static int case_at_node(int node) {
    for (int i = 0; i < NCASES; i++) if (CASES[i].at == node) return i;
    return -1;
}

static void clue_add(Game* g, int id) {
    if (g->nclues < MAX_CLUES) g->clues[g->nclues++] = id;
}

static const Stage* stage_of(int i, int si) { return &CASES[i].stages[si]; }

static void open_panel(Game* g, const char* title, const char* body, int back) {
    snprintf(g->panelTitle, sizeof g->panelTitle, "%s", title);
    snprintf(g->panelBody, sizeof g->panelBody, "%s", body);
    g->panelBack = back;
    g->mode = MODE_PANEL;
}

static void reset_run(Game* g) {
    g->started = 0;
    g->t = 0; g->min = START_MIN;
    g->lives = 3; g->solved = 0;
    g->pos = cabin_node(); g->mapSel = g->pos;
    memset(g->blocked, 0, sizeof g->blocked);
    for (int i = 0; i < NCASES; i++) g->cases[i] = (CaseState){CS_WAIT, 0, 0, 0, 0};
    for (int i = 0; i < NLETTERS; i++) g->letters[i] = (LetterState){0, 0};
    g->nclues = 0;
    g->hasDlg = 0;
    memset(&g->dlg, 0, sizeof g->dlg);
    g->msg[0] = 0; g->msgT = 0;
    g->flash = 0; g->shake = 0;
    g->heartT = 0; g->ambT = 10;
    g->lampOn = 1; g->flick = 1;
    g->px = 0; g->pz = 0.8f; g->yaw = 0; g->pitch = 0;
    g->hov = OBJ_NONE;
    g->nsfx = 0;
}

void game_init(Game* g, uint32_t seed) {
    memset(g, 0, sizeof *g);
    g->rng = seed ? seed : 1u;
    g->mode = MODE_MENU;
    g->menuSel = 0;
    reset_run(g);
}

void game_set_notice(Game* g, const char* text) {
    snprintf(g->notice, sizeof g->notice, "%s", text);
    g->noticeT = 3.0f;
}

void game_new(Game* g) {
    reset_run(g);
    g->started = 1;
    g->mode = MODE_CABIN;
    g->mapSel = g->pos;
    say(g, "Silêncio. Aguarde a primeira ligação.", 3);
}

int game_pop_sfx(Game* g) {
    if (g->nsfx == 0) return -1;
    int id = (int)g->sfxq[0];
    memmove(g->sfxq, g->sfxq + 1, (size_t)(g->nsfx - 1) * sizeof(uint32_t));
    g->nsfx--;
    return id;
}

/* ---------- ações da cabine ---------- */

static void hurt(Game* g) {
    if (g->lives > 0) g->lives--;
    g->flash = 1; g->shake = 0.6f;
    sfx(g, SFX_HEART);
    g->dirty = 1;
}

static void end_game(Game* g, int kind) {
    const char* title; const char* sub;
    if (kind == 0) { title = "SALVOU TODOS"; sub = "Ninguém ficou no sinal perdido."; }
    else if (kind == 1) { title = "AMANHECEU"; sub = "Algumas vozes ficaram no escuro."; }
    else { title = "SINAL PERDIDO"; sub = "A cidade ficou em silêncio."; }
    g->mode = MODE_OVER;
    g->started = 0;
    g->hasDlg = 0;
    sfx(g, SFX_STING);
    snprintf(g->overTitle, sizeof g->overTitle, "%s", title);
    snprintf(g->overSub, sizeof g->overSub, "%s Salvas: %d de %d.", sub, g->solved, NCASES);
}

static void toggle_lamp(Game* g) {
    g->lampOn = !g->lampOn;
    sfx(g, SFX_CLICK);
    say(g, g->lampOn ? "Luz acesa." : "A luz apagou. Só a lua entra pela janela.", 2.5f);
}

static void listen_door(Game* g) {
    int k = (int)(rnd(g) * 3.0f);
    if (k > 2) k = 2;
    sfx(g, k == 2 ? SFX_KNOCK : SFX_CREAK);
    say(g, DOOR_TEXT[k], 4);
}

static void read_letter(Game* g, int i) {
    g->letters[i].got = 1;
    clue_add(g, NCASES + i);
    sfx(g, SFX_CLICK);
    char body[700];
    snprintf(body, sizeof body, "%s\n\n(Pista adicionada ao caderno.)", LETTERS[i].text);
    open_panel(g, "Carta encontrada", body, MODE_CABIN);
    g->dirty = 1;
}

static void start_stage(Game* g, int i) {
    Dialog* d = &g->dlg;
    memset(d, 0, sizeof *d);
    d->i = i;
    d->phase = PH_TYPE;
    d->timer = (float)stage_of(i, g->cases[i].si)->secs;
    g->hasDlg = 1;
    g->mode = MODE_RADIO;
}

static void open_radio(Game* g) {
    sfx(g, SFX_STATIC);
    int i = -1;
    for (int k = 0; k < NCASES; k++) if (g->cases[k].state == CS_RINGING) { i = k; break; }
    if (i < 0) { say(g, "Só estática. Nenhuma ligação agora.", 2.5f); return; }
    g->cases[i].state = CS_ACTIVE;
    g->cases[i].si = 0;
    start_stage(g, i);
}

static void answer(Game* g) {
    Dialog* d = &g->dlg;
    CaseState* cs = &g->cases[d->i];
    int good = stage_of(d->i, cs->si)->opts[d->sel].good;
    d->phase = PH_RESULT;
    if (!good) { cs->fails++; hurt(g); }
    d->lost = !good && cs->si == 0;
    snprintf(d->res, sizeof d->res, "%s%s", good ? RESULT_GOOD : RESULT_BAD,
             d->lost ? RESULT_LOST : "");
    if (good) sfx(g, SFX_CLICK);
}

static void timeout_stage(Game* g) {
    Dialog* d = &g->dlg;
    CaseState* cs = &g->cases[d->i];
    cs->fails++; hurt(g);
    d->phase = PH_RESULT;
    d->lost = cs->si == 0;
    snprintf(d->res, sizeof d->res, "O tempo acabou e ninguém respondeu. Você perdeu uma vida.%s",
             d->lost ? RESULT_LOST : "");
}

static void after_result(Game* g) {
    Dialog* d = &g->dlg;
    int i = d->i;
    CaseState* cs = &g->cases[i];
    const Case* def = &CASES[i];
    if (d->lost) {
        cs->state = CS_DONE; g->hasDlg = 0; g->mode = MODE_CABIN;
        say(g, "Ligação perdida.", 3); g->dirty = 1;
        return;
    }
    cs->si++;
    if (cs->si >= def->nstages) {
        cs->state = CS_DONE; g->solved++; clue_add(g, i);
        g->hasDlg = 0; g->mode = MODE_CABIN;
        say(g, "Pessoa segura.", 3); g->dirty = 1;
        return;
    }
    if (g->pos == def->at) { start_stage(g, i); return; }
    cs->state = CS_TRAVEL;
    cs->deadline = g->min + TRAVEL_MIN;
    g->hasDlg = 0; g->mode = MODE_CABIN;
    char buf[160];
    snprintf(buf, sizeof buf,
             "Vá até %s pelo mapa. A pessoa espera. Você tem 30 min.", NODES[def->at].name);
    say(g, buf, 4);
    g->dirty = 1;
}

static void act(Game* g, int obj) {
    switch (obj) {
        case OBJ_RADIO: open_radio(g); break;
        case OBJ_MURAL: g->mapSel = g->pos; g->mode = MODE_MAP; break;
        case OBJ_CARD: open_panel(g, "Cartilha de emergência", CARTILHA, MODE_CABIN); break;
        case OBJ_SWITCH: toggle_lamp(g); break;
        case OBJ_DOOR: listen_door(g); break;
        case OBJ_CABINET:
            say(g, "Algo bate lá dentro, três vezes, devagar.", 3);
            sfx(g, SFX_KNOCK);
            break;
        case OBJ_LETTER0: read_letter(g, 0); break;
        case OBJ_LETTER1: read_letter(g, 1); break;
        default: break;
    }
}

static void travel(Game* g, int to) {
    if (to == g->pos) { g->mode = MODE_CABIN; return; }
    Route r;
    if (!route_find(g->pos, to, g->blocked, &r)) {
        say(g, "Este caminho está bloqueado. Escolha outro local.", 3);
        return;
    }
    g->min += r.cost;
    g->pos = to;
    g->mode = MODE_CABIN;
    char buf[120];
    snprintf(buf, sizeof buf, "Você chegou a %s. (%d min)", NODES[to].name, r.cost);
    say(g, buf, 2.5f);
    for (int i = 0; i < NCASES; i++) {
        if (g->cases[i].state == CS_TRAVEL && CASES[i].at == to) {
            g->cases[i].state = CS_ACTIVE;
            start_stage(g, i);
            break;
        }
    }
    g->dirty = 1;
}

/* ---------- entrada por modo ---------- */

static void radio_press(Game* g, uint32_t ev) {
    if (!g->hasDlg) { g->mode = MODE_CABIN; return; }
    Dialog* d = &g->dlg;
    const Stage* st = stage_of(d->i, g->cases[d->i].si);
    if (d->phase == PH_TYPE) {
        if (ev & IN_A) d->shown = (float)strlen(st->text);
        return;
    }
    if (d->phase == PH_CHOOSE) {
        int n = st->nopts;
        if (ev & IN_UP) d->sel = (d->sel + n - 1) % n;
        else if (ev & IN_DOWN) d->sel = (d->sel + 1) % n;
        else if (ev & IN_A) answer(g);
        return;
    }
    if (d->phase == PH_RESULT && (ev & IN_A)) after_result(g);
}

static void map_press(Game* g, uint32_t ev) {
    const Node* cur = &NODES[g->mapSel];
    int dc = (ev & IN_RIGHT) ? 1 : (ev & IN_LEFT) ? -1 : 0;
    int dr = (ev & IN_DOWN) ? 1 : (ev & IN_UP) ? -1 : 0;
    if (dc || dr) {
        int j = find_node(cur->c + dc, cur->r + dr);
        if (j >= 0) g->mapSel = j;
        return;
    }
    if (ev & IN_A) { travel(g, g->mapSel); return; }
    if (ev & (IN_B | IN_Y)) g->mode = MODE_CABIN;
}

static void menu_act(Game* g, int i) {
    g->notice[0] = 0;
    if (i == 0) {
        if (g->started) g->mode = MODE_CABIN;
        else g->wantLoad = 1;
    } else if (i == 1) {
        game_new(g);
    } else if (i == 2) {
        open_panel(g, "Como jogar", HELP, MODE_MENU);
    } else {
        g->wantQuit = 1;
    }
}

static void press(Game* g, uint32_t ev) {
    switch (g->mode) {
        case MODE_MENU:
            if (ev & IN_UP) g->menuSel = (g->menuSel + 3) % 4;
            else if (ev & IN_DOWN) g->menuSel = (g->menuSel + 1) % 4;
            else if (ev & IN_A) menu_act(g, g->menuSel);
            return;
        case MODE_CABIN:
            if (ev & IN_Y) { g->mapSel = g->pos; g->mode = MODE_MAP; return; }
            if (ev & IN_X) {
                char buf[1024] = "";
                int pos = 0;
                for (int i = 0; i < g->nclues; i++) {
                    const char* t = g->clues[i] < NCASES ? CASES[g->clues[i]].clue
                                                          : LETTERS[g->clues[i] - NCASES].clue;
                    pos += snprintf(buf + pos, sizeof buf - pos, "%s%s", i ? "\n\n" : "", t);
                    if (pos >= (int)sizeof buf) break;
                }
                open_panel(g, "Pistas", g->nclues ? buf : "Nenhuma pista ainda.", MODE_CABIN);
                return;
            }
            if (ev & IN_LB) { open_panel(g, "Cartilha de emergência", CARTILHA, MODE_CABIN); return; }
            if (ev & IN_START) { g->mode = MODE_MENU; g->menuSel = 0; return; }
            if (ev & IN_A) { if (g->hov >= 0) act(g, g->hov); return; }
            return;
        case MODE_RADIO: radio_press(g, ev); return;
        case MODE_MAP: map_press(g, ev); return;
        case MODE_PANEL:
            if (ev & (IN_A | IN_B | IN_X)) g->mode = g->panelBack;
            return;
        case MODE_OVER:
            if (ev & IN_A) { g->mode = MODE_MENU; g->menuSel = 1; }
            return;
    }
}

/* ---------- atualização por tempo ---------- */

static void update(Game* g, const Input* in, float dt) {
    g->t += dt;
    g->flash = g->flash - dt * 1.5f > 0 ? g->flash - dt * 1.5f : 0;
    g->shake = g->shake - dt > 0 ? g->shake - dt : 0;
    g->msgT -= dt;
    g->noticeT -= dt;
    if (g->mode == MODE_MENU || g->mode == MODE_OVER) return;
    if (g->lives <= 0) { end_game(g, 2); return; }
    if (g->min >= END_MIN) {
        end_game(g, g->solved == NCASES ? 0 : g->solved * 2 >= NCASES ? 1 : 2);
        return;
    }
    float now = g->min;
    for (int b = 0; b < NBLOCKS; b++) {
        if (!g->blocked[BLOCKS[b].node] && now >= START_MIN + BLOCKS[b].when) {
            g->blocked[BLOCKS[b].node] = 1;
            say(g, BLOCKS[b].text, 4);
        }
    }
    for (int i = 0; i < NCASES; i++) {
        CaseState* cs = &g->cases[i];
        const Case* def = &CASES[i];
        if (cs->state == CS_WAIT && now >= START_MIN + def->when) {
            cs->state = CS_RINGING; cs->ringAt = now;
            say(g, "Rádio: uma ligação chegou. Aperte A no rádio.", 3);
            sfx(g, SFX_BELL);
        } else if (cs->state == CS_RINGING && now > cs->ringAt + RING_TIMEOUT) {
            cs->state = CS_DONE; hurt(g);
            say(g, "A ligação caiu. Ninguém atendeu a tempo.", 3);
        } else if (cs->state == CS_TRAVEL && now > cs->deadline) {
            cs->state = CS_DONE; hurt(g);
            char buf[96];
            snprintf(buf, sizeof buf, "Você chegou tarde a %s.", NODES[def->at].name);
            say(g, buf, 3);
        }
    }
    for (int i = 0; i < NLETTERS; i++) {
        if (!g->letters[i].shown && now >= START_MIN + LETTERS[i].when) {
            g->letters[i].shown = 1;
            sfx(g, SFX_SLIDE);
        }
    }
    if (g->mode == MODE_RADIO && g->hasDlg) {
        Dialog* d = &g->dlg;
        const Stage* st = stage_of(d->i, g->cases[d->i].si);
        int len = (int)strlen(st->text);
        if (d->phase == PH_TYPE) {
            d->shown += dt * ((in->held & IN_RB) ? TYPE_CPS_FAST : TYPE_CPS);
            if (d->shown >= len) { d->shown = (float)len; d->phase = PH_CHOOSE; d->sel = 0; }
        } else if (d->phase == PH_CHOOSE) {
            d->timer -= dt;
            if (d->timer <= 0) timeout_stage(g);
        }
    }
    if (g->mode == MODE_CABIN) {
        g->min += dt * CLOCK_RATE;
        g->yaw -= in->rx * 1.8f * dt;
        g->pitch += in->ry * 1.2f * dt;
        if (g->pitch < -1.1f) g->pitch = -1.1f;
        if (g->pitch > 1.1f) g->pitch = 1.1f;
        float f = in->ly + ((in->held & IN_UP) ? 1.0f : 0.0f) - ((in->held & IN_DOWN) ? 1.0f : 0.0f);
        float s = in->lx + ((in->held & IN_RIGHT) ? 1.0f : 0.0f) - ((in->held & IN_LEFT) ? 1.0f : 0.0f);
        if (f > 1) { f = 1; }
        if (f < -1) { f = -1; }
        if (s > 1) { s = 1; }
        if (s < -1) { s = -1; }
        float len = sqrtf(f * f + s * s);
        if (len > 1e-6f) {
            float sp = ((in->held & IN_RB) ? WALK_SLOW : WALK_SPEED) * dt * (len > 1 ? 1 : len);
            float nf = f / len, ns = s / len;
            float dx = -sinf(g->yaw) * nf + cosf(g->yaw) * ns;
            float dz = -cosf(g->yaw) * nf - sinf(g->yaw) * ns;
            cabin_move(&g->px, &g->pz, dx * sp, dz * sp);
        }
    }
    if (g->lives == 1) {
        g->heartT -= dt;
        if (g->heartT <= 0) { sfx(g, SFX_HEART); g->heartT = 1.3f; }
    }
    g->ambT -= dt;
    if (g->ambT <= 0) { sfx(g, SFX_CREAK); g->ambT = 12 + rnd(g) * 18; }
    g->flick = (g->lampOn && rnd(g) < 0.004f) ? 0.2f : 1.0f;
}

/* ---------- quadro ---------- */

void game_frame(Game* g, const Input* in, float dt) {
    uint32_t sticks = 0;
    if (in->ly > 0.5f) sticks |= IN_UP;
    if (in->ly < -0.5f) sticks |= IN_DOWN;
    if (in->lx < -0.5f) sticks |= IN_LEFT;
    if (in->lx > 0.5f) sticks |= IN_RIGHT;
    uint32_t newStick = sticks & ~g->stickPrev;
    g->stickPrev = sticks;
    press(g, in->pressed | newStick);
    update(g, in, dt);
    if (g->mode == MODE_CABIN) {
        CabinView v; game_cabin_view(g, &v);
        g->hov = cabin_pick(&v, v.mask);
    } else {
        g->hov = OBJ_NONE;
    }
}

void game_cabin_view(const Game* g, CabinView* v) {
    int menu = g->mode == MODE_MENU;
    v->px = g->px; v->pz = g->pz;
    v->yaw = menu ? sinf(g->t * 0.15f) * 0.6f : g->yaw;
    v->pitch = menu ? 0 : g->pitch;
    v->lampOn = g->lampOn;
    v->lampAngle = sinf(g->t * 0.9f) * 0.05f;
    v->flick = g->flick;
    v->mask = 0x3Fu;   /* 6 objetos fixos */
    for (int i = 0; i < NLETTERS; i++)
        if (g->letters[i].shown && !g->letters[i].got) v->mask |= 1u << (OBJ_LETTER0 + i);
    v->hov = g->hov;
    v->crosshair = g->mode == MODE_CABIN;
}

int game_hover_label(const Game* g, char* out, int cap) {
    if (g->hov < 0) { out[0] = 0; return 0; }
    const char* t = g->hov >= OBJ_LETTER0 ? "Pegar a carta" : OBJ_LABEL[g->hov];
    return snprintf(out, cap, "A: %s", t);
}

int game_radio_view(const Game* g, RadioView* v) {
    if (!g->hasDlg || g->mode != MODE_RADIO) return 0;
    const Dialog* d = &g->dlg;
    const Stage* st = stage_of(d->i, g->cases[d->i].si);
    char clk[8]; clock_str(g->min, clk, sizeof clk);
    snprintf(v->head, sizeof v->head, "RÁDIO · %s · %s", clk, NODES[CASES[d->i].at].name);
    int n = (int)d->shown;
    if (n > (int)strlen(st->text)) n = (int)strlen(st->text);
    snprintf(v->text, sizeof v->text, "%.*s", n, st->text);
    v->phase = d->phase;
    snprintf(v->q, sizeof v->q, "%s", d->phase == PH_TYPE ? "" : st->q);
    v->nopts = d->phase == PH_CHOOSE ? st->nopts : 0;
    for (int i = 0; i < v->nopts; i++)
        snprintf(v->opts[i], sizeof v->opts[i], "%d. %s", i + 1, st->opts[i].text);
    v->sel = d->sel;
    if (d->phase == PH_CHOOSE) snprintf(v->timer, sizeof v->timer, "Tempo: %ds", d->timer > 0 ? (int)ceilf(d->timer) : 0);
    else v->timer[0] = 0;
    snprintf(v->res, sizeof v->res, "%s", d->phase == PH_RESULT ? d->res : "");
    snprintf(v->hint, sizeof v->hint, "%s",
             d->phase == PH_RESULT ? "A: continuar" : d->phase == PH_TYPE ? "A: mostrar tudo"
                                                                       : "Direcional ou analógico, A confirma");
    return 1;
}

int game_map_cell(const Game* g, int r, int c) {
    (void)g;
    return find_node(c, r);
}

int game_cell_flags(const Game* g, int node) {
    int f = 0;
    if (g->blocked[node]) f |= CELL_BLK;
    int ci = case_at_node(node);
    if (ci >= 0) {
        int st = g->cases[ci].state;
        if (st == CS_RINGING || st == CS_TRAVEL || st == CS_ACTIVE) f |= CELL_EMERG;
        if (st == CS_DONE) f |= CELL_DONE;
    }
    if (node == g->pos) f |= CELL_HERE;
    if (node == g->mapSel) f |= CELL_SEL;
    return f;
}

int game_map_info(const Game* g, char* out, int cap) {
    int sel = g->mapSel;
    if (sel == g->pos)
        return snprintf(out, cap, "Você está aqui: %s.", NODES[g->pos].name);
    Route r;
    if (!route_find(g->pos, sel, g->blocked, &r))
        return snprintf(out, cap, "Sem caminho: o local está bloqueado.");
    char steps[200];
    route_text(&r, steps, sizeof steps);
    char clk[8]; clock_str(g->min, clk, sizeof clk);
    return snprintf(out, cap, "Ir para %s: %s. Custa %d min. Agora são %s.",
                    NODES[sel].name, steps, r.cost, clk);
}

int game_hud(const Game* g, char* out, int cap) {
    char clk[8]; clock_str(g->min, clk, sizeof clk);
    char dots[32] = "";
    int p = 0;
    for (int i = 0; i < 3; i++) p += snprintf(dots + p, sizeof dots - p, "%s", i < g->lives ? "●" : "○");
    return snprintf(out, cap, "%s   %s   Salvas %d/%d", clk, dots, g->solved, NCASES);
}

/* ---------- progresso ---------- */

#define SAVE_MAGIC 0x31305053u   /* "SP01" */

static void put32(uint8_t* b, int* p, int32_t v) {
    uint32_t u = (uint32_t)v;
    b[(*p)++] = u & 255; b[(*p)++] = (u >> 8) & 255;
    b[(*p)++] = (u >> 16) & 255; b[(*p)++] = (u >> 24) & 255;
}
static int32_t get32(const uint8_t* b, int* p) {
    uint32_t u = b[*p] | (b[*p + 1] << 8) | (b[*p + 2] << 16) | ((uint32_t)b[*p + 3] << 24);
    *p += 4;
    return (int32_t)u;
}
static int32_t fixed(float f) { return (int32_t)(f * 1000.0f + (f < 0 ? -0.5f : 0.5f)); }

int game_save_bytes(const Game* g, uint8_t* buf, int cap) {
    int need = 4 + 4 * 4 + NNODES * 4 + NCASES * 5 * 4 + NLETTERS * 2 * 4 + 4 + MAX_CLUES * 4;
    if (cap < need) return -1;
    int p = 0;
    put32(buf, &p, SAVE_MAGIC);
    put32(buf, &p, fixed(g->min));
    put32(buf, &p, g->lives);
    put32(buf, &p, g->solved);
    put32(buf, &p, g->pos);
    for (int i = 0; i < NNODES; i++) put32(buf, &p, g->blocked[i]);
    for (int i = 0; i < NCASES; i++) {
        put32(buf, &p, g->cases[i].state);
        put32(buf, &p, g->cases[i].si);
        put32(buf, &p, fixed(g->cases[i].deadline));
        put32(buf, &p, fixed(g->cases[i].ringAt));
        put32(buf, &p, g->cases[i].fails);
    }
    for (int i = 0; i < NLETTERS; i++) {
        put32(buf, &p, g->letters[i].shown);
        put32(buf, &p, g->letters[i].got);
    }
    put32(buf, &p, g->nclues);
    for (int i = 0; i < MAX_CLUES; i++) put32(buf, &p, i < g->nclues ? g->clues[i] : 0);
    return p;
}

int game_load_bytes(Game* g, const uint8_t* buf, int len) {
    int need = 4 + 4 * 4 + NNODES * 4 + NCASES * 5 * 4 + NLETTERS * 2 * 4 + 4 + MAX_CLUES * 4;
    if (len < need) return -1;
    int p = 0;
    if ((uint32_t)get32(buf, &p) != SAVE_MAGIC) return -1;
    float min = get32(buf, &p) / 1000.0f;
    int lives = get32(buf, &p), solved = get32(buf, &p), pos = get32(buf, &p);
    if (lives < 0 || lives > 3 || solved < 0 || solved > NCASES || pos < 0 || pos >= NNODES) return -1;
    int blocked[NNODES];
    for (int i = 0; i < NNODES; i++) blocked[i] = get32(buf, &p) ? 1 : 0;
    CaseState cases[NCASES];
    for (int i = 0; i < NCASES; i++) {
        cases[i].state = get32(buf, &p);
        cases[i].si = get32(buf, &p);
        cases[i].deadline = get32(buf, &p) / 1000.0f;
        cases[i].ringAt = get32(buf, &p) / 1000.0f;
        cases[i].fails = get32(buf, &p);
        if (cases[i].state < CS_WAIT || cases[i].state > CS_DONE) return -1;
        if (cases[i].si < 0 || cases[i].si >= CASES[i].nstages) cases[i].si = 0;
    }
    LetterState letters[NLETTERS];
    for (int i = 0; i < NLETTERS; i++) {
        letters[i].shown = get32(buf, &p) ? 1 : 0;
        letters[i].got = get32(buf, &p) ? 1 : 0;
    }
    int nclues = get32(buf, &p);
    if (nclues < 0 || nclues > MAX_CLUES) return -1;
    int clues[MAX_CLUES];
    for (int i = 0; i < MAX_CLUES; i++) clues[i] = get32(buf, &p);

    /* aplica; mesma regra de restore() do original */
    reset_run(g);
    g->started = 1; g->mode = MODE_CABIN;
    g->min = min; g->lives = lives; g->solved = solved; g->pos = pos; g->mapSel = pos;
    memcpy(g->blocked, blocked, sizeof blocked);
    g->nclues = nclues;
    memcpy(g->clues, clues, sizeof clues);
    memcpy(g->letters, letters, sizeof letters);
    for (int i = 0; i < NCASES; i++) {
        CaseState c = cases[i];
        if (c.state == CS_ACTIVE && c.si > 0) {
            g->cases[i] = (CaseState){CS_TRAVEL, c.si, g->min + TRAVEL_MIN, 0, c.fails};
        } else if (c.state == CS_ACTIVE || c.state == CS_RINGING) {
            g->cases[i] = (CaseState){CS_RINGING, 0, 0, g->min, c.fails};
        } else {
            g->cases[i] = (CaseState){c.state, c.si, c.deadline, 0, c.fails};
        }
    }
    g->px = 0; g->pz = 0.8f; g->yaw = 0; g->pitch = 0;
    return 0;
}
