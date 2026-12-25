#include "engine/engine.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL linha %d: %s\n",__LINE__,#x); return 1; } } while (0)

static void hold(Game *g, Key key, int frames) {
    InputState in; memset(&in,0,sizeof(in)); in.down[key]=true;
    for (int i=0;i<frames;i++) game_update(g,&in,0.05f);
}
static void interact(Game *g) {
    InputState in; memset(&in,0,sizeof(in)); in.pad_a=true;
    game_update(g,&in,0.05f);
}

int main(void) {
    CHECK(game_self_test());

    /* Complete walkthrough using only movement and interaction input. */
    Game g; game_init(&g); game_start(&g);
    CHECK(g.scene==SCENE_PLAY && g.flashlight_on);
    hold(&g,KEY_W,60);
    CHECK(g.player.z>2.3f);
    interact(&g); CHECK(g.objective==1 && g.ticket_checked);
    hold(&g,KEY_S,18); hold(&g,KEY_A,25);
    interact(&g); CHECK(g.objective==2 && g.record_found);
    hold(&g,KEY_D,25); hold(&g,KEY_W,18); hold(&g,KEY_D,20); hold(&g,KEY_W,24);
    CHECK(g.objective==3 && g.ghost_visible);
    hold(&g,KEY_W,40); hold(&g,KEY_A,48);
    interact(&g); CHECK(g.objective==4);
    hold(&g,KEY_D,54); hold(&g,KEY_W,52);
    interact(&g); CHECK(g.objective==5 && g.exit_unlocked && g.power_restored);
    hold(&g,KEY_A,7); hold(&g,KEY_S,150); hold(&g,KEY_A,20); hold(&g,KEY_S,95);
    CHECK(g.player.z < -2.5f);
    interact(&g); CHECK(g.scene==SCENE_FINISHED);

    Renderer r;
    CHECK(renderer_init(&r,GAME_W,GAME_H));
    game_init(&g); game_start(&g);
    game_render(&r,&g); renderer_flush(&r);
    CHECK(r.pixels && r.frame>0);
    renderer_destroy(&r);
    puts("Testes do jogo hospitalar passaram (progressao, caminho, interacoes e renderizacao).");
    return 0;
}
