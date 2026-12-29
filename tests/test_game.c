/* Testes de logica: casos, progressao, mapa e vidas. Compilar sem X11. */
#include <stdio.h>
#include <string.h>
#include "engine/engine.h"

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { printf("FALHOU: %s\n", msg); fails++; } } while (0)

static int node_index(const char *name)
{
    for (int i = 0; i < NODE_COUNT; i++) if (strcmp(game_node_name(i), name) == 0) return i;
    return -1;
}

static void test_cases_have_good_path(void)
{
    game_init();
    for (int i = 0; i < MAX_CASES; i++) {
        const CaseDef *d = G.cases[i].def;
        CHECK(d->nstages >= 1 && d->nstages <= MAX_STAGES, "numero de etapas valido");
        CHECK(node_index(d->at) >= 0, "local do caso existe no mapa");
        for (int s = 0; s < d->nstages; s++) {
            const Stage *st = &d->st[s];
            CHECK(st->nopts >= 2 && st->nopts <= MAX_OPTS, "cada etapa tem 2 a 3 opcoes");
            int good = 0;
            for (int o = 0; o < st->nopts; o++) good += st->good[o];
            CHECK(good >= 1, "cada etapa tem pelo menos uma opcao boa");
            CHECK(st->secs > 0, "etapa tem tempo");
        }
    }
}

static void test_map_connected(void)
{
    /* busca em largura nos nos do mapa (vizinhos = ruas adjacentes) */
    int seen[NODE_COUNT] = {0}, queue[NODE_COUNT], head = 0, tail = 0;
    queue[tail++] = CABIN_NODE; seen[CABIN_NODE] = 1;
    while (head < tail) {
        int cur = queue[head++];
        for (int n = 0; n < NODE_COUNT; n++) {
            if (seen[n]) continue;
            int cost = game_travel_cost(cur, n);
            if (cost == 2) { seen[n] = 1; queue[tail++] = n; }
        }
    }
    CHECK(tail == NODE_COUNT, "todos os locais estao conectados a cabine");
}

static void test_full_case_flow(void)
{
    game_init();
    G.min = 22 * 60 + 11;               /* chamada da Rua Amora */
    game_frame(0.01f);
    CHECK(G.cases[0].state == CS_RINGING, "primeiro caso toca");
    game_debug_setup("radio");          /* abre o radio com etapa pronta */
    game_key(K_1, true);                /* opcao 1 (boa) */
    game_key(K_E, true);                /* confirma a resposta */
    CHECK(G.dlg_phase == 2, "resposta mostra o resultado");
    game_key(K_E, true);                /* continua */
    CHECK(G.cases[0].state == CS_ACTIVE, "resposta boa inicia a etapa 2 (sem viagem)");
    CHECK(G.cases[0].si == 1, "etapa 2 selecionada");
}

static void test_bad_answer_costs_life(void)
{
    game_init();
    G.min = 22 * 60 + 11;
    game_frame(0.01f);
    game_debug_setup("radio");
    game_key(K_2, true);                /* opcao 2 (ruim) */
    game_key(K_E, true);
    CHECK(G.lives == 2, "resposta ruim tira uma vida");
    CHECK(G.cases[0].state == CS_DONE, "resposta ruim na ligacao encerra o caso");
}

static void test_radio_in_dpad_during_call(void)
{
    game_init();
    G.scene = SC_CABIN;
    G.min = 22 * 60 + 11;
    game_frame(0.01f);                  /* chamada tocando */
    int achou = 0;
    for (int i = 0; i < OB_COUNT + 1; i++) {
        game_key(K_RIGHT, true);
        if (game_target() == OB_RADIO) achou = 1;
    }
    CHECK(achou, "com ligacao tocando, o D-pad alcanca o radio");
}

static void test_game_over_when_no_lives(void)
{
    game_init();
    G.lives = 0;
    game_frame(0.01f);
    CHECK(G.over, "sem vidas termina o jogo");
}

static void test_travel_cost(void)
{
    CHECK(game_travel_cost(CABIN_NODE, CABIN_NODE) >= 1, "custo minimo 1 min");
    CHECK(game_travel_cost(CABIN_NODE, node_index("Av. Central")) == 6, "cabine ate Av. Central = 3 quadras = 6 min");
}

static void test_item_selection_cycles(void)
{
    game_init();
    G.scene = SC_CABIN;
    CHECK(game_target() == -1, "no inicio nenhum item esta escolhido (sem A na tela)");
    game_key(K_RIGHT, true);
    CHECK(game_target() == OB_RADIO, "primeira seta escolhe o radio (sempre ativo)");
    game_key(K_RIGHT, true);
    CHECK(game_target() == OB_NOTEBOOK, "seta direita seleciona o caderno");
    game_key(K_RIGHT, true);
    CHECK(game_target() == OB_MAP, "seta direita seleciona o mapa");
    game_key(K_LEFT, true);
    CHECK(game_target() == OB_NOTEBOOK, "seta esquerda volta ao caderno");
}

static void test_mouse_selects_item(void)
{
    int x, y, w, h;
    game_init();
    G.scene = SC_CABIN;
    game_item_rect(OB_MAP, &x, &y, &w, &h);
    game_mouse(x + w / 2, y + h / 2);
    CHECK(game_target() == OB_MAP, "mouse sobre o mapa seleciona o mapa");
}

static void test_switch_toggles_light(void)
{
    game_init();
    G.scene = SC_CABIN;
    CHECK(!G.luz_apagada, "a cabine começa com a luz acesa");
    G.target = OB_SWITCH;
    game_key(K_E, true);
    CHECK(G.luz_apagada, "E no interruptor apaga a luz");
    game_key(K_E, true);
    CHECK(!G.luz_apagada, "E de novo no interruptor acende a luz");
}

static void test_como_opens_help(void)
{
    game_init();
    G.scene = SC_CABIN;
    G.target = OB_COMO;
    game_key(K_E, true);
    CHECK(G.scene == SC_LETTER, "E em Como abre a tela de ajuda");
    CHECK(G.read_text != NULL && strlen(G.read_text) > 0, "a ajuda tem texto");
    game_key(K_E, true);
    CHECK(G.scene == SC_CABIN, "E fecha a ajuda e volta a cabine");
}

static void test_item_rects_inside_scene(void)
{
    for (int i = 0; i < OB_COUNT; i++) {
        int x, y, w, h;
        game_item_rect(i, &x, &y, &w, &h);
        CHECK(x >= 0 && y >= 0 && x + w <= 960 && y + h <= 540, "area de clique dentro da cena 960x540");
    }
}

static void test_mouse_selects_switch(void)
{
    int x, y, w, h;
    game_init();
    G.scene = SC_CABIN;
    game_item_rect(OB_SWITCH, &x, &y, &w, &h);
    game_mouse(x + w / 2, y + h / 2);
    CHECK(game_target() == OB_SWITCH, "mouse sobre o interruptor seleciona o interruptor");
}

int main(void)
{
    test_cases_have_good_path();
    test_switch_toggles_light();
    test_como_opens_help();
    test_item_rects_inside_scene();
    test_mouse_selects_switch();
    test_radio_in_dpad_during_call();
    test_map_connected();
    test_full_case_flow();
    test_bad_answer_costs_life();
    test_game_over_when_no_lives();
    test_travel_cost();
    test_item_selection_cycles();
    test_mouse_selects_item();
    if (fails) { printf("Testes de logica: %d falha(s)\n", fails); return 1; }
    printf("Testes de logica: PASS\n");
    return 0;
}
