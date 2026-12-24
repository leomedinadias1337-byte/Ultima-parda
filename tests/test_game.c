#include "engine/engine.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); return 1; } } while(0)

int main(void) {
    Game g;
    InputState in;
    memset(&in,0,sizeof(in));
    game_init(&g);
    CHECK(g.scene==SCENE_MENU);
    CHECK(g.objective==0);
    CHECK(game_self_test());

    in.pad_a=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(g.scene==SCENE_PLAY);
    CHECK(g.pz < 0.0f);

    memset(&in,0,sizeof(in));
    g.px=-3.0f; g.pz=4.0f;
    in.pressed[KEY_E]=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(g.truck_checked && g.objective==1);

    memset(&in,0,sizeof(in));
    g.inside=true; g.px=5.5f; g.pz=23.1f;
    in.pad_a=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(g.radio_read && g.objective==2);

    memset(&in,0,sizeof(in));
    g.inside=false; g.px=7.8f; g.pz=24.0f;
    in.pad_a=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(g.generator_on && g.objective==3);

    memset(&in,0,sizeof(in));
    g.px=0.0f; g.pz=34.0f;
    in.pad_a=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(g.on_tower);
    CHECK(g.yaw > 3.0f); /* climb faces the open observation windows */

    memset(&in,0,sizeof(in));
    g.px=0.0f; g.pz=36.1f;
    in.pad_a=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(g.tower_checked && g.objective==4);

    memset(&in,0,sizeof(in));
    g.on_tower=true; g.px=0.0f; g.pz=33.8f;
    in.pad_a=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(!g.on_tower);

    memset(&in,0,sizeof(in));
    g.px=-3.0f; g.pz=4.0f;
    in.pad_a=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(g.scene==SCENE_END);

    memset(&in,0,sizeof(in));
    game_start(&g);
    in.pressed[KEY_M]=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(g.map_open);
    memset(&in,0,sizeof(in)); in.down[KEY_W]=true;
    { float oldz=g.pz; game_update(&g,&in,0.1f); CHECK(g.pz==oldz); }
    memset(&in,0,sizeof(in)); in.pressed[KEY_M]=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(!g.map_open);

    printf("Testes de progressao narrativa: PASS\n");
    return 0;
}
