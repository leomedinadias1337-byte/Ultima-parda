#include "engine/engine.h"
#include "engine/model.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL linha %d: %s\n",__LINE__,#x);return 1;} } while(0)

static void press(Game *g,Key key) {
    InputState in;memset(&in,0,sizeof(in));in.pressed[key]=true;
    game_update(g,&in,1.0f/60.0f);
}

int main(void) {
    Game g;game_init(&g);CHECK(g.scene==SCENE_MENU);
    game_start(&g);
    CHECK(g.scene==SCENE_DRIVING);
    CHECK(g.current_day==1 && g.day_letter_total==3);
    CHECK(game_story_day_letter_count(14)==4);
    CHECK(game_story_day_letter_count(11)==2);

    /* Campanha: exatamente 40 cartas, distribuicao cronologica em 14 dias. */
    const StoryLetter *letters=world_story_letters();
    const StoryArea *areas=world_story_areas();
    CHECK(world_story_letter_count()==40);
    int per_day[15]={0};
    for(int i=0;i<STORY_LETTER_COUNT;i++) {
        CHECK(letters[i].day>=1 && letters[i].day<=14);
        CHECK(letters[i].area>=0 && letters[i].area<14);
        per_day[letters[i].day]++;
    }
    int sum=0;for(int d=1;d<=14;d++)sum+=per_day[d];
    CHECK(sum==40);
    for(int d=1;d<=10;d++)CHECK(per_day[d]==3);
    CHECK(per_day[11]==2 && per_day[12]==2 && per_day[13]==2 && per_day[14]==4);
    CHECK(areas[0].day==1 && areas[13].day==14 && areas[14].day==0);

    /* O carro percorre a estrada ate a torre e nunca cai no estado de avaria. */
    InputState idle;memset(&idle,0,sizeof(idle));
    for(int i=0;i<3000&&g.scene==SCENE_DRIVING;i++)game_update(&g,&idle,0.016f);
    CHECK(g.scene==SCENE_ARRIVAL);
    CHECK(g.car_z>=58.9f && g.car_z<=59.1f);
    for(int i=0;i<400;i++)game_update(&g,&idle,0.016f);
    CHECK(g.scene==SCENE_EXPLORING);
    CHECK(sg_dist2(g.player_x,g.player_z,70,62)<0.1f);

    /* Descoberta do nome so ao chegar perto. */
    CHECK((g.discovered_areas&1u)==0);
    g.player_x=areas[0].x;g.player_z=areas[0].z;
    game_update(&g,&idle,1.0f/60.0f);
    CHECK((g.discovered_areas&1u)!=0);

    /* Camera nao deixa avancar antes de recolher as tres cartas do dia. */
    g.player_x=areas[0].evidence_x;g.player_z=areas[0].evidence_z;
    press(&g,KEY_R);CHECK(!g.day_photo_taken);
    for(int i=0;i<3;i++) {
        g.player_x=letters[i].x;g.player_z=letters[i].z;
        press(&g,KEY_E);
        CHECK((g.letter_mask&(1ULL<<(unsigned int)i))!=0);
        CHECK(g.day_letter_collected==i+1);
    }
    g.player_x=areas[0].evidence_x;g.player_z=areas[0].evidence_z;
    press(&g,KEY_R);CHECK(g.day_photo_taken);
    CHECK(game_story_day_complete(&g));
    /* Voltar a torre e enviar o relatorio e a unica forma de avancar o dia. */
    g.player_x=70;g.player_z=54;
    press(&g,KEY_E);CHECK(g.current_day==2);
    CHECK(g.day_letter_collected==0 && !g.day_photo_taken);

    /* Cartas de dias futuros nao podem ser recolhidas antecipadamente. */
    g.player_x=letters[6].x;g.player_z=letters[6].z;
    press(&g,KEY_E);CHECK((g.letter_mask&(1ULL<<6))==0);

    /* Mapa abre sob comando e fecha sem alterar o dia. */
    press(&g,KEY_M);CHECK(g.scene==SCENE_MAP);
    press(&g,KEY_M);CHECK(g.scene==SCENE_EXPLORING && g.current_day==2);

    /* Final: so fotografa o homem depois das quatro cartas do dia 14. */
    g.current_day=14;g.day_letter_total=4;g.day_letter_collected=3;g.day_photo_taken=false;
    int last=-1;for(int i=0;i<40;i++)if(letters[i].day==14)last=i;
    CHECK(last>=0);
    g.player_x=areas[13].evidence_x;g.player_z=areas[13].evidence_z;
    press(&g,KEY_R);CHECK(g.scene!=SCENE_CHASE);
    g.day_letter_collected=4;
    press(&g,KEY_R);
    CHECK(g.scene==SCENE_CHASE && g.final_photo_taken && g.enemy_active);

    /* A evidencia opcional da cabana pode ser fotografada a partir do dia 4. */
    game_start(&g);g.scene=SCENE_EXPLORING;g.current_day=4;g.player_x=4.15f;g.player_z=-3.05f;
    press(&g,KEY_R);CHECK(g.cabin_photo_taken);
    CHECK((g.evidence_photo_mask&(1u<<14))!=0);

    /* O mapa foi expandido, ha 10 sepulturas e trilhas suficientes para ramificacoes. */
    int road_count=0;(void)world_roads(&road_count);CHECK(road_count>=65);
    CHECK(GRAVE_COUNT>=10);
    int tree_count=0;const Tree *trees=world_tree_list(&tree_count);
    CHECK(trees!=NULL && tree_count==MAX_TREES);
    /* Alturas das arvores sao precomputadas sem alterar a geometria do terreno. */
    for(int i=0;i<tree_count;i++)
        CHECK(fabsf(trees[i].ground_y-world_height(trees[i].x,trees[i].z))<0.0001f);

    /* A grade espacial deve manter o ator fora dos troncos e reduzir candidatos. */
    {
        float px=trees[0].x, pz=trees[0].z;
        CHECK(world_resolve_tree_collisions(&px,&pz,0.55f));
        int grid_candidates=world_last_collision_candidates();
        CHECK(grid_candidates<tree_count*3);
        printf("Spatial collision grid: %d candidate checks vs %d full-scan checks (3 passes)\n",grid_candidates,tree_count*3);
        for(int i=0;i<tree_count;i++) {
            float dx=px-trees[i].x, dz=pz-trees[i].z;
            float min_dist=trees[i].radius*0.20f+0.55f;
            CHECK(dx*dx+dz*dz>=min_dist*min_dist-0.001f);
        }
        px=10000.0f; pz=10000.0f;
        CHECK(!world_resolve_tree_collisions(&px,&pz,0.55f));
        CHECK(world_last_collision_candidates()==0);
    }

    /* Geometria do terreno permanece finita em toda a area expandida. */
    for(int z=-380;z<=460;z+=70)for(int x=-400;x<=400;x+=80) {
        float h=world_height((float)x,(float)z);
        CHECK(isfinite(h) && h>-8.0f && h<8.0f);
    }
    puts("Campaign tests: PASS (14 dias, 40 cartas, 15 areas, 10 tumulos, chegada, mapa, camera e final)");
    return 0;
}
