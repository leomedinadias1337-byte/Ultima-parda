#ifndef ENGINE_H
#define ENGINE_H
#include <stdbool.h>
#include <stdint.h>

#define GAME_W 320
#define GAME_H 200
#ifndef RENDER_SS
#ifdef SETE_XENON
#define RENDER_SS 2   /* 640x400 internos */
#else
#define RENDER_SS 3   /* 960x600 internos */
#endif
#endif
#define RENDER_STRIPES 6
#define PI_F 3.14159265358979323846f

typedef struct { float x, y, z; } Vec3;

typedef enum {
    KEY_NONE = 0,
    KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT,
    KEY_W, KEY_A, KEY_S, KEY_D,
    KEY_E, KEY_F, KEY_M, KEY_J,
    KEY_SHIFT, KEY_CTRL, KEY_ENTER, KEY_ESCAPE,
    KEY_SPACE, KEY_Q, KEY_R,
    KEY_COUNT
} Key;

typedef struct {
    bool down[KEY_COUNT], pressed[KEY_COUNT], released[KEY_COUNT];
    bool quit;
    float mouse_dx, mouse_dy, move_x, move_y, look_x, look_y;
    bool pad_a, pad_b, pad_x, pad_y, pad_start, pad_back, pad_guide;
    bool pad_lb, pad_rb, pad_lt, pad_rt;
    bool nav_up, nav_down;   /* analogico esquerdo: so navega nos menus, nao escolhe itens */
} InputState;

typedef enum { MAT_MATTE = 0, MAT_METAL, MAT_GLOW, MAT_SELECT = 4 } Material;
typedef struct { Vec3 pos; float r, g, b, falloff; } Light;
typedef struct { float x, z, rx, rz, strength; } Shadow;
#define MAX_LIGHTS 4
#define MAX_SHADOWS 24

typedef struct {
    int width, height;
    uint32_t *pixels;      /* 0x00RRGGBB */
    float *depth;
    uint32_t *normals;     /* normal empacotada + material */
    uint32_t *bloom, *bloom_tmp;
    Vec3 camera;
    float yaw, pitch;
    int pw, ph, ss;
    int material;
    Light lights[MAX_LIGHTS];
    int light_count;
    Shadow shadows[MAX_SHADOWS];
    int shadow_count;
    float shadow_y;        /* altura do tampo que recebe sombras */
    float damage, flash;   /* efeitos de tela 0..1 */
    unsigned int frame;
    uint32_t *vig;         /* vinheta pre-calculada */
    uint32_t *scratch;     /* segundo quadro, usado pelo fish eye */
    int32_t *fish;         /* fonte de cada pixel no fish eye (-1 = preto) */
    bool fisheye;
} Renderer;

/* ---- jogo ---- */
#define MAX_SHELLS 8
#define MAX_ITEMS 8
typedef enum {
    IT_NONE = 0,
    IT_MONOCLE,   /* ve o cartucho atual */
    IT_COFFEE,    /* +1 vida */
    IT_LEVER,     /* ejeta o cartucho atual */
    IT_POWDER,    /* dano dobrado no proximo tiro */
    IT_BRAKE,     /* oponente perde a vez */
    IT_TELEGRAM,  /* revela um cartucho futuro */
    IT_COMPASS,   /* inverte o cartucho atual */
    IT_GLOVE,     /* rouba e usa um item */
    IT_LUNCH,     /* 50%: +2 ou -1 */
    IT_VEST,      /* COLETE: absorve 1 de dano do proximo golpe */
    IT_MIRROR,    /* ESPELHO: o proximo tiro contra voce volta a quem atirou */
    IT_CHARM,     /* AMULETO: embaralha os cartuchos que ainda faltam */
    IT_CLOCK,     /* RELOGIO: o proximo tiro seu nao passa a vez */
    IT_COUNTER,   /* CONTADOR: revela quantos reais restam */
    IT_HORSESHOE, /* FERRADURA: +1 de vida maxima e +1 de vida */
    IT_COIN,      /* MOEDA: o proximo tiro vai para quem a moeda escolher */
    IT_RUM,       /* RUM: +2 de vida, mas a mao treme: o proximo tiro e seu */
    IT_SWAP,      /* TROCA: troca sua vida pela do adversario, se for menor */
    IT_STAPLE,    /* GRAMPO: tira um cartucho real da arma */
    IT_COUNT
} Item;

typedef enum { SCENE_MENU = 0, SCENE_PLAY, SCENE_HELP, SCENE_DEAD, SCENE_FINISHED } Scene;
typedef enum { PH_LOAD = 0, PH_CHOOSE, PH_AIM, PH_STEAL, PH_ITEM, PH_SHOT, PH_DEALER, PH_ROUND, PH_WIN, PH_PASS } Phase;
enum { YOU = 0, DEALER = 1 };

typedef struct {
    int hp, max_hp;
    Item items[MAX_ITEMS];
    int skip;                 /* 0 livre, 1 vai perder, 2 acabou de perder */
    int known[MAX_SHELLS];    /* 0 ?, 1 real, 2 falso */
    bool vest, mirror, extra, tremor;   /* efeitos de itens ativos */
} Side;

typedef struct {
    Scene scene;
    Phase phase, after_item;
    Side side[2];
    int chamber[MAX_SHELLS], shell_count, shell_pos;
    int shown_live, shown_blank;
    int turn, round, streak;
    long prize;
    bool endless, boost;
    int cursor, aim_target, menu_selection;
    int shooter, shot_target, last_live, last_damage;
    Item anim_item;
    float timer, elapsed, shake, damage_fx, flash_fx, message_timer;
    bool fired, paused, quit_requested;
    uint32_t rng;
    bool versus, coin, fisheye;   /* 2 jogadores (um controle), moeda ativa, fish eye */
    int viewer, winner;           /* quem segura o controle; vencedor em 2 jogadores */
    float look_yaw, look_pitch;   /* olhar livre do analogico, em radianos */
    char message[96];
} Game;

typedef struct { void *opaque; int width, height; bool initialized; } Platform;

static inline float sg_clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float sg_lerp(float a, float b, float t) { return a + (b - a) * t; }
static inline float sg_smooth(float t) { t = sg_clampf(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }
static inline Vec3 sg_v3(float x, float y, float z) { Vec3 v = {x, y, z}; return v; }

void world_render(Renderer *r, const Game *g);
void game_init(Game *g);
void game_start(Game *g);
void game_new_load(Game *g);
void game_shoot(Game *g, int target);      /* quem atira = g->turn */
bool game_use_item(Game *g, int slot);     /* usa item de g->turn */
void game_dealer_act(Game *g);
void game_update(Game *g, const InputState *in, float dt);
void game_render(Renderer *r, const Game *g);
const char *game_item_name(Item it);
const char *game_item_desc(Item it);
bool game_self_test(void);

/* ---- som: efeitos sintetizados em tempo real, 16 bits mono ---- */
typedef enum { SFX_UI = 0, SFX_CLICK, SFX_BANG, SFX_BLANK, SFX_ITEM, SFX_HURT, SFX_WIN, SFX_LOSE, SFX_PASS, SFX_COUNT } Sfx;
#define AUDIO_RATE 22050
void audio_trigger(Sfx s);
int audio_pull(int16_t *out, int frames);   /* mistura as vozes ativas; devolve frames escritos */

typedef void (*RenderJob)(int stripe);
extern void (*renderer_parallel)(RenderJob job);
bool renderer_init(Renderer *r, int width, int height);
void renderer_destroy(Renderer *r);
void renderer_set_scale(Renderer *r, int ss);
void renderer_set_fisheye(Renderer *r, bool on);
void renderer_begin(Renderer *r, Vec3 camera, float yaw, float pitch);
void renderer_flush(Renderer *r);
void renderer_light(Renderer *r, Vec3 pos, float cr, float cg, float cb, float falloff);
void renderer_occluder(Renderer *r, Vec3 p, float radius);
void renderer_shadow(Renderer *r, float x, float z, float rx, float rz, float strength);
void renderer_triangle(Renderer *r, Vec3 a, Vec3 b, Vec3 c, uint32_t color);
void renderer_triangle_n(Renderer *r, const Vec3 p[3], const Vec3 n[3], uint32_t color);
void renderer_quad(Renderer *r, Vec3 a, Vec3 b, Vec3 c, Vec3 d, uint32_t color);
void renderer_box(Renderer *r, Vec3 center, Vec3 size, uint32_t color);
void renderer_cylinder(Renderer *r, Vec3 a, Vec3 b, float ra, float rb, uint32_t color, int sides);
void renderer_ellipsoid(Renderer *r, Vec3 c, Vec3 radius, uint32_t color);
void renderer_rect(Renderer *r, int x, int y, int w, int h, uint32_t color);
void renderer_blend(Renderer *r, int x, int y, int w, int h, uint32_t color, int alpha);
void renderer_text(Renderer *r, int x, int y, const char *text, uint32_t color, int scale);
void renderer_text_center(Renderer *r, int y, const char *text, uint32_t color, int scale);
bool renderer_write_ppm(const Renderer *r, const char *path);
#endif
