/* Sinal Perdido: interface publica do motor (logica + renderizacao). */
#ifndef SP_ENGINE_H
#define SP_ENGINE_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define SCREEN_W 960
#define SCREEN_H 540
#define RW 480
#define RH 300
#define MAP_W 7
#define MAP_H 6
#define MAX_CASES 11
/* radio: dialogo na faixa de legenda (y 400..540); so as escolhas flutuam (coordenadas 960x540) */
#define RADIO_BAND_Y 400
#define RADIO_OPT_X 40
#define RADIO_OPT_W 380
#define RADIO_OPT_Y 170      /* centro da primeira opcao = topo da linha */
#define RADIO_OPT_STEP 56
#define RADIO_OPT_H 44
#define MAX_STAGES 8
#define MAX_OPTS 3
#define NODE_COUNT 13
#define CABIN_NODE 9
#define TEXT_MAX 512
#define WALL_H 2.6f
#define CAM_H 1.3f
#define FOV_RAD 1.0471976f

typedef enum { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_W, K_A, K_S, K_D, K_SHIFT,
               K_E, K_M, K_ENTER, K_ESC, K_1, K_2, K_3, K_4, K_Q, K_R, K_COUNT } Key;   /* K_Q = LB, K_R = RB (virar a sala) */

typedef enum { SC_CABIN, SC_RADIO, SC_MAP, SC_LETTER, SC_OVER, SC_MENU } Scene;
typedef enum { VIEW_FRENTE, VIEW_ESQ, VIEW_DIR, VIEW_TRAS, VIEW_COUNT } View;   /* para onde a sala esta virada */
typedef enum { OB_RADIO, OB_NOTEBOOK, OB_MAP, OB_SWITCH, OB_COMO, OB_LETTER0, OB_LETTER1,
               OB_PERSIANA, OB_GARRAFA, OB_CANO, OB_GARRAFA2,
               OB_PORTA, OB_RADIO2, OB_ARMARIO, OB_MAPA2,
               OB_QUADRO, OB_EXTINTOR, OB_CADEIRA, OB_QUADROELET, OB_COUNT } ObjKind;
typedef enum { CS_WAIT, CS_RINGING, CS_TRAVEL, CS_ACTIVE, CS_DONE } CaseState;

typedef struct {
    const char *text;
    const char *question;
    float secs;
    int nopts;
    const char *opt[MAX_OPTS];
    int good[MAX_OPTS];     /* 1 = boa, 0 = ruim, -1 = consultar Cris */
    int critical;           /* 1 = errar custa vida; 0 = errar so piora a situacao */
    const char *reaction[MAX_OPTS]; /* reacao especifica para cada alternativa */
    const char *consult;    /* resposta de Cris ao usar a alternativa de consulta */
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
    bool failure_counted;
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
    int fala_i;                 /* linha atual da conversa (uma linha por quem fala) */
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
    float th_t;             /* tempo ate o proximo pensamento do locutor */
    float gap_t;            /* segundos ate a proxima ligacao (20 s apos a ultima) */
    int prev_pend;          /* ligacao na linha no quadro anterior (-1 = nenhuma) */
    float th_show;          /* tempo que o pensamento atual ainda fica na tela */
    int th_idx;             /* pensamento atual */
    int view;               /* View: frente, esquerda ou direita, tras */
    int sfx_q[32];          /* fila de sons a tocar (game_sfx / game_sfx_next) */
    int sfx_head, sfx_tail;
    float rev;              /* caracteres ja revelados do texto da faixa/carta */
    const char *rev_ptr;    /* texto que esta sendo revelado (muda = recomeca) */
    Scene rev_scene;
    float ring_t;           /* tempo ate o proximo toque do telefone */
    int hum_on;             /* zumbido da sala ligado (cabine e radio) */
    int timer_sec;          /* ultimo segundo do cronometro que gerou tique */
    bool consult_used;      /* Cris pode ser consultada uma vez por etapa */
    bool consulting;        /* resultado atual e uma consulta, nao uma decisao */
    int story_score;        /* qualidade acumulada das decisoes */
    int failed_cases;       /* ocorrencias que nao terminaram bem */
    bool interlude_active;  /* conversa entre Mara e Cris antes da proxima ligacao */
    int interlude_case;
    int interlude_line;
    float interlude_timer;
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
void game_turn(int dir);   /* -1 = LB (esquerda), +1 = RB (direita) */
void game_sfx(int sfx);    /* pede um som (ID do audio.h) */
int  game_sfx_next(void);  /* proximo som da fila, ou -1 */
const char *game_texto_revelavel(void);   /* texto da faixa/carta que aparece letra por letra */
void game_clock(char *buf, int n);
void game_node_xy(int i, int *x, int *y);
const char *game_node_name(int i);
int  game_travel_cost(int a, int b);
void game_route(int to, char *buf, int n);
int  game_pending_case(void);
int  text_lines(const char *s, int maxw, int scale);
void game_opt_label(const Stage *s, int i, char *buf, size_t n);
int game_opt_count(const Stage *s);
void game_opt_box(int i, int *y, int *h);
const char *game_thought(void);

/* renderizacao (renderer.c) */
bool renderer_init(const char *assets_dir);
void renderer_frame(uint32_t *fb);

/* Conversa: cada linha do texto da etapa e uma fala (Nome: 'fala'). */
const char *game_fala_linha(const Stage *s, int i, int *len);
int game_fala_total(const Stage *s);

#endif
