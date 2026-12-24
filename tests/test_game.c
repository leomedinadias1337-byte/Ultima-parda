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
    {
        Game menu_check;
        InputState menu_in;
        memset(&menu_in,0,sizeof(menu_in));
        game_init(&menu_check);
        menu_in.pressed[KEY_DOWN]=true;
        game_update(&menu_check,&menu_in,1.0f/60.0f);
        CHECK(menu_check.menu_selection==1);
        memset(&menu_in,0,sizeof(menu_in)); menu_in.pad_a=true;
        game_update(&menu_check,&menu_in,1.0f/60.0f);
        CHECK(menu_check.scene==SCENE_HELP);
        memset(&menu_in,0,sizeof(menu_in)); menu_in.pad_b=true;
        game_update(&menu_check,&menu_in,1.0f/60.0f);
        CHECK(menu_check.scene==SCENE_MENU);
    }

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
    {
        float oldz=g.pz, old_elapsed=g.elapsed;
        g.threat_timer=0.01f;
        memset(&in,0,sizeof(in)); in.down[KEY_W]=true;
        game_update(&g,&in,0.1f);
        CHECK(g.pz==oldz);
        CHECK(g.elapsed==old_elapsed);
        CHECK(g.threat_timer==0.01f);
        CHECK(!g.saw_figure);
    }
    memset(&in,0,sizeof(in)); in.pad_b=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(!g.map_open);
    CHECK(!g.paused);
    memset(&in,0,sizeof(in)); in.pressed[KEY_M]=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(g.map_open);
    memset(&in,0,sizeof(in)); in.pressed[KEY_M]=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(!g.map_open); /* M closes the same screen it opened. */

    /* Controller Y opens; controller B closes without toggling pause. */
    memset(&in,0,sizeof(in)); in.pad_y=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(g.map_open);
    memset(&in,0,sizeof(in)); in.pad_b=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(!g.map_open && !g.paused);
    memset(&in,0,sizeof(in)); in.pad_y=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(g.map_open);
    memset(&in,0,sizeof(in)); in.pressed[KEY_B]=true;
    game_update(&g,&in,1.0f/60.0f);
    CHECK(!g.map_open && !g.paused); /* Keyboard B also closes the map. */

    /* Interior camera is clamped before it can cross any wall plane. */
    memset(&in,0,sizeof(in));
    g.inside=true; g.px=6.88f; g.pz=22.0f;
    in.down[KEY_D]=true;
    game_update(&g,&in,0.05f);
    CHECK(g.px<=6.90f);
    memset(&in,0,sizeof(in));
    g.px=4.12f; g.pz=22.0f; in.down[KEY_A]=true;
    game_update(&g,&in,0.05f);
    CHECK(g.px>=4.10f);
    memset(&in,0,sizeof(in));
    g.px=5.5f; g.pz=23.80f; in.down[KEY_W]=true;
    game_update(&g,&in,0.05f);
    CHECK(g.pz<=23.82f);
    memset(&in,0,sizeof(in));
    g.px=5.5f; g.pz=20.44f; in.down[KEY_S]=true;
    game_update(&g,&in,0.05f);
    CHECK(g.pz>=20.42f);

    printf("Testes de progressao narrativa: PASS\n");
    return 0;
}
