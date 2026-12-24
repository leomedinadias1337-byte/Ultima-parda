#ifndef ENGINE_H
#define ENGINE_H
#include <stdbool.h>
#include <stdint.h>

#define GAME_W 320
#define GAME_H 200
#ifndef RENDER_SS
#define RENDER_SS 2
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
    KEY_SPACE, KEY_Q, KEY_R, KEY_B,
    KEY_COUNT
} Key;

typedef struct {
    bool down[KEY_COUNT], pressed[KEY_COUNT], released[KEY_COUNT];
    bool quit;
    float mouse_dx, mouse_dy, move_x, move_y, look_x, look_y;
    bool pad_a, pad_b, pad_x, pad_y, pad_start, pad_back, pad_guide;
    bool pad_lb, pad_rb, pad_lt, pad_rt;
    bool nav_up, nav_down;
} InputState;

typedef enum { MAT_MATTE = 0, MAT_METAL, MAT_GLOW, MAT_SELECT = 4 } Material;
typedef struct {
    Vec3 pos, direction;
    float r, g, b, falloff;
    float inner_cos, outer_cos;
    bool spot;
} Light;
typedef struct { float x, z, rx, rz, strength; } Shadow;
#define MAX_LIGHTS 4
#define MAX_SHADOWS 24

typedef struct {
    int width, height;
    uint32_t *pixels;
    float *depth;
    uint32_t *normals;
    Vec3 camera;
    float yaw, pitch;
    int pw, ph, ss;
    int material;
    Light lights[MAX_LIGHTS];
    int light_count;
    Shadow shadows[MAX_SHADOWS];
    int shadow_count;
    float shadow_y;
    float damage, flash;
    unsigned int frame;
    uint32_t *vig;
} Renderer;

typedef enum { SCENE_MENU = 0, SCENE_PLAY, SCENE_HELP, SCENE_END } Scene;
typedef struct {
    Scene scene;
    float elapsed, timer;
    float px, py, pz;
    float yaw, pitch;
    float walk_phase, step_timer;
    float scare_flash, threat_timer, ambience_timer;
    float fade;
    int menu_selection;
    int objective;
    int interaction_target;
    bool paused;
    bool map_open;
    bool flashlight;
    bool inside;
    bool on_tower;
    bool truck_checked;
    bool radio_read;
    bool generator_on;
    bool tower_checked;
    bool saw_figure;
    bool final_sequence;
    bool quit_requested;
    uint32_t rng;
} Game;

typedef struct { void *opaque; int width, height; bool initialized; } Platform;

static inline float sg_clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float sg_lerp(float a, float b, float t) { return a + (b - a) * t; }
static inline float sg_smooth(float t) { t = sg_clampf(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }
static inline Vec3 sg_v3(float x, float y, float z) { Vec3 v = {x, y, z}; return v; }

/* Game / world */
void game_init(Game *g);
void game_start(Game *g);
void game_update(Game *g, const InputState *in, float dt);
void game_render(Renderer *r, const Game *g);
bool game_self_test(void);
void world_render(Renderer *r, const Game *g);

/* Audio: 16-bit mono PCM synthesized in memory. */
typedef enum {
    SFX_UI = 0, SFX_CLICK, SFX_BANG, SFX_BLANK, SFX_ITEM,
    SFX_HURT, SFX_WIN, SFX_LOSE, SFX_PASS,
    SFX_WIND, SFX_RADIO, SFX_STEP, SFX_COUNT
} Sfx;
#define AUDIO_RATE 22050
void audio_trigger(Sfx s);
int audio_pull(int16_t *out, int frames);

/* Software renderer */
typedef void (*RenderJob)(int stripe);
extern void (*renderer_parallel)(RenderJob job);
bool renderer_init(Renderer *r, int width, int height);
void renderer_destroy(Renderer *r);
void renderer_set_scale(Renderer *r, int ss);
void renderer_begin(Renderer *r, Vec3 camera, float yaw, float pitch);
void renderer_flush(Renderer *r);
void renderer_light(Renderer *r, Vec3 pos, float cr, float cg, float cb, float falloff);
void renderer_spot(Renderer *r, Vec3 pos, Vec3 direction, float cr, float cg, float cb,
                   float falloff, float inner_cos, float outer_cos);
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
