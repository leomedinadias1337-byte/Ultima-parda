/* Estado do jogo: jogador, relogio do turno, flags narrativas, eventos,
   interacoes e finais. Este e o unico lugar que altera o estado do mundo. */
#ifndef VIGIA_GAME_H
#define VIGIA_GAME_H

#include <stdint.h>
#include "vec.h"
#include "render.h"
#include "world.h"
#include "audio.h"

/* Bits de entrada, independentes de plataforma. */
enum {
    IN_UP = 1 << 0, IN_DOWN = 1 << 1, IN_LEFT = 1 << 2, IN_RIGHT = 1 << 3,
    IN_LOOK_L = 1 << 4, IN_LOOK_R = 1 << 5, IN_LOOK_U = 1 << 6, IN_LOOK_D = 1 << 7,
    IN_RUN = 1 << 8, IN_USE = 1 << 9, IN_LANTERN = 1 << 10, IN_MAP = 1 << 11,
    IN_BACK = 1 << 12, IN_ENTER = 1 << 13, IN_OPT1 = 1 << 14, IN_OPT2 = 1 << 15,
    IN_OPT3 = 1 << 16, IN_QUIT = 1 << 17
};

typedef struct {
    unsigned held;
    unsigned pressed;   /* bordas: apertou neste quadro */
} Input;

typedef enum {
    GS_MENU = 0, GS_PLAY, GS_NOTE, GS_CHOICE, GS_MAP, GS_CONTROLS, GS_ENDING, GS_PAUSE
} GameMode;

typedef enum { ENDING_NONE = 0, ENDING_DESCEND, ENDING_STAY, ENDING_WALK, ENDING_DAWN } Ending;

typedef enum { TR_NONE = 0, TR_TO_TOWER, TR_TO_GROUND, TR_TO_ENDING } Transition;

/* Flags narrativas (bits). */
enum {
    F_TRUCK_READ = 1 << 0,
    F_GENERATOR_ON = 1 << 1,
    F_LAMP_ON = 1 << 2,
    F_RADIO_CABIN_TALKED = 1 << 3,
    F_LOGBOOK_READ = 1 << 4,
    F_TOWER_VISITED = 1 << 5,
    F_PHRASE_HEARD = 1 << 6,
    F_FOOTPRINTS = 1 << 7,
    F_DOOR_SELF = 1 << 8,
    F_FINAL_CALL = 1 << 9,
    F_FINAL_CHOSEN = 1 << 10,
    F_TOWER_TALK = 1 << 11,
    F_CABIN_TALK2 = 1 << 12,
    F_CABIN_TALK3 = 1 << 13
};

#define SUB_QUEUE 6
#define SUB_LEN 160

typedef struct {
    char text[SUB_LEN];
    float seconds;
} Subtitle;

typedef struct {
    World world;
    Audio audio;
    Scene scene;
    Renderer *ren;     /* nao possui memoria: apontado pelo chamador */

    GameMode mode;
    Transition trans;
    float fade;        /* 0 = visivel, 1 = preto */
    int fade_dir;      /* +1 escurece, -1 clareia */
    Ending ending;
    int menu_sel;
    int pause_sel;

    V3 pos;
    float yaw, pitch;
    int level;         /* 0 terreno, 1 torre */
    int lantern_on;
    float step_acc;
    float bob_t;
    float walk_speed;

    float clock_min;   /* minutos desde 21:00 (0 a 540) */
    unsigned flags;
    int figure_count;
    float figure_timer;
    float figure_alpha;
    V3 figure_target;
    float foot_reveal;
    float scare_cd;
    float event_timer;
    float tension;

    Subtitle subs[SUB_QUEUE];
    int sub_count;
    float sub_timer;

    int note_idx;      /* conteudo de nota aberta */
    const char *note_title;
    const char *note_body;
    int choice_goal;   /* 0 nenhuma, 1 descer, 2 ficar, 3 responder */
    int frames_total;
    float ended_timer;
    float call_timer;  /* intervalo da voz da floresta */
    uint32_t seed;
    Rng rng;           /* aleatoriedade controlada pelo jogo */
} Game;

void game_init(Game *g, Renderer *ren, uint32_t seed);
void game_update(Game *g, const Input *in, float dt);
void game_render(Game *g, uint32_t frame);
int game_wants_quit(const Game *g);
/* Hora do relogio do turno no formato HH:MM. Escreve em buf (6 bytes minimo). */
void game_clock_text(const Game *g, char *buf, int n);

/* Testes e diagnostico: consultas somente leitura. */
int game_has(const Game *g, unsigned flag);
int game_door_open(const Game *g);

#endif

/* Ganchos de depuracao: usados por testes e capturas, nunca pelo fluxo normal. */
void game_debug_pose(Game *g, float x, float z, float yaw, float pitch, int level);
void game_debug_flags(Game *g, unsigned flags);
void game_debug_clock(Game *g, float minutes);
void game_debug_settle(Game *g);
