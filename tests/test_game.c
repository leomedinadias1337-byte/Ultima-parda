#include "engine/engine.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL linha %d: %s\n",__LINE__,#x);return 1;} } while(0)

static void load(Game *g, int a, int b, int c) {
    g->chamber[0]=a; g->chamber[1]=b; g->chamber[2]=c; g->shell_count=3; g->shell_pos=0; g->turn=YOU;
}
static int live_left(const Game *g) { int n = 0; for (int i = g->shell_pos; i < g->shell_count; i++) n += g->chamber[i]; return n; }

/* um toque de botao "A" no quadro seguinte */
static void press_a(Game *g) { InputState in; memset(&in,0,sizeof(in)); in.pad_a = true; game_update(g,&in,0.01f); }
static void wait(Game *g, float seconds) {
    InputState in; memset(&in,0,sizeof(in));
    for (float t = 0; t < seconds; t += 0.08f) game_update(g,&in,0.08f);
}

int main(void) {
    /* som: silencio antes de tocar, pico depois, silencio quando acaba */
    {
        static int16_t buf[AUDIO_RATE];
        CHECK(audio_pull(buf, 256) == 256);
        for (int i = 0; i < 256; i++) CHECK(buf[i] == 0);
        audio_trigger(SFX_BANG);
        int peak = 0;
        for (int k = 0; k < 70; k++) { audio_pull(buf, 256); for (int i = 0; i < 256; i++) { int v = buf[i] < 0 ? -buf[i] : buf[i]; if (v > peak) peak = v; } }
        CHECK(peak > 3000);
        for (int k = 0; k < 8; k++) audio_pull(buf, 256);
        CHECK(buf[0] == 0 && buf[255] == 0);
    }

    Game g;
    game_init(&g);
    CHECK(g.scene == SCENE_MENU);
    CHECK(game_self_test());
    CHECK(IT_COUNT == 20);
    for (int it = 1; it < IT_COUNT; it++) CHECK(game_item_name((Item)it)[0] && game_item_desc((Item)it)[0]);
    game_start(&g);
    CHECK(g.side[YOU].hp == 2 && g.side[DEALER].hp == 2);
    CHECK(g.shell_count >= 2 && g.shown_live >= 1 && g.shown_blank >= 1);

    /* itens antigos */
    load(&g,1,0,1); g.side[YOU].items[0]=IT_POWDER;
    CHECK(game_use_item(&g,0)); game_shoot(&g,DEALER);
    CHECK(g.side[DEALER].hp == 0 && !g.boost);
    game_start(&g);
    load(&g,0,1,1); g.side[YOU].items[0]=IT_COMPASS; g.side[YOU].items[1]=IT_LEVER;
    CHECK(game_use_item(&g,0) && g.chamber[0]==1);
    CHECK(game_use_item(&g,1) && g.shell_pos==1);
    g.side[YOU].items[2]=IT_BRAKE; CHECK(game_use_item(&g,2));
    game_shoot(&g,YOU);                       /* real em si, mas ele esta freado */
    CHECK(g.turn == YOU && g.side[YOU].hp == 1);
    g.side[YOU].items[3]=IT_BRAKE; CHECK(!game_use_item(&g,3)); /* sem freio em sequencia */
    g.side[YOU].items[4]=IT_COFFEE; CHECK(game_use_item(&g,4) && g.side[YOU].hp==2);
    CHECK(!game_use_item(&g,-1) && !game_use_item(&g,99));

    /* 10 itens novos */
    game_start(&g);
    load(&g,1,0,0); g.side[YOU].vest = true;            /* colete: absorve 1 do tiro real */
    game_shoot(&g,YOU);
    CHECK(g.side[YOU].hp == 2 && !g.side[YOU].vest);
    game_start(&g);
    load(&g,1,0,0); g.side[DEALER].mirror = true;       /* espelho: o tiro volta a quem atirou */
    game_shoot(&g,DEALER);
    CHECK(g.side[DEALER].hp == 2 && g.side[YOU].hp == 1 && !g.side[DEALER].mirror);
    game_start(&g);
    load(&g,0,0,1); g.side[YOU].extra = true;           /* relogio: o tiro nao passa a vez */
    game_shoot(&g,DEALER);
    CHECK(g.turn == YOU && !g.side[YOU].extra);
    game_start(&g);
    load(&g,0,1,0); g.side[YOU].items[0] = IT_HORSESHOE;   /* ferradura */
    CHECK(game_use_item(&g,0) && g.side[YOU].max_hp == 3 && g.side[YOU].hp == 3);
    game_start(&g);
    load(&g,1,0,0); g.side[YOU].items[0] = IT_STAPLE;   /* grampo: tira o unico real */
    CHECK(game_use_item(&g,0) && live_left(&g) == 0);
    game_start(&g);
    load(&g,0,1,0); g.side[YOU].max_hp = g.side[DEALER].max_hp = 4; g.side[YOU].hp = 1; g.side[DEALER].hp = 3; g.side[YOU].items[0] = IT_SWAP;
    CHECK(game_use_item(&g,0) && g.side[YOU].hp == 3 && g.side[DEALER].hp == 1);
    game_start(&g);
    load(&g,0,0,0); g.side[YOU].items[0] = IT_RUM; g.side[YOU].hp = 1;   /* rum: +2, mas o tiro volta */
    CHECK(game_use_item(&g,0) && g.side[YOU].hp == 2 && g.side[YOU].tremor);
    game_shoot(&g,DEALER);
    CHECK(g.side[YOU].hp == 2 && !g.side[YOU].tremor);     /* tremeu: o (falso) tiro foi para ele */
    game_start(&g);
    load(&g,0,1,1); g.shell_pos = 0; g.side[YOU].items[0] = IT_CHARM;   /* amuleto: mesmo numero de reais */
    CHECK(game_use_item(&g,0) && live_left(&g) == 2);
    game_start(&g);
    load(&g,1,0,0); g.side[YOU].items[0] = IT_COIN;     /* moeda: consome a moeda no proximo tiro */
    CHECK(game_use_item(&g,0) && g.coin);
    game_shoot(&g,DEALER);
    CHECK(!g.coin);
    game_start(&g);
    load(&g,1,0,0); g.side[YOU].items[0] = IT_COUNTER;
    CHECK(game_use_item(&g,0) && g.side[YOU].items[0] == IT_NONE);

    /* 400 partidas automaticas: o fluxo nunca trava nem sai dos limites */
    InputState in;
    int wins=0, deaths=0;
    for (int m=0;m<400;m++) {
        game_init(&g); g.rng = 1u + (uint32_t)m*7919u; game_start(&g);
        int step=0;
        for (;step<20000 && g.scene==SCENE_PLAY;step++) {
            memset(&in,0,sizeof(in));
            if (g.phase==PH_CHOOSE && step%5==0) g.cursor = step % (MAX_ITEMS+1);   /* explora os itens, sem travar o cursor */             /* explora os itens */
            if (g.phase==PH_CHOOSE) in.pad_a=true;
            else if (g.phase==PH_STEAL) { if (step%3==0) in.pad_a=true; else in.pad_b=true; }
            else if (g.phase==PH_AIM) { g.aim_target = (step&8)?YOU:DEALER; in.pad_a=true; }
            else if (g.phase==PH_WIN) { g.cursor=1; in.pad_a=true; }
            game_update(&g,&in,0.08f);
            CHECK(g.shell_pos>=0 && g.shell_pos<=g.shell_count && g.shell_count<=MAX_SHELLS);
            for (int s=0;s<2;s++) CHECK(g.side[s].hp>=0 && g.side[s].hp<=g.side[s].max_hp);
        }
        CHECK(step<20000);
        if (g.scene==SCENE_DEAD) deaths++; else wins++;
    }
    CHECK(deaths>0);

    /* 2 jogadores: 200 partidas com um controle; o controle sempre passa pela tela de passe */
    int vs_p1 = 0, vs_p2 = 0, passes = 0;
    for (int m=0;m<200;m++) {
        game_init(&g); g.rng = 7u + (uint32_t)m*104729u; g.versus = true; game_start(&g);
        CHECK(g.versus && g.side[YOU].hp == 3 && g.side[DEALER].hp == 3);
        int step=0;
        for (;step<20000 && g.scene==SCENE_PLAY;step++) {
            memset(&in,0,sizeof(in));
            if (g.phase==PH_CHOOSE && step%5==0) g.cursor = step % (MAX_ITEMS+1);   /* explora os itens, sem travar o cursor */
            if (g.phase==PH_CHOOSE) { CHECK(g.turn == g.viewer); in.pad_a=true; }
            else if (g.phase==PH_PASS) { passes++; in.pad_a=true; }
            else if (g.phase==PH_STEAL) { if (step%3==0) in.pad_a=true; else in.pad_b=true; }
            else if (g.phase==PH_AIM) { g.aim_target = (step&8)?YOU:DEALER; in.pad_a=true; }
            else if (g.phase==PH_WIN) { g.cursor=1; in.pad_a=true; }
            game_update(&g,&in,0.08f);
            CHECK(g.phase != PH_DEALER);                       /* nao existe IA no 2 jogadores */
            for (int s=0;s<2;s++) CHECK(g.side[s].hp>=0 && g.side[s].hp<=g.side[s].max_hp);
        }
        CHECK(step<20000);
        CHECK(g.scene==SCENE_DEAD && g.winner==(g.side[YOU].hp>0 ? YOU : DEALER));
        if (g.winner==YOU) vs_p1++; else vs_p2++;
    }
    CHECK(vs_p1>0 && vs_p2>0 && passes>0);

    /* passe o controle: o segundo jogador ve a propria vez */
    game_init(&g); g.versus = true; game_start(&g);
    load(&g,0,0,0); g.phase = PH_AIM; g.aim_target = DEALER;
    press_a(&g);                                 /* atira no adversario (vazio) */
    CHECK(g.phase == PH_SHOT && g.turn == DEALER);
    wait(&g, 2.5f);
    CHECK(g.phase == PH_PASS && g.viewer == YOU);
    press_a(&g);                                 /* sem tempo: ainda nao */
    CHECK(g.phase == PH_PASS);
    wait(&g, 1.0f); press_a(&g);
    CHECK(g.phase == PH_CHOOSE && g.viewer == DEALER && g.turn == DEALER);

    /* final: descer com o premio e ver a sequencia ate o fim */
    game_init(&g); game_start(&g); g.round = 2;
    load(&g,1,0,0); g.side[DEALER].hp=1; g.phase=PH_AIM; g.aim_target=DEALER;
    memset(&in,0,sizeof(in)); in.pad_a=true; game_update(&g,&in,0.01f);
    memset(&in,0,sizeof(in));
    for(int i=0;i<60 && g.phase==PH_SHOT;i++) game_update(&g,&in,0.08f);
    CHECK(g.phase==PH_WIN && g.prize==70000);
    g.cursor = 1; wait(&g, 1.2f); press_a(&g);
    CHECK(g.scene == SCENE_FINISHED);
    wait(&g, 6.0f);
    CHECK(g.scene == SCENE_FINISHED);            /* ainda passando as linhas do final */
    wait(&g, 8.0f); press_a(&g);
    CHECK(g.scene == SCENE_MENU);

    /* olhar livre: o analogico gira a camera e o centro (X) volta */
    game_init(&g); game_start(&g);
    memset(&in,0,sizeof(in)); in.move_x = 1.0f;
    for (int i = 0; i < 40; i++) game_update(&g,&in,0.05f);
    CHECK(g.look_yaw > 0.5f && g.look_yaw <= 1.6f);
    memset(&in,0,sizeof(in)); in.pad_x = true; game_update(&g,&in,0.01f);
    CHECK(g.look_yaw == 0.0f && g.look_pitch == 0.0f);

    /* renderizacao: fish eye deixa os cantos pretos e o centro com imagem */
    Renderer r;
    CHECK(renderer_init(&r,GAME_W,GAME_H));
    game_init(&g); game_start(&g);
    g.fisheye = true;
    game_render(&r,&g); renderer_flush(&r);
    CHECK((r.pixels[0] & 0xffffffu) == 0);                                   /* canto: fora do circulo */
    {   /* centro: a cena aparece (a regiao central nao e toda preta) */
        int nz = 0, n = 0;
        for (int y = r.ph/4; y < 3*r.ph/4; y++) for (int x = r.pw/4; x < 3*r.pw/4; x++, n++) nz += (r.pixels[(size_t)y*r.pw+x] & 0xffffffu) != 0;
        CHECK(nz * 2 > n);
    }
    renderer_set_scale(&r, 2);
    game_render(&r,&g); renderer_flush(&r);
    CHECK((r.pixels[0] & 0xffffffu) == 0);
    renderer_destroy(&r);

    printf("Todos os testes passaram. (%d vitorias, %d derrotas; 2 jogadores: %d a %d)\n",wins,deaths,vs_p1,vs_p2);
    return 0;
}
