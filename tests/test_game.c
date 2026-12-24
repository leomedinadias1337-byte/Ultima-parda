#include "engine/engine.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL linha %d: %s\n",__LINE__,#x);return 1;} } while(0)

static void load(Game *g, int a, int b, int c) {
    g->chamber[0]=a; g->chamber[1]=b; g->chamber[2]=c; g->shell_count=3; g->shell_pos=0; g->turn=YOU;
}

int main(void) {
    Game g;
    game_init(&g);
    CHECK(g.scene == SCENE_MENU);
    CHECK(game_self_test());
    game_start(&g);
    CHECK(g.side[YOU].hp == 2 && g.side[DEALER].hp == 2);
    CHECK(g.shell_count >= 2 && g.shown_live >= 1 && g.shown_blank >= 1);

    /* itens */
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

    /* 400 partidas automaticas: o fluxo nunca trava nem sai dos limites */
    InputState in;
    int wins=0, deaths=0;
    for (int m=0;m<400;m++) {
        game_init(&g); g.rng = 1u + (uint32_t)m*7919u; game_start(&g);
        int step=0;
        for (;step<20000 && g.scene==SCENE_PLAY;step++) {
            memset(&in,0,sizeof(in));
            if (g.phase==PH_CHOOSE) in.pad_a=true;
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

    /* caminho ate o premio */
    game_init(&g); game_start(&g); g.round=2;
    load(&g,1,0,0); g.side[DEALER].hp=1; g.phase=PH_AIM; g.aim_target=DEALER;
    memset(&in,0,sizeof(in)); in.pad_a=true; game_update(&g,&in,0.01f);
    memset(&in,0,sizeof(in));
    for(int i=0;i<60 && g.phase==PH_SHOT;i++) game_update(&g,&in,0.08f);
    CHECK(g.phase==PH_WIN && g.prize==70000);

    Renderer r;
    CHECK(renderer_init(&r,GAME_W,GAME_H));
    game_init(&g); game_start(&g);
    game_render(&r,&g); renderer_flush(&r);
    renderer_destroy(&r);
    printf("Todos os testes passaram. (%d vitorias, %d derrotas)\n",wins,deaths);
    return 0;
}
