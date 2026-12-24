/* Mundo: terreno, floresta, cabana, torre, caminhao, colisao e desenho.
   O estado dos objetos (porta, luzes) fica aqui e e alterado somente pelo jogo. */
#ifndef VIGIA_WORLD_H
#define VIGIA_WORLD_H

#include <stdint.h>
#include "vec.h"
#include "render.h"

#define SOLID_MAX 220
#define TREE_MAX 800
#define FOOT_MAX 16
#define PLAYER_HEIGHT 1.75f
#define PLAYER_RADIUS 0.32f

/* Pontos de referencia (metros, origem na cabana). Eixo +Z e a direcao da estrada. */
#define CABIN_X 0.0f
#define CABIN_Z 0.0f
#define TOWER_X (-46.0f)
#define TOWER_Z (-34.0f)
#define TOWER_FLOOR_Y 13.5f   /* superficie da plataforma */
#define TOWER_ROOM_Y 14.0f    /* piso interno da sala de observacao */

typedef struct { V3 mn, mx; uint32_t top, side; } Solid;
typedef struct { V3 p; float s; int kind; uint32_t seed; } Tree;
typedef struct { V3 p; float yaw; } Footprint;
typedef struct { V3 pos; float alpha; int active; } Figure;
typedef struct { V3 pos; float radius; float strength; int on; } PointLight;

typedef struct {
    Solid solids[SOLID_MAX];
    int n_solids;
    int door_solid;          /* indice do painel da porta */
    int door_open;
    Tree trees[TREE_MAX];
    int n_trees;
    Footprint foot[FOOT_MAX];
    int n_foot;
} World;

typedef struct {
    Camera cam;
    V3 sun_dir;              /* direcao para a luz principal (lua) */
    float sun_strength;
    float ambient;
    PointLight lantern;      /* lanterna portatil, segue a camera */
    PointLight cabin_lamp;
    PointLight tower_lamp;
    float tower_glow;        /* 0..1, brilho da janela da torre */
    int footprints;          /* quantas pegadas estao visiveis */
    Figure figure;           /* silhueta distante (evento de terror) */
    float draw_dist;
} Scene;

void world_init(World *w, uint32_t seed);
float world_height(float x, float z);
/* Abre ou fecha a porta. Unico ponto que altera a geometria da porta. */
void world_set_door(World *w, int open);
/* Empurra a posicao para fora de solidos e arvores. feet_y: altura dos pes. */
void world_collide(const World *w, V3 *pos, float feet_y, int check_trees);
void world_draw(const World *w, Renderer *r, const Scene *s);
/* Iluminacao difusa de um ponto com normal n, em [0, ~1.5]. */
float world_light(const Scene *s, V3 p, V3 n);

#endif
