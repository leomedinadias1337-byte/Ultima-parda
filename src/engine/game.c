/* Regras, IA do Bilheteiro, 2 jogadores em um controle, final e interface. */
#include "engine.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

static const char *NAMES[IT_COUNT] = {"", "MONOCULO", "CAFE PRETO", "ALAVANCA", "POLVORA EXTRA", "FREIO",
    "TELEGRAMA", "BUSSOLA", "LUVA DE VELUDO", "MARMITA VELHA",
    "COLETE", "ESPELHO", "AMULETO", "RELOGIO", "CONTADOR", "FERRADURA", "MOEDA", "RUM", "TROCA", "GRAMPO"};
static const char *DESCS[IT_COUNT] = {"", "MOSTRA O CARTUCHO DA VEZ", "RECUPERA 1 VIDA", "EJETA O CARTUCHO DA VEZ",
    "PROXIMO TIRO CAUSA 2 DE DANO", "O ADVERSARIO PERDE A VEZ", "REVELA UM CARTUCHO FUTURO",
    "INVERTE REAL E FALSO", "ROUBA E USA UM ITEM DELE", "METADE: +2 VIDAS. METADE: -1",
    "ABSORVE 1 DE DANO DO PROXIMO TIRO", "O PROXIMO TIRO CONTRA VOCE VOLTA", "EMBARALHA OS CARTUCHOS QUE FALTAM",
    "O PROXIMO TIRO SEU NAO PASSA A VEZ", "REVELA QUANTOS REAIS RESTAM", "+1 DE VIDA MAXIMA E +1 DE VIDA",
    "O PROXIMO TIRO VAI PRA QUEM A MOEDA ESCOLHER", "+2 DE VIDA. A MAO TREME: TIRO EM VOCE",
    "TROCA SUA VIDA PELA DELE SE FOR MENOR", "TIRA UM CARTUCHO REAL DA ARMA"};
const char *game_item_name(Item it) { return NAMES[it]; }
const char *game_item_desc(Item it) { return DESCS[it]; }

/* texto do final: uma linha aparece a cada 2,2 s */
#define END_LINES 5
#define END_STEP 2.2f
static const char *ENDING[END_LINES] = {
    "A ESTACAO FICOU PARA TRAS.",
    "O BILHETEIRO CAIU E A ARMA ESFRIOU.",
    "VOCE DESCEU VIVO, COM O PREMIO.",
    "NINGUEM SABE QUAIS CARTUCHOS ERAM DE VERDADE.",
    "E ISSO JA NAO IMPORTA."};

static int rnd(Game *g, int n) {
    g->rng ^= g->rng << 13; g->rng ^= g->rng >> 17; g->rng ^= g->rng << 5;
    return (int)(g->rng % (uint32_t)n);
}
static void say(Game *g, const char *m) { snprintf(g->message, sizeof(g->message), "%s", m); g->message_timer = 2.6f; }
static int lives_left(const Game *g) { int n = 0; for (int i = g->shell_pos; i < g->shell_count; i++) n += g->chamber[i]; return n; }

void game_init(Game *g) { memset(g, 0, sizeof(*g)); g->rng = 0x9e3779b9u; g->fisheye = true; }

void game_new_load(Game *g) {
    int n = 2 + rnd(g, g->round == 0 && !g->endless && !g->versus ? 3 : 7);
    int live = n/2;
    if (n > 3 && rnd(g, 2)) live += rnd(g, 2) ? 1 : -1;
    for (int i = 0; i < n; i++) g->chamber[i] = i < live;
    for (int i = n-1; i > 0; i--) { int j = rnd(g, i+1), t = g->chamber[i]; g->chamber[i] = g->chamber[j]; g->chamber[j] = t; }
    g->shell_count = n; g->shell_pos = 0; g->shown_live = live; g->shown_blank = n - live; g->boost = false;
    int give = g->versus ? 2 : g->endless ? 4 : g->round*2;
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
    int hp = g->versus ? 3 : g->endless ? 2 + rnd(g, 4) : HP[g->round];
    for (int s = 0; s < 2; s++) {
        memset(&g->side[s], 0, sizeof(Side));
        g->side[s].hp = g->side[s].max_hp = hp;
    }
    game_new_load(g);
}

void game_start(Game *g) {
    /* recomeca a partida mas mantem as escolhas do menu (2 jogadores, fish eye) */
    uint32_t seed = g->rng ^ (uint32_t)(g->elapsed*1000.0f);
    float t = g->elapsed;
    bool vs = g->versus, fish = g->fisheye;
    game_init(g);
    g->rng = seed ? seed : 1u; g->elapsed = t; g->scene = SCENE_PLAY;
    g->versus = vs; g->fisheye = fish;
    start_round(g);
}

/* o colete absorve 1 de dano, uma vez */
static int soak(Game *g, int who, int dmg) {
    if (dmg > 0 && g->side[who].vest) { g->side[who].vest = false; return dmg > 1 ? dmg - 1 : 0; }
    return dmg;
}

static void hurt(Game *g, int who, int dmg) {
    if (dmg <= 0) return;
    g->side[who].hp -= dmg;
    if (g->side[who].hp < 0) g->side[who].hp = 0;
    if (who == g->viewer) g->damage_fx = 1.0f;
    audio_trigger(SFX_HURT);
}

/* true se a partida mudou de estado (morte ou fim de estacao) */
static bool check_end(Game *g) {
    if (g->versus) {
        if (g->side[YOU].hp > 0 && g->side[DEALER].hp > 0) return false;
        g->winner = g->side[YOU].hp > 0 ? YOU : DEALER;
        g->scene = SCENE_DEAD; g->timer = 0; audio_trigger(SFX_WIN);
        return true;
    }
    if (g->side[YOU].hp <= 0) { g->scene = SCENE_DEAD; g->timer = 0; audio_trigger(SFX_LOSE); return true; }
    if (g->side[DEALER].hp > 0) return false;
    g->timer = 0;
    if (!g->endless && g->round < 2) { g->phase = PH_ROUND; return true; }
    g->prize = g->prize ? g->prize*2 : 70000;
    g->streak++;
    g->phase = PH_WIN; g->cursor = 0; audio_trigger(SFX_WIN);
    return true;
}

void game_shoot(Game *g, int target) {
    int who = g->turn, live = g->chamber[g->shell_pos];
    bool coin = g->coin, bounced = false;
    if (coin) { g->coin = false; target = rnd(g, 2) ? YOU : DEALER; }
    if (target != who && g->side[target].mirror) { g->side[target].mirror = false; target = who; bounced = true; }
    if (g->side[who].tremor) { g->side[who].tremor = false; target = who; }
    int dmg = live ? (g->boost ? 2 : 1) : 0;
    if (live) dmg = soak(g, target, dmg);
    g->last_live = live; g->last_damage = dmg; g->boost = false; g->shell_pos++;
    g->shot_target = target; g->shooter = who;
    if (live) { hurt(g, target, dmg); g->shake = 1.0f; g->flash_fx = 1.0f; }
    if (bounced && live) say(g, "O ESPELHO DEVOLVEU O TIRO");
    else if (coin) say(g, live ? "A MOEDA DECIDIU: BANG" : "A MOEDA DECIDIU: CLIQUE");
    else if (!live) say(g, "CLIQUE... FALSO");
    else if (dmg == 0) say(g, "O COLETE SEGUROU O TIRO");
    else say(g, dmg > 1 ? "ESTRONDO DUPLO!" : "BANG!");
    audio_trigger(live ? SFX_BANG : SFX_BLANK);
    if (target == who && !live) return;            /* falso em si mesmo: joga de novo */
    if (g->side[who].extra) { g->side[who].extra = false; return; }   /* relogio: nao passa a vez */
    int other = !who;
    if (g->side[other].skip == 1) { g->side[other].skip = 2; return; }
    g->side[other].skip = 0;
    g->turn = other;
}

static void settle(Game *g) {
    if (check_end(g)) return;
    if (g->shell_pos >= g->shell_count) { game_new_load(g); return; }
    g->timer = 0; g->cursor = 0;
    if (g->versus) {
        /* um controle: se a vez passou para o outro, tela de "passe o controle" */
        if (g->turn != g->viewer) { g->phase = PH_PASS; audio_trigger(SFX_PASS); }
        else g->phase = PH_CHOOSE;
        return;
    }
    g->phase = g->turn == YOU ? PH_CHOOSE : PH_DEALER;
}

static bool can_use(const Game *g, Item it) {
    const Side *me = &g->side[g->turn], *foe = &g->side[!g->turn];
    if (it == IT_NONE) return false;
    switch (it) {
    case IT_COFFEE:    return me->hp < me->max_hp;
    case IT_POWDER:    return !g->boost;
    case IT_BRAKE:     return foe->skip == 0;
    case IT_GLOVE:     for (int i = 0; i < MAX_ITEMS; i++) if (foe->items[i] && foe->items[i] != IT_GLOVE) return true; return false;
    case IT_VEST:      return !me->vest;
    case IT_MIRROR:    return !me->mirror;
    case IT_CHARM:     return g->shell_count - g->shell_pos >= 2;
    case IT_CLOCK:     return !me->extra;
    case IT_COIN:      return !g->coin;
    case IT_SWAP:      return me->hp < foe->hp;
    case IT_STAPLE:    return lives_left(g) > 0;
    default:           return true;
    }
}

static void apply(Game *g, Item it) {
    int who = g->turn, p = g->shell_pos;
    bool mine = who == g->viewer;          /* quem usa e quem segura o controle agora */
    Side *me = &g->side[who], *foe = &g->side[!who];
    char b[96];
    g->anim_item = it;
    switch (it) {
    case IT_MONOCLE:
        me->known[p] = g->chamber[p] ? 1 : 2;
        say(g, mine ? (g->chamber[p] ? "O CARTUCHO E REAL" : "O CARTUCHO E FALSO") : "ELE ESPIA A CAMARA...");
        break;
    case IT_COFFEE: me->hp++; say(g, "CAFE QUENTE: +1 VIDA"); break;
    case IT_LEVER:
        say(g, g->chamber[p] ? "EJETADO: REAL" : "EJETADO: FALSO"); g->shell_pos++; break;
    case IT_POWDER: g->boost = true; say(g, "OS CANOS FICAM EM BRASA"); break;
    case IT_BRAKE: foe->skip = 1; say(g, mine ? (g->versus ? "O ADVERSARIO FOI FREADO" : "O BILHETEIRO FOI FREADO") : "VOCE FOI FREADO"); break;
    case IT_TELEGRAM: {
        if (g->shell_count - p < 2) { say(g, "TELEGRAMA EM BRANCO"); break; }
        int i = p + 1 + rnd(g, g->shell_count - p - 1);
        me->known[i] = g->chamber[i] ? 1 : 2;
        snprintf(b, sizeof(b), "O %d. CARTUCHO E %s", i - p + 1, g->chamber[i] ? "REAL" : "FALSO");
        say(g, mine ? b : "ELE LE UM TELEGRAMA...");
    } break;
    case IT_COMPASS:
        g->chamber[p] ^= 1;
        for (int s = 0; s < 2; s++) if (g->side[s].known[p]) g->side[s].known[p] = 3 - g->side[s].known[p];
        say(g, "A AGULHA GIRA: CARTUCHO INVERTIDO"); break;
    case IT_LUNCH:
        if (rnd(g, 2)) { me->hp = me->hp + 2 > me->max_hp ? me->max_hp : me->hp + 2; say(g, "AINDA ESTAVA BOA: +2"); }
        else { hurt(g, who, soak(g, who, 1)); say(g, "ESTAVA ESTRAGADA: -1"); }
        break;
    case IT_VEST:
        me->vest = true;
        say(g, mine ? "COLETE VESTIDO: 1 DE DANO A MENOS" : "ELE VESTE UM COLETE...");
        break;
    case IT_MIRROR:
        me->mirror = true;
        say(g, mine ? "ESPELHO: O PROXIMO TIRO CONTRA VOCE VOLTA" : "ELE SEGURA UM ESPELHO...");
        break;
    case IT_CHARM:
        /* embaralha so o que falta: o numero de reais continua o mesmo */
        for (int i = g->shell_count - 1; i > p; i--) {
            int j = p + rnd(g, i - p + 1), t = g->chamber[i];
            g->chamber[i] = g->chamber[j]; g->chamber[j] = t;
        }
        for (int s = 0; s < 2; s++) for (int i = p; i < g->shell_count; i++) g->side[s].known[i] = 0;
        say(g, mine ? "AMULETO: O TAMBOR FOI EMBARALHADO" : "ELE REZA SOBRE O TAMBOR...");
        break;
    case IT_CLOCK:
        me->extra = true;
        say(g, mine ? "RELOGIO: SEU PROXIMO TIRO NAO PASSA A VEZ" : "ELE CONFERE UM RELOGIO...");
        break;
    case IT_COUNTER:
        snprintf(b, sizeof(b), "RESTAM %d REAIS NO TAMBOR", lives_left(g));
        say(g, mine ? b : "ELE CONTA OS CARTUCHOS...");
        break;
    case IT_HORSESHOE:
        me->max_hp++; me->hp++;
        say(g, mine ? "FERRADURA DA SORTE: +1 DE VIDA MAXIMA" : "ELE GANHA UMA FERRADURA...");
        break;
    case IT_COIN:
        g->coin = true;
        say(g, "MOEDA NO AR: O PROXIMO TIRO SE DECIDE");
        break;
    case IT_RUM:
        me->hp = me->hp + 2 > me->max_hp ? me->max_hp : me->hp + 2;
        me->tremor = true;
        say(g, mine ? "RUM: +2 DE VIDA. A MAO TREME, O TIRO E SEU" : "ELE VIRA UM RUM...");
        break;
    case IT_SWAP:
        if (me->hp < foe->hp) {
            int t = me->hp; me->hp = foe->hp; foe->hp = t;
            if (me->hp > me->max_hp) me->hp = me->max_hp;
            if (foe->hp > foe->max_hp) foe->hp = foe->max_hp;
            say(g, mine ? "TROCA FEITA: A VIDA DELE VIROU SUA" : "ELE TROCA A VIDA COM VOCE");
        } else say(g, "NADA PARA TROCAR");
        break;
    case IT_STAPLE:
        for (int i = p; i < g->shell_count; i++) if (g->chamber[i]) { g->chamber[i] = 0; break; }
        say(g, mine ? "GRAMPO: UM REAL SAIU DA ARMA" : "ELE TIRA ALGO DA ARMA");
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
    audio_trigger(SFX_ITEM);
    return true;
}

static bool steal(Game *g, int glove, int target) {
    Side *me = &g->side[g->turn], *foe = &g->side[!g->turn];
    Item it = foe->items[target];
    if (it == IT_GLOVE || !can_use(g, it)) return false;
    me->items[glove] = IT_NONE; foe->items[target] = IT_NONE;
    apply(g, it);
    audio_trigger(SFX_ITEM);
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
    else if (me->hp <= 1 && dealer_try(g, IT_HORSESHOE)) used = true;
    else if (chance >= 0.5f && !me->vest && dealer_try(g, IT_VEST)) used = true;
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
        bool mu = up || in->nav_up, md = down || in->nav_down;
        if (mu) g->menu_selection = (g->menu_selection + 3) % 4;
        if (md) g->menu_selection = (g->menu_selection + 1) % 4;
        if (mu || md) audio_trigger(SFX_CLICK);
        if (ok) {
            audio_trigger(SFX_UI);
            if (g->menu_selection == 0 || g->menu_selection == 1) { g->versus = g->menu_selection == 1; game_start(g); }
            else if (g->menu_selection == 2) g->scene = SCENE_HELP;
            else g->quit_requested = true;
        }
        return;
    }
    if (g->scene == SCENE_HELP) { if (ok || back) g->scene = SCENE_MENU; return; }
    if (g->scene == SCENE_DEAD) {
        g->timer += dt;
        if (g->timer > 1.2f && ok) g->scene = SCENE_MENU;
        return;
    }
    if (g->scene == SCENE_FINISHED) {
        g->timer += dt;
        if (g->timer > END_LINES*END_STEP + 2.0f && ok) g->scene = SCENE_MENU;
        return;
    }
    if (in->pressed[KEY_ESCAPE]) { g->paused = true; return; }
    /* olhar livre: analogico esquerdo ou direito; X ou R recentra; Y ou F liga o fish eye */
    if (in->pad_y || in->pressed[KEY_F]) g->fisheye = !g->fisheye;
    if (in->pad_x || in->pressed[KEY_R]) { g->look_yaw = 0; g->look_pitch = 0; }
    if (g->phase != PH_PASS) {
        g->look_yaw = sg_clampf(g->look_yaw + (in->move_x*2.6f + in->look_x*1.4f)*dt, -1.6f, 1.6f);   /* yaw positivo gira para a direita */
        g->look_pitch = sg_clampf(g->look_pitch + (in->move_y*1.8f + in->look_y*1.0f)*dt, -0.55f, 0.45f);
    }
    g->timer += dt;
    Side *me = &g->side[g->turn], *foe = &g->side[!g->turn];
    switch (g->phase) {
    case PH_LOAD:
        if (g->timer > 3.2f || (ok && g->timer > 0.6f)) settle(g);
        break;
    case PH_CHOOSE:
        if (left || right || up || down) { g->timer = 0; audio_trigger(SFX_CLICK); }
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
        if (g->cursor < 1 || g->cursor > MAX_ITEMS) g->cursor = 1;   /* a escolha de roubo comeca em 1 */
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
        /* o alvo e relativo a quem joga: "voce" e o proprio seat de quem tem a vez */
        if (up) g->aim_target = DEALER;
        if (down) g->aim_target = YOU;
        if (back) g->phase = PH_CHOOSE;
        else if (ok) {
            game_shoot(g, g->aim_target == YOU ? g->turn : !g->turn);
            g->phase = PH_SHOT; g->timer = 0; g->fired = false;
        }
        break;
    case PH_ITEM:
        if (g->timer > 1.3f) { if (check_end(g)) break; if (g->shell_pos >= g->shell_count) game_new_load(g); else { g->phase = g->after_item; g->timer = 0; g->cursor = 0; } }
        break;
    case PH_SHOT:
        if (g->timer >= 0.9f && !g->fired) { g->fired = true; if (g->last_live) { g->shake = 1; g->flash_fx = 1; if (g->shot_target == g->viewer) g->damage_fx = 1; } }
        if (g->timer > 2.3f) settle(g);
        break;
    case PH_DEALER:
        if (g->timer > 1.1f) game_dealer_act(g);
        break;
    case PH_ROUND:
        if (g->timer > 2.5f) { g->round++; start_round(g); }
        break;
    case PH_PASS:
        if (ok && g->timer > 0.8f) {
            g->viewer = g->turn;              /* o controle passa: a camera e do outro jogador */
            g->look_yaw = g->look_pitch = 0;
            g->phase = PH_CHOOSE; g->timer = 0; g->cursor = 0;
            audio_trigger(SFX_UI);
        }
        break;
    case PH_WIN:
        if (left || right) g->cursor = !g->cursor;
        if (ok && g->timer > 1.0f) {
            if (g->cursor == 0) { g->endless = true; start_round(g); }
            else { g->scene = SCENE_FINISHED; g->timer = 0; audio_trigger(SFX_UI); }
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

/* Visao de quem segura o controle. Em 2 jogadores, os lados sao trocados: a camera
   e a primeira pessoa de quem joga, com os seus itens e a sua espingarda perto. */
static Game view_for(const Game *g) {
    Game v = *g;
    if (g->versus && g->viewer == DEALER) {
        Side tmp = v.side[YOU]; v.side[YOU] = v.side[DEALER]; v.side[DEALER] = tmp;
        v.turn = !g->turn; v.shooter = !g->shooter; v.shot_target = !g->shot_target;
    }
    return v;
}

void game_render(Renderer *r, const Game *g) {
    renderer_set_fisheye(r, g->fisheye);
    Game view = view_for(g);
    /* quem segura a arma durante o tiro e quem atirou, mesmo que a vez ja tenha mudado */
    if (g->phase == PH_SHOT) view.turn = view.shooter;
    /* esconde o dano ate o disparo aparecer */
    if (g->phase == PH_SHOT && !g->fired) { view.damage_fx = view.flash_fx = view.shake = 0; view.side[view.shot_target].hp += g->last_damage; }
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
        static const char *opt[4] = {"EMBARCAR", "2 JOGADORES", "COMO JOGAR", "SAIR"};
        for (int i = 0; i < 4; i++) {
            int y = 106 + i*18, on = i == g->menu_selection, x = on ? 26 : 20;
            if (on) {
                renderer_rect(r, x+3, y-2, 112, 15, 0x000000);
                renderer_rect(r, x, y-5, 112, 15, 0xf2f2f2);
                renderer_rect(r, x+1, y-4, 110, 13, 0x101010);
                renderer_rect(r, x+1, y-4, 2, 13, 0x9a1414);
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
            "ATIRE EM SI OU NO ADVERSARIO.", "FALSO EM SI MESMO: VOCE JOGA DE NOVO.", "A PARTIR DA 2. ESTACAO HA ITENS.",
            "SAO 3 ESTACOES. DEPOIS: DOBRAR OU DESCER.", "2 JOGADORES: O CONTROLE PASSA A CADA VEZ.", "ANALOGICO: OLHAR LIVRE. X: CENTRALIZAR.", "A: CONFIRMAR  B: VOLTAR  START: PAUSA"};
        panel(r, 18, 20, 284, 160);
        shadow_text(r, 30, "COMO JOGAR", 0xffffff, 2);
        for (int i = 0; i < 9; i++) shadow_text(r, 56 + i*13, line[i], 0xd0d4dc, 1);
        return;
    }
    if (g->scene == SCENE_DEAD) {
        renderer_blend(r, 0, 0, GAME_W, GAME_H, 0x000000, (int)(sg_clampf(g->timer, 0, 1)*225));
        if (g->versus) {
            snprintf(b, sizeof(b), "JOGADOR %d VENCEU", g->winner == YOU ? 1 : 2);
            shadow_text(r, 80, b, 0xf0d070, 2);
        } else shadow_text(r, 80, "FIM DA LINHA", 0xc83830, 3);
        if (g->timer > 1.2f) shadow_text(r, 124, "APERTE PARA VOLTAR", 0x909090, 1);
        return;
    }
    if (g->scene == SCENE_FINISHED) {
        /* o final: linhas aparecem uma a uma, sem HUD */
        renderer_blend(r, 0, 0, GAME_W, GAME_H, 0x000000, 235);
        shadow_text(r, 26, "ULTIMA PARADA", 0x909090, 1);
        for (int i = 0; i < END_LINES; i++) {
            float t = g->timer - 0.6f - i*END_STEP;
            if (t <= 0) break;
            uint32_t c = (uint32_t)(sg_clampf(t, 0, 1) * 200.0f);
            shadow_text(r, 66 + i*18, ENDING[i], (c << 16) | (c << 8) | c, 1);
        }
        float tail = g->timer - END_LINES*END_STEP;
        if (tail > 0.4f) {
            snprintf(b, sizeof(b), "PREMIO: %ld MOEDAS", g->prize);
            shadow_text(r, 150, b, 0xf0d070, 1);
        }
        if (tail > 1.2f) shadow_text(r, 172, "FIM", 0xc83830, 2);
        if (tail > 2.0f) shadow_text(r, 196, "APERTE PARA VOLTAR", 0x909090, 1);
        return;
    }
    if (g->endless) { snprintf(b, sizeof(b), "X%d", g->streak + 1); renderer_text(r, 6, 5, b, 0xe0e0e0, 1); }
    else for (int i = 0; i < 3; i++) renderer_rect(r, 6 + i*8, 6, 5, 5, i <= g->round ? 0xe8e8e8 : 0x404040);
    if (g->message_timer > 0 && (g->phase != PH_SHOT || g->fired)) shadow_text(r, 17, g->message, 0xfff0d0, 1);
    if (g->phase == PH_PASS) {
        /* a mesa fica escura: o outro jogador nao ve as cartas e os itens */
        renderer_blend(r, 0, 0, GAME_W, GAME_H, 0x000000, 250);
        shadow_text(r, 80, "PASSE O CONTROLE", 0xf0f0f0, 2);
        snprintf(b, sizeof(b), "VEZ DO JOGADOR %d", g->turn == YOU ? 1 : 2);
        shadow_text(r, 112, b, 0xffffff, 1);
        if (g->timer > 0.8f) shadow_text(r, 132, "APERTE A QUANDO ESTIVER PRONTO", 0x909090, 1);
        return;
    }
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
        Item it = g->cursor ? view.side[s].items[g->cursor-1] : IT_NONE;
        shadow_text(r, 182, g->phase == PH_CHOOSE && !g->cursor ? "ESPINGARDA" : it ? NAMES[it] : "VAZIO", 0xffffff, 1);
        if (it && g->timer > 0.7f) shadow_text(r, 191, DESCS[it], 0x909090, 1);
    } else if (g->phase == PH_AIM) {
        shadow_text(r, 172, g->aim_target == DEALER ? "> NO ADVERSARIO <" : "NO ADVERSARIO", g->aim_target == DEALER ? 0xffffff : 0x606060, 1);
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
