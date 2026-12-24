/* Regras, IA do Bilheteiro, fluxo de telas e interface. */
#include "engine.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

static const char *NAMES[IT_COUNT] = {"", "MONOCULO", "CAFE PRETO", "ALAVANCA", "POLVORA EXTRA", "FREIO", "TELEGRAMA", "BUSSOLA", "LUVA DE VELUDO", "MARMITA VELHA"};
static const char *DESCS[IT_COUNT] = {"", "MOSTRA O CARTUCHO DA VEZ", "RECUPERA 1 VIDA", "EJETA O CARTUCHO DA VEZ",
    "PROXIMO TIRO CAUSA 2 DE DANO", "O ADVERSARIO PERDE A VEZ", "REVELA UM CARTUCHO FUTURO",
    "INVERTE REAL E FALSO", "ROUBA E USA UM ITEM DELE", "METADE: +2 VIDAS. METADE: -1"};
const char *game_item_name(Item it) { return NAMES[it]; }
const char *game_item_desc(Item it) { return DESCS[it]; }

static int rnd(Game *g, int n) {
    g->rng ^= g->rng << 13; g->rng ^= g->rng >> 17; g->rng ^= g->rng << 5;
    return (int)(g->rng % (uint32_t)n);
}
static void say(Game *g, const char *m) { snprintf(g->message, sizeof(g->message), "%s", m); g->message_timer = 2.6f; }
static int lives_left(const Game *g) { int n = 0; for (int i = g->shell_pos; i < g->shell_count; i++) n += g->chamber[i]; return n; }

void game_init(Game *g) { memset(g, 0, sizeof(*g)); g->rng = 0x9e3779b9u; }

void game_new_load(Game *g) {
    int n = 2 + rnd(g, g->round == 0 && !g->endless ? 3 : 7);
    int live = n/2;
    if (n > 3 && rnd(g, 2)) live += rnd(g, 2) ? 1 : -1;
    for (int i = 0; i < n; i++) g->chamber[i] = i < live;
    for (int i = n-1; i > 0; i--) { int j = rnd(g, i+1), t = g->chamber[i]; g->chamber[i] = g->chamber[j]; g->chamber[j] = t; }
    g->shell_count = n; g->shell_pos = 0; g->shown_live = live; g->shown_blank = n - live; g->boost = false;
    int give = g->endless ? 4 : g->round*2;
    for (int s = 0; s < 2; s++) {
        Side *d = &g->side[s];
        memset(d->known, 0, sizeof(d->known));
        d->skip = 0;
        for (int i = 0, got = 0; i < MAX_ITEMS && got < give; i++)
            if (d->items[i] == IT_NONE) { d->items[i] = (Item)(1 + rnd(g, IT_COUNT-1)); got++; }
    }
    g->turn = YOU; g->phase = PH_LOAD; g->timer = 0; g->cursor = 0;
}

static void start_round(Game *g) {
    static const int HP[3] = {2, 4, 5};
    int hp = g->endless ? 2 + rnd(g, 4) : HP[g->round];
    for (int s = 0; s < 2; s++) {
        memset(&g->side[s], 0, sizeof(Side));
        g->side[s].hp = g->side[s].max_hp = hp;
    }
    game_new_load(g);
}

void game_start(Game *g) {
    uint32_t seed = g->rng ^ (uint32_t)(g->elapsed*1000.0f);
    float t = g->elapsed;
    game_init(g);
    g->rng = seed ? seed : 1u; g->elapsed = t; g->scene = SCENE_PLAY;
    start_round(g);
}

static void hurt(Game *g, int who, int dmg) {
    g->side[who].hp -= dmg;
    if (g->side[who].hp < 0) g->side[who].hp = 0;
    if (who == YOU) g->damage_fx = 1.0f;
}

/* true se a partida mudou de estado (morte ou fim de estacao) */
static bool check_end(Game *g) {
    if (g->side[YOU].hp <= 0) { g->scene = SCENE_DEAD; g->timer = 0; return true; }
    if (g->side[DEALER].hp > 0) return false;
    g->timer = 0;
    if (!g->endless && g->round < 2) { g->phase = PH_ROUND; return true; }
    g->prize = g->prize ? g->prize*2 : 70000;
    g->streak++;
    g->phase = PH_WIN; g->cursor = 0;
    return true;
}

void game_shoot(Game *g, int target) {
    int who = g->turn, live = g->chamber[g->shell_pos];
    g->last_live = live; g->last_damage = live ? (g->boost ? 2 : 1) : 0;
    g->boost = false; g->shell_pos++; g->shot_target = target; g->shooter = who;
    if (live) { hurt(g, target, g->last_damage); g->shake = 1.0f; g->flash_fx = 1.0f; }
    say(g, live ? (g->last_damage > 1 ? "ESTRONDO DUPLO!" : "BANG!") : "CLIQUE... FALSO");
    if (target == who && !live) return;            /* falso em si mesmo: joga de novo */
    int other = !who;
    if (g->side[other].skip == 1) { g->side[other].skip = 2; return; }
    g->side[other].skip = 0;
    g->turn = other;
}

static void settle(Game *g) {
    if (check_end(g)) return;
    if (g->shell_pos >= g->shell_count) { game_new_load(g); return; }
    g->phase = g->turn == YOU ? PH_CHOOSE : PH_DEALER;
    g->timer = 0; g->cursor = 0;
}

static bool can_use(const Game *g, Item it) {
    const Side *me = &g->side[g->turn], *foe = &g->side[!g->turn];
    if (it == IT_NONE) return false;
    if (it == IT_COFFEE) return me->hp < me->max_hp;
    if (it == IT_POWDER) return !g->boost;
    if (it == IT_BRAKE) return foe->skip == 0;
    if (it == IT_GLOVE) { for (int i = 0; i < MAX_ITEMS; i++) if (foe->items[i] && foe->items[i] != IT_GLOVE) return true; return false; }
    return true;
}

static void apply(Game *g, Item it) {
    int who = g->turn, p = g->shell_pos;
    Side *me = &g->side[who], *foe = &g->side[!who];
    char b[96];
    g->anim_item = it;
    switch (it) {
    case IT_MONOCLE:
        me->known[p] = g->chamber[p] ? 1 : 2;
        say(g, who == YOU ? (g->chamber[p] ? "O CARTUCHO E REAL" : "O CARTUCHO E FALSO") : "ELE ESPIA A CAMARA...");
        break;
    case IT_COFFEE: me->hp++; say(g, "CAFE QUENTE: +1 VIDA"); break;
    case IT_LEVER:
        say(g, g->chamber[p] ? "EJETADO: REAL" : "EJETADO: FALSO"); g->shell_pos++; break;
    case IT_POWDER: g->boost = true; say(g, "OS CANOS FICAM EM BRASA"); break;
    case IT_BRAKE: foe->skip = 1; say(g, who == YOU ? "O BILHETEIRO FOI FREADO" : "VOCE FOI FREADO"); break;
    case IT_TELEGRAM: {
        if (g->shell_count - p < 2) { say(g, "TELEGRAMA EM BRANCO"); break; }
        int i = p + 1 + rnd(g, g->shell_count - p - 1);
        me->known[i] = g->chamber[i] ? 1 : 2;
        snprintf(b, sizeof(b), "O %d. CARTUCHO E %s", i - p + 1, g->chamber[i] ? "REAL" : "FALSO");
        say(g, who == YOU ? b : "ELE LE UM TELEGRAMA...");
    } break;
    case IT_COMPASS:
        g->chamber[p] ^= 1;
        for (int s = 0; s < 2; s++) if (g->side[s].known[p]) g->side[s].known[p] = 3 - g->side[s].known[p];
        say(g, "A AGULHA GIRA: CARTUCHO INVERTIDO"); break;
    case IT_LUNCH:
        if (rnd(g, 2)) { me->hp = me->hp + 2 > me->max_hp ? me->max_hp : me->hp + 2; say(g, "AINDA ESTAVA BOA: +2"); }
        else { hurt(g, who, 1); say(g, "ESTAVA ESTRAGADA: -1"); }
        break;
    default: break;
    }
}

bool game_use_item(Game *g, int slot) {
    Side *me = &g->side[g->turn];
    if (slot < 0 || slot >= MAX_ITEMS || !can_use(g, me->items[slot])) return false;
    Item it = me->items[slot];
    if (it == IT_GLOVE) return false;              /* a luva precisa de um alvo */
    me->items[slot] = IT_NONE;
    apply(g, it);
    return true;
}

static bool steal(Game *g, int glove, int target) {
    Side *me = &g->side[g->turn], *foe = &g->side[!g->turn];
    Item it = foe->items[target];
    if (it == IT_GLOVE || !can_use(g, it)) return false;
    me->items[glove] = IT_NONE; foe->items[target] = IT_NONE;
    apply(g, it);
    return true;
}

static int find(const Side *s, Item it) { for (int i = 0; i < MAX_ITEMS; i++) if (s->items[i] == it) return i; return -1; }

static bool dealer_try(Game *g, Item it) {
    int i = find(&g->side[DEALER], it);
    return i >= 0 && game_use_item(g, i);
}

/* Uma acao por chamada. Ele so sabe o que viu: nunca le a camara escondida. */
void game_dealer_act(Game *g) {
    Side *me = &g->side[DEALER], *you = &g->side[YOU];
    int p = g->shell_pos, live = lives_left(g), rest = g->shell_count - p;
    int k = me->known[p], unknown = 0, unk_live = live;
    for (int i = p; i < g->shell_count; i++) { if (me->known[i] == 1) unk_live--; else if (!me->known[i]) unknown++; }
    if (!k && unk_live <= 0) k = 2;
    if (!k && unk_live >= unknown) k = 1;
    float chance = k == 1 ? 1.0f : k == 2 ? 0.0f : (float)unk_live/(float)unknown;
    bool used = false;
    if (dealer_try(g, IT_COFFEE)) used = true;
    else if (!k && (dealer_try(g, IT_MONOCLE) || (rest > 2 && dealer_try(g, IT_TELEGRAM)))) used = true;
    else if (me->hp > 1 && me->hp <= me->max_hp - 2 && dealer_try(g, IT_LUNCH)) used = true;
    else if (k == 2 && dealer_try(g, IT_COMPASS)) used = true;
    else if (!k && chance == 0.5f && dealer_try(g, IT_LEVER)) used = true;
    else if (k == 1 && rest > 1 && dealer_try(g, IT_BRAKE)) used = true;
    else if ((k == 1 || chance > 0.65f) && you->hp > 1 && dealer_try(g, IT_POWDER)) used = true;
    else {
        int gl = find(me, IT_GLOVE);
        if (gl >= 0) {
            static const Item want[] = {IT_MONOCLE, IT_COFFEE, IT_BRAKE, IT_POWDER};
            for (int w = 0; w < 4 && !used; w++) {
                int t = find(you, want[w]);
                if (t >= 0 && !(want[w] == IT_MONOCLE && k) && !(want[w] == IT_POWDER && chance < 0.65f)) used = steal(g, gl, t);
            }
        }
    }
    if (used) {
        if (check_end(g)) return;
        if (g->shell_pos >= g->shell_count) { game_new_load(g); return; }
        g->phase = PH_ITEM; g->after_item = PH_DEALER; g->timer = 0; return;
    }
    game_shoot(g, chance >= 0.5f ? YOU : DEALER);
    g->phase = PH_SHOT; g->timer = 0; g->fired = false;
}

/* ---- atualizacao ---- */
void game_update(Game *g, const InputState *in, float dt) {
    dt = sg_clampf(dt, 0.0f, 0.08f);
    bool ok = in->pressed[KEY_E] || in->pressed[KEY_ENTER] || in->pressed[KEY_SPACE] || in->pad_a;
    bool back = in->pressed[KEY_ESCAPE] || in->pressed[KEY_Q] || in->pad_b;
    bool left = in->pressed[KEY_LEFT] || in->pressed[KEY_A], right = in->pressed[KEY_RIGHT] || in->pressed[KEY_D];
    bool up = in->pressed[KEY_UP] || in->pressed[KEY_W], down = in->pressed[KEY_DOWN] || in->pressed[KEY_S];
    if (g->paused) {
        if (ok || in->pressed[KEY_ESCAPE]) g->paused = false;
        else if (back) { g->paused = false; g->scene = SCENE_MENU; }
        return;
    }
    g->elapsed += dt;
    g->shake = sg_clampf(g->shake - dt*2.2f, 0, 1);
    g->damage_fx = sg_clampf(g->damage_fx - dt*0.9f, 0, 1);
    g->flash_fx = sg_clampf(g->flash_fx - dt*6.0f, 0, 1);
    g->message_timer = sg_clampf(g->message_timer - dt, 0, 10);
    if (g->scene == SCENE_MENU) {
        if (up) g->menu_selection = (g->menu_selection + 2) % 3;
        if (down) g->menu_selection = (g->menu_selection + 1) % 3;
        if (ok) {
            if (g->menu_selection == 0) game_start(g);
            else if (g->menu_selection == 1) g->scene = SCENE_HELP;
            else g->quit_requested = true;
        }
        return;
    }
    if (g->scene == SCENE_HELP) { if (ok || back) g->scene = SCENE_MENU; return; }
    if (g->scene == SCENE_DEAD || g->scene == SCENE_FINISHED) {
        g->timer += dt;
        if (g->timer > 1.2f && ok) g->scene = SCENE_MENU;
        return;
    }
    if (in->pressed[KEY_ESCAPE]) { g->paused = true; return; }
    g->timer += dt;
    Side *me = &g->side[YOU], *foe = &g->side[DEALER];
    switch (g->phase) {
    case PH_LOAD:
        if (g->timer > 3.2f || (ok && g->timer > 0.6f)) settle(g);
        break;
    case PH_CHOOSE:
        if (left || right || up || down) g->timer = 0;
        if (left) g->cursor = (g->cursor + MAX_ITEMS) % (MAX_ITEMS+1);
        if (right) g->cursor = (g->cursor + 1) % (MAX_ITEMS+1);
        if (up || down) g->cursor = 0;
        if (!ok) break;
        if (g->cursor == 0) { g->phase = PH_AIM; g->aim_target = DEALER; break; }
        if (!can_use(g, me->items[g->cursor-1])) { if (me->items[g->cursor-1]) say(g, "NAO DA PARA USAR AGORA"); break; }
        if (me->items[g->cursor-1] == IT_GLOVE) { g->phase = PH_STEAL; g->cursor = 1; break; }
        game_use_item(g, g->cursor-1);
        g->phase = PH_ITEM; g->after_item = PH_CHOOSE; g->timer = 0;
        break;
    case PH_STEAL: {
        int glove = find(me, IT_GLOVE);
        if (left) g->cursor = (g->cursor + 6) % MAX_ITEMS + 1;
        if (right) g->cursor = g->cursor % MAX_ITEMS + 1;
        if (back || glove < 0) { g->phase = PH_CHOOSE; g->cursor = 0; }
        else if (ok) {
            if (steal(g, glove, g->cursor-1)) { g->phase = PH_ITEM; g->after_item = PH_CHOOSE; g->timer = 0; }
            else if (foe->items[g->cursor-1]) say(g, "ESSE NAO DA PARA ROUBAR");
        }
    } break;
    case PH_AIM:
        if (up) g->aim_target = DEALER;
        if (down) g->aim_target = YOU;
        if (back) g->phase = PH_CHOOSE;
        else if (ok) { game_shoot(g, g->aim_target); g->phase = PH_SHOT; g->timer = 0; g->fired = false; }
        break;
    case PH_ITEM:
        if (g->timer > 1.3f) { if (check_end(g)) break; if (g->shell_pos >= g->shell_count) game_new_load(g); else { g->phase = g->after_item; g->timer = 0; g->cursor = 0; } }
        break;
    case PH_SHOT:
        if (g->timer >= 0.9f && !g->fired) { g->fired = true; if (g->last_live) { g->shake = 1; g->flash_fx = 1; if (g->shot_target == YOU) g->damage_fx = 1; } }
        if (g->timer > 2.3f) settle(g);
        break;
    case PH_DEALER:
        if (g->timer > 1.1f) game_dealer_act(g);
        break;
    case PH_ROUND:
        if (g->timer > 2.5f) { g->round++; start_round(g); }
        break;
    case PH_WIN:
        if (left || right) g->cursor = !g->cursor;
        if (ok && g->timer > 1.0f) {
            if (g->cursor == 0) { g->endless = true; start_round(g); }
            else { g->scene = SCENE_FINISHED; g->timer = 0; }
        }
        break;
    }
}

/* ---- interface ---- */
static void panel(Renderer *r, int x, int y, int w, int h) {
    renderer_blend(r, x, y, w, h, 0x000000, 190);
    renderer_rect(r, x, y, w, 1, 0xd8d8d8);
    renderer_rect(r, x, y+h-1, w, 1, 0xd8d8d8);
}
static void shadow_text(Renderer *r, int y, const char *s, uint32_t c, int sc) {
    int len = (int)strlen(s), x = (GAME_W - (len*6*sc - sc))/2;
    renderer_text(r, x+1, y+1, s, 0x000000, sc);
    renderer_text(r, x, y, s, c, sc);
}

void game_render(Renderer *r, const Game *g) {
    /* quem segura a arma durante o tiro e quem atirou, mesmo que a vez ja tenha mudado */
    Game view = *g;
    if (g->phase == PH_SHOT) view.turn = g->shooter;
    /* esconde o dano ate o disparo aparecer */
    if (g->phase == PH_SHOT && !g->fired) { view.damage_fx = view.flash_fx = view.shake = 0; view.side[g->shot_target].hp += g->last_damage; }
    world_render(r, &view);
    char b[96];
    if (g->scene == SCENE_MENU) {
        float t = g->elapsed;
        for (int x = 0; x < 200; x += 4) renderer_blend(r, x, 0, 4, GAME_H, 0, 225 - x);
        int dim = fmodf(t, 5.3f) < 0.10f;
        for (int d = 3; d >= 0; d--) {
            uint32_t c = d ? 0x303030 - d*0x0a0a0a : dim ? 0x707070 : 0xf2f2f2;
            renderer_text(r, 20+d, 26+d, "ULTIMA", c, 4);
            renderer_text(r, 20+d, 60+d, "PARADA", c, 4);
        }
        renderer_rect(r, 20, 94, 138, 1, 0x8a1010);
        static const char *opt[3] = {"EMBARCAR", "COMO JOGAR", "SAIR"};
        for (int i = 0; i < 3; i++) {
            int y = 112 + i*22, on = i == g->menu_selection, x = on ? 26 : 20;
            if (on) {
                renderer_rect(r, x+3, y-2, 112, 17, 0x000000);
                renderer_rect(r, x, y-5, 112, 17, 0xf2f2f2);
                renderer_rect(r, x+1, y-4, 110, 15, 0x101010);
                renderer_rect(r, x+1, y-4, 2, 15, 0x9a1414);
            }
            renderer_text(r, x+10, y, opt[i], on ? 0xffffff : 0x707070, 1);
        }
        /* riscos de filme antigo e faixas de cinema */
        unsigned f = (unsigned)(t*12);
        renderer_blend(r, (int)(f*7919u % GAME_W), 0, 1, GAME_H, 0xffffff, 18);
        renderer_rect(r, 0, 0, GAME_W, 9, 0); renderer_rect(r, 0, GAME_H-9, GAME_W, 9, 0);
        return;
    }
    if (g->scene == SCENE_HELP) {
        static const char *line[] = {"A ESPINGARDA TEM CARTUCHOS REAIS E FALSOS.", "VOCE VE QUANTOS SAO, NAO A ORDEM.",
            "ATIRE EM SI OU NO BILHETEIRO.", "FALSO EM SI MESMO: VOCE JOGA DE NOVO.", "A PARTIR DA 2. ESTACAO HA ITENS.",
            "SAO 3 ESTACOES. DEPOIS: DOBRAR OU DESCER.", "", "SETAS: ESCOLHER   E/ENTER: CONFIRMAR", "ESC: PAUSA   CONTROLE: A, B, START"};
        panel(r, 18, 20, 284, 160);
        shadow_text(r, 30, "COMO JOGAR", 0xffffff, 2);
        for (int i = 0; i < 9; i++) shadow_text(r, 56 + i*13, line[i], 0xd0d4dc, 1);
        return;
    }
    if (g->scene == SCENE_DEAD) {
        renderer_blend(r, 0, 0, GAME_W, GAME_H, 0x000000, (int)(sg_clampf(g->timer, 0, 1)*225));
        shadow_text(r, 80, "FIM DA LINHA", 0xc83830, 3);
        if (g->timer > 1.2f) shadow_text(r, 124, "APERTE PARA VOLTAR", 0x909090, 1);
        return;
    }
    if (g->scene == SCENE_FINISHED) {
        panel(r, 40, 62, 240, 76);
        shadow_text(r, 72, "VOCE DESCEU VIVO", 0xf0f0f0, 2);
        snprintf(b, sizeof(b), "PREMIO: %ld MOEDAS", g->prize);
        shadow_text(r, 100, b, 0xffffff, 1);
        shadow_text(r, 118, "APERTE PARA VOLTAR", 0x909090, 1);
        return;
    }
    if (g->endless) { snprintf(b, sizeof(b), "X%d", g->streak + 1); renderer_text(r, 6, 5, b, 0xe0e0e0, 1); }
    else for (int i = 0; i < 3; i++) renderer_rect(r, 6 + i*8, 6, 5, 5, i <= g->round ? 0xe8e8e8 : 0x404040);
    if (g->message_timer > 0 && (g->phase != PH_SHOT || g->fired)) shadow_text(r, 17, g->message, 0xfff0d0, 1);
    if (g->phase == PH_LOAD) {
        panel(r, 62, 66, 196, 58);
        snprintf(b, sizeof(b), "%d REAIS   %d FALSOS", g->shown_live, g->shown_blank);
        shadow_text(r, 73, b, 0xffffff, 1);
        int x = 160 - g->shell_count*7;
        for (int i = 0; i < g->shell_count; i++) {
            /* mostrados agrupados: a ordem real fica escondida */
            uint32_t c = i < g->shown_live ? 0xb01818 : 0x585858;
            renderer_rect(r, x + i*14 + 2, 87, 9, 21, c);
            renderer_rect(r, x + i*14 + 3, 88, 2, 19, 0xffffff);
            renderer_rect(r, x + i*14 + 2, 108, 9, 7, 0xc8a050);
        }
    } else if (g->phase == PH_CHOOSE || g->phase == PH_STEAL) {
        int s = g->phase == PH_STEAL ? DEALER : YOU;
        Item it = g->cursor ? g->side[s].items[g->cursor-1] : IT_NONE;
        shadow_text(r, 182, g->phase == PH_CHOOSE && !g->cursor ? "ESPINGARDA" : it ? NAMES[it] : "VAZIO", 0xffffff, 1);
        if (it && g->timer > 0.7f) shadow_text(r, 191, DESCS[it], 0x909090, 1);
    } else if (g->phase == PH_AIM) {
        shadow_text(r, 172, g->aim_target == DEALER ? "> NO BILHETEIRO <" : "NO BILHETEIRO", g->aim_target == DEALER ? 0xffffff : 0x606060, 1);
        shadow_text(r, 184, g->aim_target == YOU ? "> EM VOCE <" : "EM VOCE", g->aim_target == YOU ? 0xffffff : 0x606060, 1);
    } else if (g->phase == PH_ROUND) {
        panel(r, 60, 82, 200, 34);
        shadow_text(r, 92, "PROXIMA ESTACAO", 0xf0f0f0, 2);
    } else if (g->phase == PH_WIN) {
        panel(r, 40, 62, 240, 74);
        shadow_text(r, 70, "O BILHETEIRO CAIU", 0xf0f0f0, 2);
        snprintf(b, sizeof(b), "PREMIO: %ld MOEDAS", g->prize);
        shadow_text(r, 94, b, 0xffffff, 1);
        shadow_text(r, 116, g->cursor == 0 ? "> DOBRAR OU NADA <     DESCER" : "DOBRAR OU NADA     > DESCER <", 0xffffff, 1);
    }
    if (g->paused) {
        renderer_blend(r, 0, 0, GAME_W, GAME_H, 0x000000, 170);
        shadow_text(r, 80, "PAUSA", 0xf0f0f0, 3);
        shadow_text(r, 118, "ENTER/A: CONTINUAR   Q/B: MENU", 0xd0d4dc, 1);
    }
}

bool game_self_test(void) {
    Game g;
    game_init(&g);
    game_start(&g);
    g.chamber[0] = 0; g.chamber[1] = 1; g.shell_count = 2; g.shell_pos = 0; g.turn = YOU;
    game_shoot(&g, YOU);
    if (g.turn != YOU || g.side[YOU].hp != 2) return false;
    game_shoot(&g, DEALER);
    return g.turn == DEALER && g.side[DEALER].hp == 1;
}
