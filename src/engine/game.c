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
        { "A viatura parte da Av. Central. Pelo mapa, a Rua Amora tem uma só entrada, e a praça fica ao lado da casa.",
          "Qual caminho a viatura deve tomar?", 12, 3,
          {"Subir pela Praça Sul e entrar pela rua de trás, onde fica a porta dos fundos", "Seguir pela Av. Central e parar na frente da casa, sem contornar", "Esperar na Rua das Flores até a polícia chegar"},
          {1, 0, 0} },
        { "A equipe chega aos fundos. A fechadura cede pouco, e o mapa mostra a Rua Amora sem outra saída.",
          "Como a equipe deve agir na saída?", 10, 2,
          {"Recuar pela Praça Sul e avisar a central pelo rádio antes de sair", "Sair pela Av. Central sem avisar ninguém para ganhar tempo"},
          {1, 0} } } },
    { "Rua Lima", 40, 3, {
        { "Garoto ao telefone: \"Acordei no porta-malas de um carro. Ouço duas vozes lá fora.\"",
          "Qual é a primeira orientação?", 16, 3,
          {"Peça para ele ficar quieto e sentir a trava", "Peça para gritar para chamar atenção", "Peça para bater devagar no fundo"},
          {1, 0, 1} },
        { "O carro foi visto saindo pela Rua Lima em direção à Av. Central. O mapa mostra que as duas ruas se encontram na esquina.",
          "Qual rota a viatura deve tomar para alcançar o carro?", 12, 2,
          {"Descer a Rua Lima até a Av. Central e interceptar o carro na esquina", "Seguir pela Estação e contornar a Ponte Velha pela outra margem"},
          {1, 0} },
        { "A viatura chega à Av. Central. O carro entra na Ponte Velha, que tem uma pista estreita.",
          "Qual decisão final?", 10, 2,
          {"Fechar a ponte pela Rua Lima e cercar o carro antes da saída", "Entrar na ponte atrás do carro sem aguardar apoio"},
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
          {1, 0} } } },
    { "Ponte Velha", 170, 2, {
        { "Motorista: \"A água subiu até a janela. Estou preso perto da ponte velha e o carro está afundando.\"",
          "Para onde você manda o resgate?", 14, 3,
          {"Pela Rua Lima, subindo até a Av. Central", "Direto pela ponte, que parece mais curta", "Pela Rua das Flores, do outro lado da praça"},
          {1, 0, 0} },
        { "A equipe chega à Av. Central. Um caminhão tombado bloqueia a esquina. Pelo mapa, há duas rotas até a ponte.",
          "Qual desvio a equipe deve tomar?", 12, 2,
          {"Descer até o Mercado e entrar na Ponte Velha pelo lado de dentro", "Atravessar a praça pela frente do caminhão, sem contornar"},
          {1, 0} } } },
    { "Rua das Flores", 190, 2, {
        { "Idoso: \"Caí na escada e não consigo levantar. Sinto cheiro forte de gás vindo do porão.\"",
          "Qual é a primeira ordem?", 14, 3,
          {"Sair de casa, ficar na rua e não acender nada", "Acender a lanterna para enxergar o porão", "Voltar ao porão para fechar o registro"},
          {1, 0, 0} },
        { "Os bombeiros pedem a rota. A Praça Sul está bloqueada por obras, e o Hospital fica logo ao lado da Rua das Flores.",
          "Qual rota você passa?", 12, 2,
          {"Pela Rua das Flores até o Hospital, em linha reta, sem passar pela Praça Sul", "Pela Praça Sul, que é o caminho habitual, e depois o Hospital"},
          {1, 0} } } },
    { "Av. Central", 210, 2, {
        { "Taxista: \"Um homem me segue desde a Av. Central. Ele parou atrás de mim no semáforo.\"",
          "Para onde você orienta o motorista?", 14, 3,
          {"Seguir até o Mercado, onde há gente na rua", "Virar na Rua Amora, que está deserta", "Parar no meio da rua e apagar os faróis"},
          {1, 0, 0} },
        { "Ele chega ao Mercado. Pelo mapa, a Ponte Velha fica a uma quadra dali, e a Rua Lima é o caminho mais longo.",
          "O que você orienta agora?", 12, 3,
          {"Entrar na loja aberta, no Mercado, e pedir ajuda ao caixa até a patrulha chegar", "Seguir sozinho pela Ponte Velha, sem avisar a central", "Atravessar para a Rua Lima e voltar pela Av. Central"},
          {1, 0, 0} } } },
    { "Rua Lima", 240, 2, {
        { "Vizinha: \"Ouvi um grito na Rua Lima. Uma porta bateu e um carro saiu sem luz.\"",
          "Qual é a primeira orientação?", 14, 3,
          {"Peça para anotar a placa e ficar dentro de casa", "Saia para ver de perto", "Diga que a polícia já está chegando"},
          {1, 0, 0} },
        { "Ela anotou a placa. O carro seguiu pela Av. Central em direção ao Hospital, e o mapa mostra duas saídas.",
          "Como você avisa o hospital?", 12, 3,
          {"Ligar para a recepção e pedir que liberem a entrada de ambulância pela Rua das Flores", "Esperar até amanhã para não alarmar ninguém", "Mandar a viatura pela Rua Lima, que está vazia, e chegar pelas costas"},
          {1, 0, 0} } } },
    { "Hospital", 270, 2, {
        { "Enfermeira: \"Uma ambulância saiu do pátio sem motorista. Alguém disse que ela subiu pelo Mercado.\"",
          "Qual bloqueio você orienta?", 14, 3,
          {"Fechar a saída do Mercado e pedir patrulha na Praça Sul", "Deixar o portão aberto para receber a ambulância", "Chamar o motorista pelo rádio e esperar"},
          {1, 0, 0} },
        { "A ambulância aparece na Rua das Flores, a uma quadra do Hospital, com o motor ligado e sem ninguém dentro.",
          "Como você orienta a equipe?", 12, 3,
          {"Enviar a equipe pela Rua das Flores para parar o veículo antes do Hospital", "Esperar que ela chegue sozinha ao Hospital, pela Estação", "Mandar a equipe pelo Mercado e esperar o veículo passar"},
          {1, 0, 0} } } },
    { "Praça Sul", 300, 2, {
        { "Criança: \"Estou sozinha na praça. O homem da bicicleta foi embora pela Rua Amora.\"",
          "Qual é a primeira orientação?", 14, 3,
          {"Peça que vá até a Rua das Flores e fique perto de um adulto", "Peça para seguir o homem pela Rua Amora", "Peça para ficar parada onde está"},
          {1, 0, 0} },
        { "Ela foi para a Rua das Flores. Os bombeiros pedem a rota mais livre até ela, pelo mapa.",
          "Qual rota você passa?", 12, 3,
          {"Pela Praça Sul até a Rua das Flores, onde ela já está, sem passar pela Rua Amora", "Pela Rua Amora, onde está o homem, para cercar a rua", "Pela Av. Central e depois descer até o Hospital, longe da criança"},
          {1, 0, 0} } } }
};

/* Texto da tela "Como" (ao lado do post-it da parede). */
static const char *COMO_TEXT =
    "Você é o único operador da central de Serra Alta, das 22h às 6h. "
    "Quem liga pelo rádio está em perigo: ouça, pergunte e oriente. "
    "Escolha as opções com as setas e confirme com E; a resposta tem tempo, e a demora custa vidas. "
    "Use o M para ver o mapa das ruas. O interruptor, em cima do rádio, apaga e acende a luz da cabine. "
    "Nada sai da cabine: a sua ajuda é só pelo rádio. E ou Esc fecha esta tela.";

/* Itens na cena 2D (coordenadas da tela 960x540).
   Posicoes medidas sobre a cabine clara (assets/cabine.ppm), que e a cena padrao.
   Ordem = ordem das setas. Interruptor e Como sao pontos de clique sem sprite. */
static const int ITEM_X[OB_COUNT] = {227, 391, 436, 290, 515, 170, 690};
static const int ITEM_Y[OB_COUNT] = {247, 411, 156, 203, 257, 418, 458};
static const int ITEM_W[OB_COUNT] = {202, 167, 136,  40,  36,  84,  76};
static const int ITEM_H[OB_COUNT] = {161,  64, 100,  38,  42,  56,  54};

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

/* Variacao visual das posicoes no mapa (so desenho; as rotas continuam na grade). */
static const int NODE_JX[NODE_COUNT] = {-14, 10, 16, -8, 6, -18, 12, -6, 14, 0};
static const int NODE_JY[NODE_COUNT] = {10, 12, 8, 14, -10, 12, -6, 10, -12, 0};

void game_node_xy(int i, int *x, int *y)
{
    *x = 200 + NODE_C[i] * 200 + NODE_JX[i];
    *y = 90 + NODE_R[i] * 108 + NODE_JY[i];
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
    G.timer_on = s->secs > 0;   /* escolhas rapidas tem tempo; as outras nao */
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
    /* entrada: sequencia de quadros em 200 ms; a cena vira SC_MAP ao terminar */
    G.map_origem = G.scene;
    G.trans_t = 0.0f;
    G.trans_dir = 1;
}

static void close_map(void)
{
    /* saida: mesma sequencia ao contrario, em 200 ms */
    G.trans_t = 0.0f;
    G.trans_dir = -1;
}

static void map_key(Key k)
{
    /* o mapa so guia a pessoa por fala: sem viagens. B (Esc) sai. */
    if (k == K_M || k == K_ESC) close_map();
}

/* Menu: 0 NOVO JOGO, 1 CONTINUAR (sem progresso salvo: desativado), 2 COMO JOGAR, 3 SAIR. */
static void menu_key(Key k)
{
    if (k == K_UP || k == K_W) { do G.menu_sel = (G.menu_sel + 3) % 4; while (G.menu_sel == 1); }
    if (k == K_DOWN || k == K_S) { do G.menu_sel = (G.menu_sel + 1) % 4; while (G.menu_sel == 1); }
    if (k == K_E || k == K_ENTER) {
        if (G.menu_sel == 3) { G.quit = true; return; }
        if (G.menu_sel == 2) {
            G.read_text = COMO_TEXT;
            G.letter_back = SC_MENU;
            G.scene = SC_LETTER;
            return;
        }
        game_init();
        G.scene = SC_CABIN;
    }
}

static void interact(void)
{
    int t = game_target();
    if (t < 0) {
        if (game_pending_case() >= 0) { open_radio(); return; }
        say("Nada para mexer agora.", 1.5f);
        return;
    }
    if (t == OB_RADIO) { open_radio(); return; }
    if (t == OB_NOTEBOOK) { G.read_text = CARTILHA; G.scene = SC_LETTER; return; }
    if (t == OB_MAP) { open_map(); return; }
    if (t == OB_SWITCH) {
        G.luz_apagada = !G.luz_apagada;
        G.adapt_t0 = G.t;   /* olhos se adaptando: clarao que cai rapido */
        say(G.luz_apagada ? "Você apagou a luz da cabine." : "Você acendeu a luz da cabine.", 2);
        return;
    }
    if (t == OB_COMO) { G.read_text = COMO_TEXT; G.scene = SC_LETTER; return; }
    int li = t - OB_LETTER0;
    G.letter_got[li] = true;
    G.read_text = LETTER_TEXT[li];
    G.scene = SC_LETTER;
}

void game_init(void)
{
    memset(&G, 0, sizeof G);
    G.scene = SC_MENU;
    G.adapt_t0 = -100.0f;     /* sem clarao de adaptacao no inicio */
    G.trans_t = -1.0f;        /* sem transicao (0 seria transicao ativa) */
    G.trans_dir = 1;
    G.flick_idx = -1;
    G.menu_t = 3.0f;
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

static uint32_t rng_estado = 88172645u;

static float rnd_entre(float a, float b)
{
    rng_estado ^= rng_estado << 13;
    rng_estado ^= rng_estado >> 17;
    rng_estado ^= rng_estado << 5;
    return a + (b - a) * ((float)(rng_estado & 0xFFFF) / 65535.0f);
}

/* Menu: de tempos em tempos, pulsos curtos no escuro (5 etapas: escuro, claro, escuro, claro, escuro). */
static void menu_update(float dt)
{
    static const float DUR[5] = {0.09f, 0.06f, 0.05f, 0.10f, 0.12f};
    if (G.flick_idx >= 0) {
        G.flick_t += dt;
        if (G.flick_t >= DUR[G.flick_idx]) {
            G.flick_t = 0.0f;
            G.flick_idx++;
            if (G.flick_idx >= 5) {
                G.flick_idx = -1;
                G.menu_t = rnd_entre(4.0f, 8.0f);
            }
        }
    } else {
        G.menu_t -= dt;
        if (G.menu_t <= 0.0f) { G.flick_idx = 0; G.flick_t = 0.0f; }
    }
}

bool game_wants_quit(void)
{
    return G.quit;
}

void game_frame(float dt)
{
    G.t += dt;
    G.msg_t -= dt;
    if (G.trans_t >= 0.0f) {
        G.trans_t += dt;
        if (G.trans_t >= 0.2f) {
            G.trans_t = -1.0f;
            G.scene = G.trans_dir > 0 ? SC_MAP : G.map_origem;
        }
        return;
    }
    if (G.scene == SC_MENU) menu_update(dt);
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
            if (G.timer_on) {
                G.timer -= dt;
                if (G.timer <= 0) timeout_answer();
            }
        }
    }
    if (G.scene == SC_CABIN) G.min += dt * 0.25f;
}

void game_key(Key k, bool down)
{
    G.held[k] = down;
    if (!down) return;
    if (G.over) { if (k == K_ENTER || k == K_E) game_init(); return; }
    if (G.trans_t >= 0.0f) return;   /* sem entrada durante a transicao */
    switch (G.scene) {
    case SC_MENU:  menu_key(k); break;
    case SC_CABIN:
        if (k == K_LEFT || k == K_UP) select_step(-1);
        else if (k == K_RIGHT || k == K_DOWN) select_step(1);
        else if (k == K_M) open_map();
        else if (k == K_E || k == K_ENTER) interact();
        break;
    case SC_RADIO: radio_key(k); break;
    case SC_MAP:   map_key(k); break;
    case SC_LETTER:
        if (k == K_E || k == K_ENTER || k == K_ESC) { G.scene = G.letter_back; G.letter_back = SC_CABIN; }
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
            int oy = RADIO_OPT_Y + i * RADIO_OPT_STEP;
            int ox = RADIO_OPT_X, ow = RADIO_OPT_W;
            if (x >= ox && x <= ox + ow && y >= oy && y <= oy + RADIO_OPT_H) { G.sel = i; answer(i); return; }
        }
    }
    if (G.scene == SC_MAP) {
        for (int i = 0; i < NODE_COUNT; i++) {
            int nx, ny;
            game_node_xy(i, &nx, &ny);
            if (abs(x - nx) <= 44 && abs(y - ny) <= 18) { return; }
        }
    }
}

void game_debug_setup(const char *preset)
{
    if (strcmp(preset, "menu") == 0) { G.scene = SC_MENU; return; }
    G.scene = SC_CABIN;
    if (strcmp(preset, "radio") == 0) {
        G.min = 22 * 60 + 11;
        G.cases[0].state = CS_RINGING;
        open_radio();
        G.dlg_phase = 1;
        G.typed = 9999;
        G.timer = G.cases[0].def->st[0].secs;
    } else if (strcmp(preset, "map") == 0) {
        G.scene = SC_MAP;
    } else if (strcmp(preset, "letter") == 0) {
        G.read_text = CARTILHA;
        G.scene = SC_LETTER;
    } else if (strcmp(preset, "select_map") == 0) {
        G.target = OB_MAP;
    } else if (strcmp(preset, "select_radio") == 0) {
        G.target = OB_RADIO;
    } else if (strcmp(preset, "select_notebook") == 0) {
        G.target = OB_NOTEBOOK;
    } else if (strcmp(preset, "select_switch") == 0) {
        G.target = OB_SWITCH;
    } else if (strcmp(preset, "select_como") == 0) {
        G.target = OB_COMO;
    } else if (strcmp(preset, "escuro") == 0) {
        G.luz_apagada = true;
    } else if (strcmp(preset, "map_escuro") == 0) {
        G.luz_apagada = true;
        G.scene = SC_MAP;
    } else if (strcmp(preset, "select_carta0") == 0) {
        G.min = 22 * 60 + 30;          /* carta 0 ja chegou */
        G.target = OB_LETTER0;
    } else if (strcmp(preset, "select_carta1") == 0) {
        G.min = 23 * 60 + 10;          /* carta 1 ja chegou */
        G.target = OB_LETTER1;
    }
}
