/* Sinal Perdido: interface publica do motor (logica + renderizacao). */
#ifndef SP_ENGINE_H
#define SP_ENGINE_H

#include <stdint.h>
#include <stdbool.h>

#define SCREEN_W 960
#define SCREEN_H 540
#define RW 480
#define RH 300
#define MAP_W 7
#define MAP_H 6
#define MAX_CASES 12
/* radio: dialogo na faixa de legenda (y 400..540); so as escolhas flutuam (coordenadas 960x540) */
#define RADIO_BAND_Y 400
#define RADIO_OPT_X 40
#define RADIO_OPT_W 380
#define RADIO_OPT_Y 170      /* centro da primeira opcao = topo da linha */
#define RADIO_OPT_STEP 56
#define RADIO_OPT_H 44
#define MAX_STAGES 3
#define MAX_OPTS 3
#define NODE_COUNT 10
#define CABIN_NODE 9
#define TEXT_MAX 512
#define WALL_H 2.6f
#define CAM_H 1.3f
#define FOV_RAD 1.0471976f

typedef enum { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_W, K_A, K_S, K_D, K_SHIFT,
               K_E, K_M, K_ENTER, K_ESC, K_1, K_2, K_3, K_4, K_COUNT } Key;

typedef enum { SC_CABIN, SC_RADIO, SC_MAP, SC_LETTER, SC_OVER, SC_MENU } Scene;
typedef enum { OB_RADIO, OB_NOTEBOOK, OB_MAP, OB_SWITCH, OB_COMO, OB_LETTER0, OB_LETTER1, OB_COUNT } ObjKind;
typedef enum { CS_WAIT, CS_RINGING, CS_TRAVEL, CS_ACTIVE, CS_DONE } CaseState;

typedef struct {
    const char *text;
    const char *question;
    float secs;
    int nopts;
    const char *opt[MAX_OPTS];
    int good[MAX_OPTS];
} Stage;

typedef struct {
    const char *at;
    int when;               /* minutos depois das 22:00 */
    int nstages;
    Stage st[MAX_STAGES];
} CaseDef;

typedef struct {
    const CaseDef *def;
    CaseState state;
    int si;
    int fails;
} CaseRt;

typedef struct { float x, y, a; } Player;   /* reservado (nao usado na cena 2D) */

typedef struct {
    Scene scene;
    float t, min;
    int lives, solved;
    Player p;
    int pos, map_sel;
    CaseRt cases[MAX_CASES];
    bool letter_got[2];
    int dlg_case, dlg_phase, sel;
    float typed, timer;
    char result[TEXT_MAX];
    const char *read_text;
    char msg[160];
    float msg_t;
    bool over;
    char over_title[32];
    char over_sub[160];
    float flash, shake;
    bool held[K_COUNT];
    int target;
    int menu_sel;
    float menu_t, flick_t;
    int flick_idx;
    float trans_t;
    int trans_dir;
    bool quit;
    bool timer_on;
    bool luz_apagada;       /* interruptor em cima do radio: false = luz acesa (cena clara) */
    Scene map_origem;       /* tela de onde o mapa foi aberto (cabine ou radio) */
    Scene letter_back;      /* tela para voltar ao fechar a leitura (menu ou cabine) */
    float adapt_t0;         /* instante em que a luz foi acesa (adaptacao dos olhos) */
} Game;

extern Game G;

/* logica (game.c) */
void game_init(void);
bool game_wants_quit(void);
void game_frame(float dt);
void game_key(Key k, bool down);
void game_click(int x, int y);
void game_travel(int node);
void game_debug_setup(const char *preset);
bool game_obj_visible(int i);
int  game_target(void);
bool game_item_rect(int i, int *x, int *y, int *w, int *h);
void game_mouse(int x, int y);
void game_clock(char *buf, int n);
void game_node_xy(int i, int *x, int *y);
const char *game_node_name(int i);
int  game_travel_cost(int a, int b);
void game_route(int to, char *buf, int n);
int  game_pending_case(void);

/* renderizacao (renderer.c) */
bool renderer_init(const char *assets_dir);
void renderer_frame(uint32_t *fb);

#endif
