#include "engine/engine.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL linha %d: %s\n",__LINE__,#x); return 1; } } while(0)
static void hold(Game *g,Key key,int frames) {
    InputState in; memset(&in,0,sizeof(in)); in.down[key]=true;
    for(int i=0;i<frames;i++) game_update(g,&in,0.05f);
}
static void interact(Game *g) { InputState in; memset(&in,0,sizeof(in)); in.pad_a=true; game_update(g,&in,0.05f); }
int main(void) {
    CHECK(game_self_test());
    Game g; game_init(&g); game_start(&g); CHECK(g.scene==SCENE_PLAY&&g.flashlight_on);
    g.player=sg_v3(0.0f,1.62f,-1.0f); interact(&g); CHECK(g.objective==1&&g.radio_checked);
    g.player=sg_v3(-1.73f,1.62f,0.72f); interact(&g); CHECK(g.objective==2&&g.fuse_collected);
    g.player=sg_v3(0.0f,1.62f,8.0f); hold(&g,KEY_W,1); CHECK(g.objective==3&&g.ghost_visible);
    g.player=sg_v3(-1.85f,1.62f,12.30f); interact(&g); CHECK(g.objective==4&&g.camp_examined);
    g.player=sg_v3(2.20f,1.62f,14.05f); interact(&g); CHECK(g.objective==5&&g.exit_unlocked&&g.power_restored);
    g.player=sg_v3(0.0f,1.62f,-4.25f); interact(&g); CHECK(g.scene==SCENE_FINISHED);
    Renderer r; CHECK(renderer_init(&r,GAME_W,GAME_H)); game_init(&g); game_start(&g); game_render(&r,&g); renderer_flush(&r);
    CHECK(r.pixels&&r.frame>0); renderer_destroy(&r);
    puts("Testes Ponto Cego passaram: progressao, interacoes e renderizacao."); return 0;
}
