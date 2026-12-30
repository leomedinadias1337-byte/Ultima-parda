/* Testes de logica: casos, progressao, mapa e vidas. Compilar sem X11. */
#include <stdio.h>
#include <string.h>
#include "engine/engine.h"
#include "engine/audio.h"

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
    int total_stages = 0;
    CHECK(MAX_CASES == 11, "campanha tem 11 ocorrencias incluindo a chamada final");
    for (int i = 0; i < MAX_CASES; i++) {
        const CaseDef *d = G.cases[i].def;
        CHECK(d != NULL, "caso possui definicao");
        if (!d) continue;
        CHECK(d->nstages >= 3 && d->nstages <= 4, "cada caso tem 3 ou 4 etapas");
        CHECK(d->st[0].secs > 0, "primeira decisao de cada caso tem tempo");
        CHECK(d->at && d->at[0], "cada chamada tem identificacao");
        for (int si = 0; si < d->nstages; si++) {
            const Stage *st = &d->st[si];
            int correct = 0, consult = 0;
            total_stages++;
            CHECK(st->nopts == 3, "cada etapa oferece duas decisoes e consulta a Cris");
            for (int o = 0; o < st->nopts; o++) {
                if (st->good[o] == 1) correct++;
                if (st->good[o] == -1) consult++;
                CHECK(st->opt[o] && st->reaction[o], "toda opcao possui texto e reacao propria");
            }
            CHECK(correct == 1, "cada etapa tem exatamente uma decisao correta");
            CHECK(consult == 1, "cada etapa permite consultar Cris uma vez");
            CHECK(st->consult && st->consult[0], "Cris possui resposta de consulta em cada etapa");
        }
    }
    CHECK(total_stages >= 30, "campanha possui volume de etapas suficiente");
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
    G.gap_t = 0.0f;                     /* primeira ligacao (Rua Amora) toca ja */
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
        game_key(K_DOWN, true);
        if (game_target() == OB_RADIO) achou = 1;
    }
    CHECK(achou, "com ligacao tocando, o setas alcancam o radio");
}

static void test_consult_cris_once_per_stage(void)
{
    game_init();
    game_debug_setup("radio");
    const Stage *st = &G.cases[0].def->st[0];
    CHECK(game_opt_count(st) == 3, "consulta Cris aparece antes de ser usada");
    game_key(K_3, true);
    game_key(K_E, true);
    CHECK(G.consult_used && G.consulting, "terceira alternativa consulta Cris sem decidir o caso");
    CHECK(G.cases[0].si == 0 && G.lives == 3, "consulta nao avanca etapa nem tira vida");
    CHECK(G.dlg_phase == 2, "consulta apresenta resposta da Cris");
    game_key(K_E, true);
    CHECK(!G.consulting && G.dlg_phase == 1, "jogador retorna as alternativas depois da consulta");
    CHECK(game_opt_count(st) == 2, "consulta nao pode ser repetida na mesma etapa");
    game_key(K_E, true);
    CHECK(G.dlg_phase == 2 && G.cases[0].si == 0, "decisao definitiva so ocorre depois da consulta");
}

static void test_interlude_blocks_next_call(void)
{
    game_init();
    game_debug_setup("radio");
    for (int si = 0; si < G.cases[0].def->nstages; si++) {
        G.dlg_phase = 1;
        G.sel = 0;
        game_key(K_E, true);
        CHECK(G.dlg_phase == 2, "decisao mostra reacao especifica");
        game_key(K_E, true);
    }
    CHECK(G.interlude_active, "conversa entre Mara e Cris inicia ao concluir um caso");
    CHECK(G.cases[1].state == CS_WAIT, "proximo caso nao comeca durante interludio");
    CHECK(game_thought() != NULL, "texto do interludio aparece na faixa inferior");
    for (int i = 0; i < 10; i++) game_frame(8.1f);
    CHECK(!G.interlude_active && G.gap_t > 0.0f, "interludio dura dez falas e so depois libera a proxima chamada");
    CHECK(G.cases[1].state == CS_WAIT, "segunda chamada continua aguardando a pausa");
}

static void simulate_campaign_to_ending(int score_before_final, int lives_before_final)
{
    game_init();
    G.scene = SC_CABIN;
    G.gap_t = 0.0f;
    game_frame(0.1f);
    for (int ci = 0; ci < MAX_CASES; ci++) {
        if (ci > 0) {
            game_frame(3.1f);
            game_frame(0.1f);
        }
        if (game_pending_case() != ci) return;
        G.target = OB_RADIO;
        game_key(K_E, true);
        if (G.dlg_case != ci) return;
        if (ci == MAX_CASES - 1) {
            G.story_score = score_before_final;
            G.lives = lives_before_final;
        }
        for (int si = 0; si < G.cases[ci].def->nstages; si++) {
            G.dlg_phase = 1;
            G.sel = 0; /* primeira alternativa é a orientação correta nesta campanha */
            game_key(K_E, true);
            if (G.dlg_phase != 2) return;
            game_key(K_E, true);
        }
        if (!G.interlude_active) return;
        for (int line = 0; line < 10; line++) game_frame(8.1f);
    }
}

static void test_three_campaign_endings(void)
{
    simulate_campaign_to_ending(30, 3);
    CHECK(G.over && strcmp(G.over_title, "VERDADE RESTAURADA") == 0,
          "campanha com bom historico termina com verdade restaurada");
    simulate_campaign_to_ending(8, 2);
    CHECK(G.over && strcmp(G.over_title, "VERDADE INCOMPLETA") == 0,
          "campanha intermediaria termina com verdade incompleta");
    simulate_campaign_to_ending(1, 1);
    CHECK(G.over && strcmp(G.over_title, "SINAL PERDIDO") == 0,
          "campanha com poucas provas termina em sinal perdido");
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
    game_key(K_DOWN, true);
    CHECK(game_target() == OB_RADIO, "primeira seta escolhe o radio (sempre ativo)");
    game_key(K_DOWN, true);
    CHECK(game_target() == OB_NOTEBOOK, "seta para baixo seleciona o caderno");
    game_key(K_DOWN, true);
    CHECK(game_target() == OB_MAP, "seta para baixo seleciona o mapa");
    game_key(K_UP, true);
    CHECK(game_target() == OB_NOTEBOOK, "seta para cima volta ao caderno");
}

static void test_left_right_only_turn(void)
{
    game_init();
    G.scene = SC_CABIN;
    G.view = VIEW_FRENTE;
    G.pos = CABIN_NODE;
    int pos_antes = G.pos, min_antes = G.min;
    game_key(K_RIGHT, true);
    CHECK(G.view == VIEW_DIR, "seta direita gira para a direita");
    game_key(K_LEFT, true);
    game_key(K_LEFT, true);
    CHECK(G.view == VIEW_DIR - 2 || G.view == VIEW_ESQ, "seta esquerda gira para a esquerda");
    CHECK(G.pos == pos_antes && G.min == min_antes, "girar nao muda de local nem gasta tempo");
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

static void test_como_removed(void)
{
    game_init();
    G.scene = SC_CABIN;
    G.min = 22 * 60 + 30;
    G.target = OB_COMO;
    CHECK(game_target() < 0, "Como nao e mais um item escolhivel");
    for (int k = 0; k < OB_COUNT * 2; k++) {
        game_key(K_DOWN, true);
        CHECK(game_target() != OB_COMO, "D-pad nao para no Como");
    }
}

static void test_map_opens_instantly_in_dark(void)
{
    game_init();
    G.scene = SC_CABIN;
    G.luz_apagada = true;
    G.target = OB_MAP;
    game_key(K_E, true);
    CHECK(G.scene == SC_MAP, "mapa abre na hora (sem quadros de transicao)");
    CHECK(G.trans_t < 0.0f, "sem transicao de quadros");
    game_key(K_ESC, true);
    CHECK(G.scene == SC_CABIN, "Esc fecha o mapa e volta a cabine");
}

static void test_map_during_call(void)
{
    game_debug_setup("radio");
    CHECK(G.scene == SC_RADIO, "ligacao aberta no radio");
    game_key(K_M, true);
    CHECK(G.scene == SC_MAP, "M abre o mapa durante a ligacao");
    game_key(K_M, true);
    CHECK(G.scene == SC_RADIO, "M fecha o mapa e volta ao radio");
    CHECK(G.dlg_case >= 0, "a ligacao continua depois do mapa");
}

static void test_first_stage_wrong_ends_case(void)
{
    game_debug_setup("radio");
    G.dlg_phase = 1;
    game_key(K_2, true);            /* opcao 2 e errada na primeira etapa de Rua Amora */
    game_key(K_E, true);
    CHECK(G.dlg_phase == 2, "resposta registrada");
    game_key(K_E, true);
    CHECK(G.scene == SC_CABIN, "erro na primeira etapa encerra a ligacao e retorna a cabine");
    CHECK(G.cases[0].state == CS_DONE && G.solved == 0, "caso perdido nao conta como salvo");
    CHECK(G.interlude_active, "caso perdido tambem abre conversa entre Mara e Cris");
    CHECK(G.failed_cases == 1, "caso perdido entra no placar de falhas");
}

static void test_dpad_skips_radio_in_call(void)
{
    game_debug_setup("radio");
    G.target = -1;
    game_key(K_RIGHT, true);
    CHECK(game_target() >= 0 && game_target() != OB_RADIO, "D-pad na ligacao escolhe item da mesa, nao o radio");
}

static void test_text_lines(void)
{
    CHECK(text_lines("curto", 800, 1) == 1, "texto curto cabe em uma linha");
    CHECK(text_lines("uma frase bem comprida que nao cabe numa linha so de jeito nenhum porque e longa demais", 120, 1) > 1,
          "texto longo quebra em linhas");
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

static void test_noncritical_wrong_keeps_life(void)
{
    game_debug_setup("radio");
    /* etapa 2 do caso 0 nao e critica: erro piora a situacao, sem tirar vida */
    G.cases[0].si = 1; G.cases[0].state = CS_ACTIVE;
    G.dlg_phase = 1; G.typed = 9999; G.sel = 0; G.target = -1;
    int lives = G.lives;
    int ruim = -1;
    const Stage *s = &G.cases[0].def->st[1];
    for (int o = 0; o < s->nopts; o++) if (!s->good[o]) { ruim = o; break; }
    game_key((Key)(K_1 + ruim), true);
    game_key(K_E, true);
    CHECK(G.lives == lives, "erro em etapa nao critica nao tira vida");
}

static void test_turn_views(void)
{
    /* LB/RB na cabine so viram a cabeca para outra parte da mesma sala. Nao viajam. */
    game_init();
    G.scene = SC_CABIN;
    G.min = 22 * 60 + 30;
    int pos_antes = G.min;
    game_key(K_R, true);
    CHECK(G.view == VIEW_DIR, "RB na cabine vira para a direita");
    CHECK(G.min == pos_antes, "virar nao gasta tempo nem muda de sala");
    /* anel de giro: frente -> direita -> tras -> esquerda -> frente (RB); o LB inverte */
    game_init();
    G.scene = SC_RADIO;
    G.min = 22 * 60 + 30;
    CHECK(G.view == VIEW_FRENTE, "comeca na frente");
    game_key(K_R, true);
    CHECK(G.view == VIEW_DIR, "RB vai para a direita");
    game_key(K_R, true);
    CHECK(G.view == VIEW_TRAS, "RB da direita vai para tras");
    game_key(K_R, true);
    CHECK(G.view == VIEW_ESQ, "RB de tras vai para a esquerda");
    game_key(K_R, true);
    CHECK(G.view == VIEW_FRENTE, "RB da esquerda volta para a frente");
    game_key(K_Q, true);
    CHECK(G.view == VIEW_ESQ, "LB vai para a esquerda");
    game_key(K_Q, true);
    CHECK(G.view == VIEW_TRAS, "LB da esquerda vai para tras");
}

static void test_items_per_view(void)
{
    game_init();
    G.scene = SC_CABIN;
    G.min = 22 * 60 + 30;
    G.view = VIEW_ESQ;
    CHECK(!game_obj_visible(OB_RADIO), "radio nao aparece na esquerda");
    CHECK(game_obj_visible(OB_PERSIANA), "persiana aparece na esquerda");
    G.target = -1;
    game_key(K_DOWN, true);
    CHECK(game_target() >= OB_PERSIANA && game_target() <= OB_GARRAFA2, "D-pad escolhe item da esquerda");
    game_key(K_E, true);
    CHECK(G.scene == SC_LETTER && G.read_text != NULL, "E no item lateral mostra o texto");
    game_key(K_E, true);
    CHECK(G.scene == SC_CABIN, "E fecha o texto e volta a cabine");
    G.view = VIEW_FRENTE;
    CHECK(game_obj_visible(OB_RADIO) && !game_obj_visible(OB_PERSIANA), "frente mostra so os itens da frente");
}


static void test_rear_view_items_are_safe(void)
{
    game_init();
    G.scene = SC_CABIN;
    G.view = VIEW_TRAS;
    CHECK(game_obj_visible(OB_QUADRO), "quadro aparece na vista traseira");
    CHECK(game_obj_visible(OB_EXTINTOR), "extintor aparece na vista traseira");
    CHECK(game_obj_visible(OB_CADEIRA), "cadeira aparece na vista traseira");
    CHECK(game_obj_visible(OB_QUADROELET), "quadro eletrico aparece na vista traseira");
    G.target = OB_QUADRO;
    CHECK(game_target() == OB_QUADRO, "selecao do quadro traseiro e valida");
    G.target = OB_EXTINTOR;
    CHECK(game_target() == OB_EXTINTOR, "selecao do extintor traseiro e valida");
    G.target = OB_CADEIRA;
    CHECK(game_target() == OB_CADEIRA, "selecao da cadeira traseira e valida");
    G.target = OB_QUADROELET;
    CHECK(game_target() == OB_QUADROELET, "selecao do quadro eletrico traseiro e valida");
}

static void test_invalid_item_indices_are_rejected(void)
{
    int x = 0, y = 0, w = 0, h = 0;
    game_init();
    G.scene = SC_CABIN;
    G.view = VIEW_TRAS;
    CHECK(!game_obj_visible(-1), "item negativo nao e visivel");
    CHECK(!game_obj_visible(OB_COUNT), "item fora do vetor nao e visivel");
    CHECK(!game_item_rect(-1, &x, &y, &w, &h), "retangulo de item negativo e rejeitado");
    CHECK(!game_item_rect(OB_COUNT, &x, &y, &w, &h), "retangulo fora do vetor e rejeitado");
    G.target = OB_COUNT;
    CHECK(game_target() == -1, "alvo invalido nao chega ao renderizador");
}

static void test_view_rotation_recovers_invalid_state(void)
{
    game_init();
    G.scene = SC_CABIN;
    G.view = 99;
    game_turn(1);
    CHECK(G.view == VIEW_DIR, "estado de vista invalido e recuperado antes de girar");
    game_turn(-1);
    CHECK(G.view == VIEW_FRENTE, "retorno da direita para frente permanece estavel");
}

static int conta_sfx(int sfx)
{
    int n = 0, id;
    while ((id = game_sfx_next()) >= 0) if (id == sfx) n++;
    return n;
}

static void test_typing_clicks(void)
{
    game_init();
    G.scene = SC_CABIN; G.min = 22 * 60 + 30;
    game_frame(0.01f);
    while (game_sfx_next() >= 0) {}            /* esvazia a fila */
    game_debug_setup("radio");                 /* digitando a fala da ligacao */
    G.dlg_phase = 0; G.typed = 0;
    for (int i = 0; i < 30; i++) game_frame(1.0f / 60);   /* meio segundo: ~20 letras */
    int cliques = conta_sfx(SFX_CLIQUE);
    CHECK(cliques >= 5, "digitacao da fala gera cliques (a cada 3 letras)");
}

static void test_answer_sounds(void)
{
    game_debug_setup("radio");
    G.dlg_phase = 1; G.typed = 9999;
    while (game_sfx_next() >= 0) {}
    game_key(K_1, true); game_key(K_E, true);  /* opcao 1 e a correta na primeira etapa de Rua Amora */
    CHECK(conta_sfx(SFX_ACERTO) == 1, "resposta certa toca acerto");
    game_init();
    game_debug_setup("radio");
    G.dlg_phase = 1; G.typed = 9999;
    while (game_sfx_next() >= 0) {}
    game_key(K_2, true); game_key(K_E, true);  /* opcao 2 e errada */
    CHECK(conta_sfx(SFX_ERRO) == 1, "resposta errada toca erro");
}

int main(void)
{
    test_cases_have_good_path();
    test_switch_toggles_light();
    test_como_removed();
    test_map_opens_instantly_in_dark();
    test_map_during_call();
    test_first_stage_wrong_ends_case();
    test_dpad_skips_radio_in_call();
    test_text_lines();
    test_typing_clicks();
    test_answer_sounds();
    test_turn_views();
    test_noncritical_wrong_keeps_life();
    test_items_per_view();
    test_rear_view_items_are_safe();
    test_invalid_item_indices_are_rejected();
    test_view_rotation_recovers_invalid_state();
    test_item_rects_inside_scene();
    test_mouse_selects_switch();
    test_radio_in_dpad_during_call();
    test_map_connected();
    test_full_case_flow();
    test_consult_cris_once_per_stage();
    test_interlude_blocks_next_call();
    test_three_campaign_endings();
    test_bad_answer_costs_life();
    test_game_over_when_no_lives();
    test_travel_cost();
    test_item_selection_cycles();
    test_left_right_only_turn();
    test_mouse_selects_item();
    if (fails) { printf("Testes de logica: %d falha(s)\n", fails); return 1; }
    printf("Testes de logica: PASS\n");
    return 0;
}
