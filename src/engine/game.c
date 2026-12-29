/* Sinal Perdido: logica do jogo (sem desenho). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "engine/engine.h"

Game G;

static const char *NODE_NAME[NODE_COUNT] = {
    "Rua Amora", "Av. Central", "Rua Lima", "Praça Sul", "Mercado",
    "Ponte Velha", "Rua das Flores", "Hospital", "Estação", "Cabine"
};
static const int NODE_C[NODE_COUNT] = {0, 1, 2, 0, 1, 2, 0, 1, 2, 1};
static const int NODE_R[NODE_COUNT] = {0, 0, 0, 1, 1, 1, 2, 2, 2, 3};

static const char *CARTILHA =
    "CARTILHA DE EMERGÊNCIA\n\n"
    "1. Mantenha a pessoa na linha e peça que fale baixo.\n"
    "2. Pergunte onde ela está e o que vê ao redor.\n"
    "3. Não mande ninguém pular ou correr no escuro.\n"
    "4. Chame a polícia (190) quando houver ameaça direta.\n"
    "5. Oriente passos curtos e calmos. Quem gira forte quebra a chave.";

static const char *LETTER_TEXT[2] = {
    "\"Sabe o caminho da Rua Lima? Vire à direita na Av. Central e siga.\"",
    "\"O carro é cinza. A placa começa com J. Ele não vai esperar você.\""
};
static const int LETTER_WHEN[2] = {20, 65};

/* Casos: 1 etapa de ligacao + etapas no local (quando ha) */
static const CaseDef CASES[MAX_CASES] = {
    { "Rua Amora", 10, 3, {
        { "Dona Marta: \"Tem alguém forçando a fechadura do quarto. Meu filho está comigo e eu não consigo sair.\"",
          "O que você diz a ela?", 16, 3,
          {"Trancar o quarto e ficar longe da porta", "Pular pela janela do segundo andar", "Ligar 190 e manter a linha aberta"},
          {1, 0, 1} },
        { "Você chega à Rua Amora. A fechadura da porta dos fundos é velha. Você guia pelo rádio.",
          "Primeiro passo na fechadura?", 12, 3,
          {"Encaixar a chave e girar devagar", "Forçar com a mão toda", "Bater na porta para assustar"},
          {1, 0, 0} },
        { "Um pino está duro. Ela sente a resistência.",
          "Como você orienta?", 10, 2,
          {"Pressão leve e gire aos poucos", "Puxe a chave para trás"},
          {1, 0} } } },
    { "Rua Lima", 40, 3, {
        { "Garoto ao telefone: \"Acordei no porta-malas de um carro. Ouço duas vozes lá fora.\"",
          "Qual é a primeira orientação?", 16, 3,
          {"Peça para ele ficar quieto e sentir a trava", "Peça para gritar para chamar atenção", "Peça para bater devagar no fundo"},
          {1, 0, 1} },
        { "Você chega à Rua Lima. O painel traseiro é preso por parafusos e uma trava lateral.",
          "Qual parafuso soltar primeiro?", 12, 2,
          {"O de cima, do lado direito", "O de baixo, sem olhar"},
          {1, 0} },
        { "Ele avisa: o primeiro parafuso cedeu, mas a trava lateral ainda segura.",
          "Pedido final?", 10, 2,
          {"Puxe a trava lateral devagar para fora", "Empurre o painel com o ombro"},
          {1, 0} } } },
    { "Praça Sul", 70, 1, {
        { "Garota: \"Um homem me segue desde a estação. Ele parou do outro lado da rua.\"",
          "O que você orienta?", 14, 3,
          {"Entrar na farmácia mais próxima", "Voltar pela rua mais escura", "Ficar na praça, de frente para a rua"},
          {1, 0, 1} } } },
    { "Mercado", 100, 1, {
        { "Caixa: \"Tem fumaça na câmara fria e a porta de trás está trancada.\"",
          "Orientação?", 14, 3,
          {"Sair pela frente e chamar os bombeiros", "Descer até a câmara para ver", "Esperar sem sair do balcão"},
          {1, 0, 0} } } },
    { "Hospital", 130, 1, {
        { "Enfermeira: \"Um paciente sumiu do quarto e alguém anda pelo corredor do andar 2.\"",
          "O que você diz?", 14, 2,
          {"Chamar a segurança pelo ramal 22 e ficar na linha", "Ir sozinha procurar"},
          {1, 0} } } },
    { "Estação", 150, 1, {
        { "Rapaz: \"Perdi o trem e um homem me ofereceu carona no estacionamento.\"",
          "Orientação?", 14, 2,
          {"Ir ao guichê e pedir ajuda", "Aceitar a carona para não ficar sozinho"},
          {1, 0} } } }
};

/* Itens na cena 2D (coordenadas da tela 960x600; a cena fica em y=30..569).
   Posicoes copiadas da imagem de referencia da cabine. */
static const int ITEM_X[OB_COUNT] = {240, 386, 430, 170, 636};
static const int ITEM_Y[OB_COUNT] = {282, 440, 180, 440, 455};
static const int ITEM_W[OB_COUNT] = {180, 190, 170, 110, 90};
static const int ITEM_H[OB_COUNT] = {164, 72, 130, 77, 63};

bool game_item_rect(int i, int *x, int *y, int *w, int *h)
{
    *x = ITEM_X[i]; *y = ITEM_Y[i]; *w = ITEM_W[i]; *h = ITEM_H[i];
    return true;
}

static void say(const char *s, float secs)
{
    snprintf(G.msg, sizeof G.msg, "%s", s);
    G.msg_t = secs;
}

bool game_obj_visible(int i)
{
    if (i == OB_LETTER0) return G.min >= 22 * 60 + LETTER_WHEN[0] && !G.letter_got[0];
    if (i == OB_LETTER1) return G.min >= 22 * 60 + LETTER_WHEN[1] && !G.letter_got[1];
    return true;
}

/* Item sob a posicao (x,y) da tela, ou -1. */
static int item_at(int x, int y)
{
    for (int i = 0; i < OB_COUNT; i++) {
        if (!game_obj_visible(i)) continue;
        if (x >= ITEM_X[i] && x <= ITEM_X[i] + ITEM_W[i] && y >= ITEM_Y[i] && y <= ITEM_Y[i] + ITEM_H[i])
            return i;
    }
    return -1;
}

/* Item escolhido pelo jogador (setas ou mouse). -1 quando nada foi escolhido ainda. */
int game_target(void)
{
    if (G.target >= 0 && game_obj_visible(G.target)) return G.target;
    return -1;
}

/* Seta anda pela ordem dos itens visiveis. Sem escolha, a primeira seta cai no
   primeiro item (direita/baixo) ou no ultimo (esquerda/cima). */
static void select_step(int dir)
{
    int cur = game_target();
    int base = cur >= 0 ? cur : (dir > 0 ? -1 : OB_COUNT);
    for (int k = 1; k <= OB_COUNT; k++) {
        int n = ((base + dir * k) % OB_COUNT + OB_COUNT) % OB_COUNT;
        if (game_obj_visible(n)) { G.target = n; return; }
    }
}

void game_mouse(int x, int y)
{
    int hit = item_at(x, y);
    if (hit >= 0 && G.scene == SC_CABIN) G.target = hit;
}

void game_clock(char *buf, int n)
{
    int m = (int)G.min;
    snprintf(buf, n, "%02d:%02d", (m / 60) % 24, m % 60);
}

const char *game_node_name(int i)
{
    return NODE_NAME[i];
}

void game_node_xy(int i, int *x, int *y)
{
    *x = 200 + NODE_C[i] * 200;
    *y = 90 + NODE_R[i] * 108;
}

int game_travel_cost(int a, int b)
{
    int c = abs(NODE_C[a] - NODE_C[b]) + abs(NODE_R[a] - NODE_R[b]);
    return c * 2 > 1 ? c * 2 : 1;
}

void game_route(int to, char *buf, int n)
{
    int dc = NODE_C[to] - NODE_C[G.pos], dr = NODE_R[to] - NODE_R[G.pos];
    char part[3][64];
    int np = 0;
    if (dc > 0) snprintf(part[np++], 64, "%d quadra%s para a direita", dc, dc > 1 ? "s" : "");
    if (dc < 0) snprintf(part[np++], 64, "%d quadra%s para a esquerda", -dc, -dc > 1 ? "s" : "");
    if (dr > 0) snprintf(part[np++], 64, "%d quadra%s para baixo", dr, dr > 1 ? "s" : "");
    if (dr < 0) snprintf(part[np++], 64, "%d quadra%s para cima", -dr, -dr > 1 ? "s" : "");
    buf[0] = 0;
    if (np == 0) { snprintf(buf, n, "já está aqui"); return; }
    for (int i = 0; i < np; i++) {
        size_t used = strlen(buf);
        snprintf(buf + used, (size_t)n - used, "%s%s", i ? ", " : "", part[i]);
    }
}

int game_pending_case(void)
{
    for (int i = 0; i < MAX_CASES; i++)
        if (G.cases[i].state == CS_RINGING || G.cases[i].state == CS_ACTIVE) return i;
    return -1;
}

static void hurt(void)
{
    G.lives--;
    G.flash = 1.0f;
    G.shake = 0.6f;
}

static void start_stage(int ci)
{
    CaseRt *c = &G.cases[ci];
    const Stage *s = &c->def->st[c->si];
    c->state = c->si == 0 ? CS_RINGING : CS_ACTIVE;
    G.scene = SC_RADIO;
    G.dlg_case = ci;
    G.dlg_phase = 0;
    G.typed = 0;
    G.sel = 0;
    G.timer = s->secs;
    G.result[0] = 0;
}

static void open_radio(void)
{
    int ci = game_pending_case();
    G.scene = SC_RADIO;
    if (ci < 0) { G.dlg_case = -1; return; }
    start_stage(ci);
}

static void after_result(void)
{
    int ci = G.dlg_case;
    CaseRt *c = &G.cases[ci];
    c->si++;
    if (c->si == 1) {
        c->state = CS_TRAVEL;
        G.scene = SC_CABIN;
        G.dlg_case = -1;
        char msg[160];
        snprintf(msg, sizeof msg, "Vá até %s pelo mapa. A pessoa espera por você.", c->def->at);
        say(msg, 4);
        return;
    }
    if (c->si >= c->def->nstages) {
        c->state = CS_DONE;
        G.solved++;
        G.scene = SC_CABIN;
        G.dlg_case = -1;
        say("Pessoa segura.", 3);
        return;
    }
    start_stage(ci);
}

static void answer(int i)
{
    CaseRt *c = &G.cases[G.dlg_case];
    const Stage *s = &c->def->st[c->si];
    int ok = s->good[i];
    if (!ok) { hurt(); c->fails++; }
    if (c->si == 0) {
        if (ok) snprintf(G.result, sizeof G.result, "Boa escolha. Vá até %s pelo mapa.", c->def->at);
        else { c->state = CS_DONE; snprintf(G.result, sizeof G.result, "Escolha errada. Você perdeu uma vida. A pessoa não foi ajudada a tempo."); }
    } else {
        snprintf(G.result, sizeof G.result, ok ? "Boa escolha." : "Escolha errada. Você perdeu uma vida.");
    }
    G.dlg_phase = 2;
}

static void timeout_answer(void)
{
    CaseRt *c = &G.cases[G.dlg_case];
    hurt();
    c->fails++;
    snprintf(G.result, sizeof G.result, "O tempo acabou e ninguém respondeu. Você perdeu uma vida.");
    if (c->si == 0) { c->state = CS_DONE; }
    G.dlg_phase = 2;
}

static void radio_key(Key k)
{
    if (G.dlg_case < 0) {
        if (k == K_E || k == K_ENTER || k == K_ESC) G.scene = SC_CABIN;
        return;
    }
    const Stage *s = &G.cases[G.dlg_case].def->st[G.cases[G.dlg_case].si];
    if (G.dlg_phase == 0) {
        if (k == K_E || k == K_ENTER || k == K_ESC) G.typed = 99999.0f;
        return;
    }
    if (G.dlg_phase == 1) {
        int n = s->nopts;
        if (k == K_UP || k == K_W) G.sel = (G.sel + n - 1) % n;
        if (k == K_DOWN || k == K_S) G.sel = (G.sel + 1) % n;
        if (k == K_1 && n >= 1) G.sel = 0;
        if (k == K_2 && n >= 2) G.sel = 1;
        if (k == K_3 && n >= 3) G.sel = 2;
        if (k == K_E || k == K_ENTER) answer(G.sel);
        return;
    }
    if (G.dlg_phase == 2 && (k == K_E || k == K_ENTER)) after_result();
}

void game_travel(int to)
{
    G.scene = SC_CABIN;
    if (to == G.pos) return;
    int cost = game_travel_cost(G.pos, to);
    G.min += cost;
    G.pos = to;
    char msg[160];
    snprintf(msg, sizeof msg, "Você chegou a %s. (%d min)", NODE_NAME[to], cost);
    say(msg, 2.5f);
    for (int i = 0; i < MAX_CASES; i++) {
        CaseRt *c = &G.cases[i];
        if (c->state != CS_TRAVEL || strcmp(c->def->at, NODE_NAME[to]) != 0) continue;
        if (c->si >= c->def->nstages) {
            c->state = CS_DONE;
            G.solved++;
            say("Pessoa segura.", 3);
        } else {
            start_stage(i);
        }
        return;
    }
}

static void open_map(void)
{
    G.scene = SC_MAP;
    G.map_sel = G.pos;
    for (int i = 0; i < MAX_CASES; i++)
        if (G.cases[i].state == CS_TRAVEL) {
            for (int n = 0; n < NODE_COUNT; n++)
                if (strcmp(NODE_NAME[n], G.cases[i].def->at) == 0) G.map_sel = n;
            break;
        }
}

static void move_sel(int dc, int dr)
{
    int cur = G.map_sel;
    for (int i = 0; i < NODE_COUNT; i++)
        if (NODE_C[i] == NODE_C[cur] + dc && NODE_R[i] == NODE_R[cur] + dr) { G.map_sel = i; return; }
}

static void map_key(Key k)
{
    if (k == K_UP || k == K_W) move_sel(0, -1);
    if (k == K_DOWN || k == K_S) move_sel(0, 1);
    if (k == K_LEFT || k == K_A) move_sel(-1, 0);
    if (k == K_RIGHT || k == K_D) move_sel(1, 0);
    if (k == K_E || k == K_ENTER) game_travel(G.map_sel);
    if (k == K_M || k == K_ESC) G.scene = SC_CABIN;
}

static void interact(void)
{
    int t = game_target();
    if (t < 0) { say("Nada para mexer agora.", 1.5f); return; }
    if (t == OB_RADIO) { open_radio(); return; }
    if (t == OB_NOTEBOOK) { G.read_text = CARTILHA; G.scene = SC_LETTER; return; }
    if (t == OB_MAP) { open_map(); return; }
    int li = t - OB_LETTER0;
    G.letter_got[li] = true;
    G.read_text = LETTER_TEXT[li];
    G.scene = SC_LETTER;
}

void game_init(void)
{
    memset(&G, 0, sizeof G);
    G.scene = SC_CABIN;
    G.min = 22 * 60;
    G.lives = 3;
    G.pos = CABIN_NODE;
    G.map_sel = CABIN_NODE;
    G.dlg_case = -1;
    G.target = -1;
    for (int i = 0; i < MAX_CASES; i++) {
        G.cases[i].def = &CASES[i];
        G.cases[i].state = CS_WAIT;
    }
    say("O rádio está em silêncio. Aguarde a primeira ligação.", 3);
}

void game_frame(float dt)
{
    G.t += dt;
    G.msg_t -= dt;
    G.flash = fmaxf(0.0f, G.flash - dt * 1.5f);
    G.shake = fmaxf(0.0f, G.shake - dt);
    if (G.over) return;
    if (G.lives <= 0) {
        G.over = true; G.scene = SC_OVER;
        snprintf(G.over_title, sizeof G.over_title, "SINAL PERDIDO");
        snprintf(G.over_sub, sizeof G.over_sub, "Salvas: %d. Enter para tentar de novo.", G.solved);
        return;
    }
    if (G.min >= 30 * 60) {
        G.over = true; G.scene = SC_OVER;
        snprintf(G.over_title, sizeof G.over_title, "AMANHECEU");
        snprintf(G.over_sub, sizeof G.over_sub, "Salvas: %d de %d. Enter para jogar de novo.", G.solved, MAX_CASES);
        return;
    }
    for (int i = 0; i < MAX_CASES; i++) {
        CaseRt *c = &G.cases[i];
        if (c->state == CS_WAIT && G.min >= 22 * 60 + c->def->when) {
            c->state = CS_RINGING;
            say("Rádio: uma ligação chegou. Aperte E no rádio.", 3);
        }
    }
    if (G.scene == SC_RADIO && G.dlg_case >= 0) {
        const Stage *s = &G.cases[G.dlg_case].def->st[G.cases[G.dlg_case].si];
        if (G.dlg_phase == 0) {
            G.typed += dt * 40.0f;
            if (G.typed >= (float)strlen(s->text)) { G.dlg_phase = 1; G.typed = (float)strlen(s->text); }
        } else if (G.dlg_phase == 1) {
            G.timer -= dt;
            if (G.timer <= 0) timeout_answer();
        }
    }
    if (G.scene == SC_CABIN) G.min += dt * 0.25f;
}

void game_key(Key k, bool down)
{
    G.held[k] = down;
    if (!down) return;
    if (G.over) { if (k == K_ENTER || k == K_E) game_init(); return; }
    switch (G.scene) {
    case SC_CABIN:
        if (k == K_LEFT || k == K_UP) select_step(-1);
        else if (k == K_RIGHT || k == K_DOWN) select_step(1);
        else if (k == K_M) open_map();
        else if (k == K_E || k == K_ENTER) interact();
        break;
    case SC_RADIO: radio_key(k); break;
    case SC_MAP:   map_key(k); break;
    case SC_LETTER:
        if (k == K_E || k == K_ENTER || k == K_ESC) G.scene = SC_CABIN;
        break;
    default: break;
    }
}

/* Clique do mouse: escolhe opcoes no radio e destinos no mapa (coords 960x600). */
void game_click(int x, int y)
{
    if (G.over) { game_init(); return; }
    if (G.scene == SC_RADIO && G.dlg_case >= 0 && G.dlg_phase == 1) {
        const Stage *s = &G.cases[G.dlg_case].def->st[G.cases[G.dlg_case].si];
        for (int i = 0; i < s->nopts; i++) {
            int oy = 412 + i * 38;
            if (x >= 60 && x <= 900 && y >= oy && y <= oy + 32) { G.sel = i; answer(i); return; }
        }
    }
    if (G.scene == SC_MAP) {
        for (int i = 0; i < NODE_COUNT; i++) {
            int nx, ny;
            game_node_xy(i, &nx, &ny);
            if (abs(x - nx) <= 44 && abs(y - ny) <= 18) { G.map_sel = i; game_travel(i); return; }
        }
    }
}

void game_debug_setup(const char *preset)
{
    if (strcmp(preset, "radio") == 0) {
        G.min = 22 * 60 + 11;
        G.cases[0].state = CS_RINGING;
        open_radio();
        G.dlg_phase = 1;
        G.typed = 9999;
        G.timer = G.cases[0].def->st[0].secs;
    } else if (strcmp(preset, "map") == 0) {
        open_map();
    } else if (strcmp(preset, "letter") == 0) {
        G.read_text = CARTILHA;
        G.scene = SC_LETTER;
    } else if (strcmp(preset, "select_map") == 0) {
        G.target = OB_MAP;
    } else if (strcmp(preset, "select_radio") == 0) {
        G.target = OB_RADIO;
    } else if (strcmp(preset, "select_notebook") == 0) {
        G.target = OB_NOTEBOOK;
    }
}
