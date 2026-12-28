#ifndef GAME_H
#define GAME_H
#include <stdint.h>
#include "data_gen.h"
#include "input.h"
#include "cabin.h"

enum { SFX_BELL, SFX_CLICK, SFX_KNOCK, SFX_STATIC, SFX_STING, SFX_HEART, SFX_CREAK, SFX_SLIDE };
enum { MODE_MENU, MODE_CABIN, MODE_RADIO, MODE_MAP, MODE_PANEL, MODE_OVER };
enum { CS_WAIT, CS_RINGING, CS_ACTIVE, CS_TRAVEL, CS_DONE };
enum { PH_TYPE, PH_CHOOSE, PH_RESULT };
enum { CELL_BLK = 1, CELL_EMERG = 2, CELL_DONE = 4, CELL_HERE = 8, CELL_SEL = 16 };

#define MAX_CLUES (NCASES + NLETTERS)
#define SFX_QUEUE 16
#define NOTICE_MAX 120

typedef struct { int state, si; float deadline, ringAt; int fails; } CaseState;
typedef struct { int shown, got; } LetterState;
typedef struct {
    int i;               /* índice do caso */
    int phase;           /* PH_* */
    int sel, lost;
    float shown, timer;  /* caracteres mostrados; segundos restantes */
    char res[240];
} Dialog;

typedef struct {
    char head[96];
    char text[512];
    char q[160];
    int phase;
    int nopts;
    char opts[MAX_OPTS][160];
    int sel;
    char timer[32];
    char res[240];
    char hint[80];
} RadioView;

typedef struct {
    uint32_t rng;
    int mode, started, menuSel, panelBack;
    float t, min;                    /* minutos desde 00:00 (início 22:00) */
    int lives, solved, pos, mapSel;
    int blocked[NNODES];
    CaseState cases[NCASES];
    LetterState letters[NLETTERS];
    int clues[MAX_CLUES], nclues;    /* ids: casos 0..NCASES-1, cartas depois */
    int hasDlg;
    Dialog dlg;
    char msg[160]; float msgT;
    float flash, shake, heartT, ambT;
    int lampOn; float flick;
    char panelTitle[64], panelBody[1024];
    float px, pz, yaw, pitch;
    int hov;                         /* objeto sob a mira (OBJ_NONE se nenhum) */
    uint32_t stickPrev;
    char overTitle[32], overSub[200];
    char notice[NOTICE_MAX]; float noticeT;
    uint32_t sfxq[SFX_QUEUE]; int nsfx;
    int dirty;                       /* progresso mudou: plataforma deve salvar */
    int wantLoad;                    /* menu pediu "Continuar": plataforma deve carregar */
    int wantQuit;
} Game;

extern const char* const GAME_MENU[4];

void game_init(Game* g, uint32_t seed);
void game_new(Game* g);
void game_frame(Game* g, const Input* in, float dt);
int  game_pop_sfx(Game* g);                        /* -1 se vazio */
void game_set_notice(Game* g, const char* text);
void game_cabin_view(const Game* g, CabinView* v);
int  game_hover_label(const Game* g, char* out, int cap);
int  game_radio_view(const Game* g, RadioView* v);
int  game_map_cell(const Game* g, int r, int c);   /* nó na célula ou -1 */
int  game_cell_flags(const Game* g, int node);     /* CELL_* */
int  game_map_info(const Game* g, char* out, int cap);
int  game_hud(const Game* g, char* out, int cap);

int  game_save_bytes(const Game* g, uint8_t* buf, int cap); /* bytes ou -1 */
int  game_load_bytes(Game* g, const uint8_t* buf, int len); /* 0 = ok */

#endif
