/* Testes do nucleo: renderizacao, colisao, estado da porta, progressao e finais. */
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "font.h"
#include "audio.h"
#include <math.h>
/* Posicoes de interacao usadas pelos testes (espelham game.c). */
#define TRADIO_X_SAFE() (TOWER_X - 0.6f)
#define TRADIO_Z_SAFE() (TOWER_Z - 0.4f)

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("FALHA: %s (linha %d)\n", msg, __LINE__); failures++; } } while (0)

static void test_font(void) {
    CHECK(font_width("AB") == 11, "largura de 2 glifos");
    CHECK(font_width("") == 0, "largura de texto vazio");
    uint32_t buf[16 * 16];
    memset(buf, 0, sizeof(buf));
    font_draw(buf, 16, 16, 0, 0, "I", 0xFFFFFF);
    CHECK(buf[0 * 16 + 2] == 0xFFFFFF, "glifo I desenha a coluna central");
    printf("Fonte: PASS\n");
}

static void test_render(void) {
    Renderer r;
    CHECK(render_init(&r, 64, 48) == 0, "init renderer");
    render_clear(&r, 0);
    Camera c;
    render_camera_set(&c, v3(0, 0, 0), 0.0f, 0.0f, 1.0f, 64);
    /* triangulo grande a frente, cor vermelha */
    render_tri(&r, &c, v3(-5, -5, 10), v3(5, -5, 10), v3(0, 5, 10), 0xFF0000);
    CHECK(r.color[24 * 64 + 32] != 0, "pixel central preenchido");
    /* triangulo mais proximo sobrescreve */
    render_tri(&r, &c, v3(-5, -5, 5), v3(5, -5, 5), v3(0, 5, 5), 0x00FF00);
    CHECK(r.color[24 * 64 + 32] == 0x00FF00, "z-buffer: mais proximo vence");
    /* triangulo mais distante nao sobrescreve */
    render_tri(&r, &c, v3(-5, -5, 20), v3(5, -5, 20), v3(0, 5, 20), 0x0000FF);
    CHECK(r.color[24 * 64 + 32] == 0x00FF00, "z-buffer: distante nao vence");
    /* atras da camera nao desenha nem falha */
    render_clear(&r, 0);
    render_tri(&r, &c, v3(-1, -1, -5), v3(1, -1, -5), v3(0, 1, -5), 0xFFFFFF);
    long any = 0;
    for (int i = 0; i < 64 * 48; i++) any += r.color[i] != 0;
    CHECK(any == 0, "triangulo atras da camera e descartado");
    /* cruza o plano proximo: recorte deve desenhar a parte visivel */
    render_clear(&r, 0);
    render_tri(&r, &c, v3(-2, -1, -0.6f), v3(2, -1, 3), v3(0, 1, 3), 0xABCDEF);
    any = 0;
    for (int i = 0; i < 64 * 48; i++) any += r.color[i] != 0;
    CHECK(any > 0, "recorte no plano proximo desenha a parte visivel");
    render_free(&r);
    printf("Renderizacao: PASS\n");
}

static void test_door_and_collision(void) {
    World w;
    world_init(&w, 99u);
    /* porta fechada bloqueia a passagem pela abertura sul */
    world_set_door(&w, 0);
    V3 p = v3(0.0f, 0.0f, 2.5f);
    world_collide(&w, &p, 0.0f, 0);
    CHECK(p.z < 2.5f - 0.05f || p.z > 2.5f + 0.05f || fabsf(p.z - 2.5f) > 0.01f, "porta fechada empurra o jogador");
    /* porta aberta libera a abertura sul (centro do vao) */
    world_set_door(&w, 1);
    CHECK(w.door_open == 1, "estado da porta: aberta");
    V3 q = v3(0.0f, 0.0f, 2.5f);
    world_collide(&w, &q, 0.0f, 0);
    CHECK(fabsf(q.x) < 0.01f && fabsf(q.z - 2.5f) < 0.01f, "porta aberta libera o vao");
    /* arvore empurra o jogador para fora do tronco */
    if (w.n_trees > 0) {
        V3 t = w.trees[0].p;
        V3 s = v3(t.x, 0.0f, t.z);
        world_collide(&w, &s, 0.0f, 1);
        float d = sqrtf((s.x - t.x) * (s.x - t.x) + (s.z - t.z) * (s.z - t.z));
        CHECK(d > 0.2f * w.trees[0].s, "arvore empurra o jogador");
    }
    /* teto da cabana nao bloqueia quem esta em cima da torre */
    V3 up = v3(TOWER_X, TOWER_ROOM_Y, TOWER_Z);
    world_collide(&w, &up, TOWER_ROOM_Y, 0);
    CHECK(fabsf(up.x - TOWER_X) < 0.01f && fabsf(up.z - TOWER_Z) < 0.01f, "centro da sala da torre livre");
    world_init(&w, 99u);  /* para evitar sobras */
    printf("Colisao e porta: PASS\n");
}

static void test_world_repeatable(void) {
    World a, b;
    world_init(&a, 5u);
    world_init(&b, 5u);
    CHECK(a.n_trees == b.n_trees && a.n_trees > 300, "mesma semente gera a mesma floresta");
    CHECK(a.trees[10].p.x == b.trees[10].p.x, "posicoes identicas");
    CHECK(a.n_trees <= TREE_MAX, "limite de arvores respeitado");
    printf("Mundo deterministico: PASS (arvores=%d)\n", a.n_trees);
}

/* Executa quadros ate que a transicao termine. */
static void settle(Game *g, int frames) {
    Input in = { 0, 0 };
    for (int i = 0; i < frames; i++) game_update(g, &in, 1.0f / 30.0f);
}

static void press(Game *g, unsigned bits) {
    Input in = { bits, bits };
    game_update(g, &in, 1.0f / 30.0f);
    Input none = { 0, 0 };
    game_update(g, &none, 1.0f / 30.0f);
}

static void test_progression(void) {
    Renderer r;
    render_init(&r, 320, 200);
    Game g;
    game_init(&g, &r, 20261224u);
    press(&g, IN_ENTER);
    CHECK(g.mode == GS_PLAY, "menu leva ao jogo");
    game_debug_settle(&g);

    /* 1. prancheta do caminhao */
    game_debug_pose(&g, 4.5f, 7.8f, 0.0f, 0.0f, 0);
    press(&g, IN_USE);
    CHECK(g.mode == GS_NOTE, "caminhao abre a prancheta");
    CHECK(game_has(&g, F_TRUCK_READ), "prancheta marcada como lida");
    press(&g, IN_ENTER);
    CHECK(g.mode == GS_PLAY, "fechar nota retorna ao jogo");

    /* 2. gerador liga a energia */
    game_debug_pose(&g, -2.6f, 4.4f, 0.0f, 0.0f, 0);
    press(&g, IN_USE);
    CHECK(game_has(&g, F_GENERATOR_ON), "gerador liga");

    /* 3. lamparina depende do gerador */
    game_debug_pose(&g, 2.9f, -0.2f, 0.0f, 0.0f, 0);
    press(&g, IN_USE);
    CHECK(game_has(&g, F_LAMP_ON), "lamparina acende com energia");
    CHECK(g.scene.cabin_lamp.on, "luz da lamparina na cena");
    press(&g, IN_USE);
    CHECK(!game_has(&g, F_LAMP_ON), "lamparina apaga");

    /* 4. rádio: consistente com a energia */
    game_debug_pose(&g, 1.1f, -0.5f, 0.0f, 0.0f, 0);
    press(&g, IN_USE);
    CHECK(game_has(&g, F_RADIO_CABIN_TALKED), "radio transmite a primeira mensagem");

    /* 5. caderno abre a primeira pagina */
    game_debug_pose(&g, 1.65f, 0.25f, 0.0f, 0.0f, 0);
    press(&g, IN_USE);
    CHECK(g.mode == GS_NOTE && game_has(&g, F_LOGBOOK_READ), "caderno abre e registra leitura");
    press(&g, IN_BACK);
    CHECK(g.mode == GS_PLAY, "esc fecha nota");

    /* 6. escada leva a torre com transicao */
    game_debug_pose(&g, TOWER_X, TOWER_Z + 2.6f, 0.0f, 0.0f, 0);
    press(&g, IN_USE);
    CHECK(g.trans == TR_TO_TOWER || g.fade > 0.0f, "escada inicia transicao");
    settle(&g, 120);
    CHECK(g.level == 1, "subiu a torre");
    CHECK(game_has(&g, F_TOWER_VISITED), "torre marcada como visitada");

    /* 7. sem escolha antes do chamado final */
    game_debug_pose(&g, TRADIO_X_SAFE(), TRADIO_Z_SAFE(), 0.0f, 0.0f, 1);
    press(&g, IN_USE);
    CHECK(g.mode == GS_PLAY, "radio da torre nao oferece escolha antes do chamado");

    /* 8. desce a torre */
    game_debug_pose(&g, TOWER_X, TOWER_Z + 1.0f, 0.0f, 0.0f, 1);
    press(&g, IN_USE);
    settle(&g, 120);
    CHECK(g.level == 0, "desceu a torre");
    Renderer *rr = &r;
    render_free(rr);
    printf("Progressao narrativa: PASS\n");
}

static void test_endings(void) {
    /* final 2: ficar ate o amanhecer */
    Renderer r;
    render_init(&r, 320, 200);
    Game g;
    game_init(&g, &r, 7u);
    press(&g, IN_ENTER);
    game_debug_settle(&g);
    game_debug_flags(&g, F_TOWER_VISITED | F_TRUCK_READ);
    game_debug_clock(&g, 280.0f);
    game_debug_pose(&g, 0.0f, 0.0f, 0.0f, 0.0f, 0);
    g.figure_count = 2;
    settle(&g, 2);
    CHECK(game_has(&g, F_FINAL_CALL), "chamado final dispara com dois avistamentos e horario");
    game_debug_pose(&g, TRADIO_X_SAFE(), TRADIO_Z_SAFE(), 0.0f, 0.0f, 1);
    press(&g, IN_USE);
    CHECK(g.mode == GS_CHOICE, "radio da torre oferece escolha");
    press(&g, IN_OPT2);
    settle(&g, 120);
    CHECK(g.mode == GS_ENDING && g.ending == ENDING_STAY, "opcao 2 leva ao final de amanhecer");

    /* final 4: tempo esgotado */
    game_init(&g, &r, 7u);
    press(&g, IN_ENTER);
    game_debug_settle(&g);
    game_debug_clock(&g, 539.5f);
    settle(&g, 60);
    CHECK(g.ending == ENDING_DAWN, "tempo esgotado leva ao final padrao");

    /* final 1: descer depois de escolher */
    game_init(&g, &r, 7u);
    press(&g, IN_ENTER);
    game_debug_settle(&g);
    game_debug_flags(&g, F_TOWER_VISITED | F_TRUCK_READ | F_FINAL_CALL | F_FINAL_CHOSEN);
    g.choice_goal = 1;
    game_debug_pose(&g, 4.5f, 7.6f, 0.0f, 0.0f, 0);
    press(&g, IN_USE);
    settle(&g, 120);
    CHECK(g.ending == ENDING_DESCEND, "descer ao caminhao encerra o turno");
    render_free(&r);
    printf("Finais: PASS\n");
}

static void test_determinism(void) {
    Renderer r1, r2;
    render_init(&r1, 320, 200);
    render_init(&r2, 320, 200);
    Game a, b;
    game_init(&a, &r1, 42u);
    game_init(&b, &r2, 42u);
    Input in = { IN_ENTER, IN_ENTER };
    game_update(&a, &in, 0.033f);
    game_update(&b, &in, 0.033f);
    for (int i = 0; i < 2000; i++) {
        Input x = { (unsigned)(i % 7 == 0 ? IN_UP : 0), 0 };
        game_update(&a, &x, 0.033f);
        game_update(&b, &x, 0.033f);
    }
    CHECK(a.pos.x == b.pos.x && a.pos.z == b.pos.z, "mesma entrada, mesmo resultado");
    CHECK(a.clock_min == b.clock_min, "relogio igual");
    render_free(&r1);
    render_free(&r2);
    printf("Determinismo: PASS\n");
}

static void test_audio(void) {
    Audio a;
    audio_init(&a, 3u);
    audio_set_wind(&a, 0.5f);
    audio_trigger(&a, SFX_DOOR, 0.9f);
    static int16_t buf[AUDIO_RATE];
    audio_render(&a, buf, AUDIO_RATE);
    long energia = 0;
    for (int i = 0; i < AUDIO_RATE; i++) energia += (long)buf[i] * buf[i] / 1000;
    CHECK(energia > 0, "motor de audio produz energia");
    CHECK(a.voices[0].active == 0 || a.voices[0].active == 1, "estado de voz valido");
    printf("Audio: PASS\n");
}

static void test_stability(void) {
    Renderer r;
    render_init(&r, 320, 200);
    Game g;
    game_init(&g, &r, 9u);
    press(&g, IN_ENTER);
    game_debug_settle(&g);
    Rng rng = { 4242u };
    for (int i = 0; i < 12000; i++) {
        Input in = { 0, 0 };
        if (rng_next(&rng) % 40 == 0) in.held = IN_UP | (rng_next(&rng) % 2 ? IN_RUN : 0);
        if (rng_next(&rng) % 30 == 0) in.held |= IN_LOOK_L;
        if (rng_next(&rng) % 30 == 0) in.held |= IN_LOOK_R;
        if (rng_next(&rng) % 90 == 0) in.pressed = IN_USE;
        if (rng_next(&rng) % 200 == 0) in.pressed |= IN_LANTERN;
        if (g.mode == GS_NOTE) in.pressed |= IN_ENTER;
        if (g.mode == GS_CHOICE) in.pressed |= IN_OPT3;
        game_update(&g, &in, 1.0f / 30.0f);
        game_render(&g, (uint32_t)i);
    }
    CHECK(g.pos.x == g.pos.x && g.pos.z == g.pos.z, "posicao finita");
    CHECK(g.clock_min >= 0.0f, "relogio nao negativo");
    render_free(&r);
    printf("Estabilidade (12000 quadros): PASS\n");
}


static void run_seconds(Game *g, float seconds) {
    Input in = { 0, 0 };
    int n = (int)(seconds * 30.0f);
    for (int i = 0; i < n; i++) game_update(g, &in, 1.0f / 30.0f);
}

static void test_events(void) {
    Renderer r;
    render_init(&r, 320, 200);
    Game g;
    game_init(&g, &r, 2026u);
    press(&g, IN_ENTER);
    game_debug_settle(&g);

    /* pegadas: aparecem quando o jogador esta perto da cabana apos 21h45 */
    game_debug_flags(&g, F_TRUCK_READ);
    game_debug_clock(&g, 50.0f);
    game_debug_pose(&g, 0.0f, 6.0f, 0.0f, 0.0f, 0);
    run_seconds(&g, 0.6f);
    CHECK(game_has(&g, F_FOOTPRINTS), "pegadas disparam perto da cabana");
    run_seconds(&g, 12.0f);
    CHECK(g.scene.footprints == g.world.n_foot, "pegadas se revelam em sequencia");

    /* porta: abre sozinha quando o jogador esta longe e de costas para ela */
    game_debug_clock(&g, 125.0f);
    game_debug_pose(&g, 0.0f, 12.0f, 0.0f, 0.0f, 0);
    run_seconds(&g, 1.0f);
    CHECK(game_has(&g, F_DOOR_SELF) && g.world.door_open, "porta abre sozinha fora do campo de visao");
    CHECK(g.world.solids[g.world.door_solid].mn.x < -2.0f, "geometria da porta acompanha o estado");

    /* porta nao abre se o jogador esta olhando para ela */
    game_init(&g, &r, 2026u);
    press(&g, IN_ENTER);
    game_debug_settle(&g);
    game_debug_flags(&g, F_TRUCK_READ | F_FOOTPRINTS);
    game_debug_clock(&g, 125.0f);
    game_debug_pose(&g, 0.0f, 12.0f, 3.14159f, 0.0f, 0);
    run_seconds(&g, 3.0f);
    CHECK(!g.world.door_open, "porta nao abre quando o jogador a observa");

    /* eco de radio: aparece somente depois de subir a torre */
    game_init(&g, &r, 2026u);
    press(&g, IN_ENTER);
    game_debug_settle(&g);
    game_debug_flags(&g, F_TOWER_VISITED);
    game_debug_clock(&g, 115.0f);
    game_debug_pose(&g, 0.0f, 12.0f, 0.0f, 0.0f, 0);
    run_seconds(&g, 1.0f);
    CHECK(game_has(&g, F_PHRASE_HEARD), "eco de radio dispara depois da torre");

    /* silhueta: aparece a distancia, nunca perto da cabana */
    game_init(&g, &r, 2026u);
    press(&g, IN_ENTER);
    game_debug_settle(&g);
    game_debug_flags(&g, F_TRUCK_READ | F_FOOTPRINTS);
    game_debug_clock(&g, 185.0f);
    game_debug_pose(&g, 0.0f, 12.0f, 0.0f, 0.0f, 0);
    int seen = 0;
    float min_d = 1e9f;
    for (int i = 0; i < 30 * 120 && !seen; i++) {
        Input in = { 0, 0 };
        game_update(&g, &in, 1.0f / 30.0f);
        if (g.scene.figure.active) {
            seen = 1;
            float dx = g.scene.figure.pos.x, dz = g.scene.figure.pos.z;
            float d = sqrtf(dx * dx + dz * dz);
            if (d < min_d) min_d = d;
        }
    }
    CHECK(seen, "silhueta aparece em dois minutos olhando para a floresta");
    CHECK(min_d > 16.0f, "silhueta nunca aparece perto da cabana");

    /* chamado final: exige torre visitada, dois avistamentos e horario */
    game_init(&g, &r, 2026u);
    press(&g, IN_ENTER);
    game_debug_settle(&g);
    game_debug_flags(&g, F_TOWER_VISITED | F_TRUCK_READ);
    g.figure_count = 2;
    game_debug_clock(&g, 260.0f);
    run_seconds(&g, 0.6f);
    CHECK(!game_has(&g, F_FINAL_CALL), "chamado final nao dispara antes do horario");
    game_debug_clock(&g, 275.0f);
    run_seconds(&g, 1.0f);
    CHECK(game_has(&g, F_FINAL_CALL), "chamado final dispara no horario");

    render_free(&r);
    printf("Eventos de terror: PASS\n");
}

int main(void) {
    test_font();
    test_render();
    test_door_and_collision();
    test_world_repeatable();
    test_progression();
    test_events();
    test_endings();
    test_determinism();
    test_audio();
    test_stability();
    if (failures) { printf("%d falha(s)\n", failures); return 1; }
    printf("Todos os testes passaram.\n");
    return 0;
}
