#include "game.h"
#include "font.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Ritmo do relogio: 1 minuto de jogo a cada 0.6 s reais (turno de 9 h ~ 5,4 min). */
#define CLOCK_RATE 1.6667f
#define END_MIN 540.0f        /* 06:00 */
#define SCARE_GAP 35.0f
#define HFOV 1.10f

/* Anchors de interacao (XZ). Coerentes com world.c. */
#define DOOR_AX 0.0f
#define DOOR_AZ 2.7f
#define LAMP_AX 2.9f
#define LAMP_AZ (-1.2f)
#define RADIO_AX 1.1f
#define RADIO_AZ (-0.5f)
#define LOG_AX 1.65f
#define LOG_AZ (-0.05f)
#define LADDER_AZ (TOWER_Z + 2.6f)
#define TRADIO_AX (TOWER_X - 0.6f)
#define TRADIO_AZ (TOWER_Z - 0.4f)
#define TEXIT_AZ (TOWER_Z + 1.0f)

/* Estrada e caminhao (espelham world.c para o mapa). */
static const float ROAD_PTS_X[4] = { 7.5f, 4.5f, 4.5f, 0.0f };
static const float ROAD_PTS_Z[4] = { 17.0f, 12.0f, 6.0f, 3.2f };
#define TRUCK_MAP_X 4.5f
#define TRUCK_MAP_Z 9.2f

static const uint32_t COL_TEXT = 0xD8D2BE;
static const uint32_t COL_DIM = 0x7D786A;
static const uint32_t COL_ACCENT = 0xB8552E;
static const uint32_t COL_PANEL = 0x0A0B0D;

/* Textos. ASCII maiusculo sem acentos: a fonte bitmap cobre apenas esses glifos. */
static const char *TXT_TRUCK_TITLE = "PRANCHETA DO CAMINHAO";
static const char *TXT_TRUCK_BODY =
    "POSTO CORVO. TURNO DA NOITE, 21H AS 06H. RESPONSAVEL AFASTADA: HELENA VARGA. "
    "SUBSTITUTO: VOCE. RADIO DA BASE NO CANAL QUATRO. O GERADOR DA CABANA PRECISA SER "
    "LIGADO A MAO. NAO SUBA A TORRE SEM CONFIRMAR COM A BASE.";

static const char *TXT_LOG_TITLE = "CADERNO DE REGISTRO";
static const char *TXT_LOG_1 =
    "14/10. CHUVA FORTE. O GERADOR FALHOU DUAS VEZES. NAO SUBI A TORRE HOJE, A ESCADA "
    "ESTAVA MOLHADA. 23H. ALGUEM ANDOU LA FORA. DEVE SER UM ANIMAL.";
static const char *TXT_LOG_2 =
    "15/10. SUBI A TORRE DE NOVO. A LUZ ESTAVA ACESA QUANDO CHEGUEI. NAO LEMBRO DE "
    "TER LIGADO. A BASE DISSE QUE NINGUEM REGISTROU SUBIDA DESDE O DIA 12.";
static const char *TXT_LOG_3 =
    "HOJE. 01H. ACORDEI E A PORTA ESTAVA ABERTA. NAO FUI EU. SE VOCE ESTA LENDO ISSO, "
    "NAO SAIA DEPOIS DA MEIA-NOITE. NAO OLHE PARA A LINHA DAS ARVORES POR MUITO TEMPO.";

static const char *TXT_ENDING_TITLE[] = {
    "", "DESCER E ENTREGAR O POSTO", "AMANHECER NA TORRE", "O CHAMADO", "TURNO ENCERRADO"
};
static const char *TXT_ENDING_BODY[] = {
    "",
    "Voce deixou o posto ao amanhecer. A base confirmou a troca sem perguntas. "
    "Ao assinar o caderno, voce percebeu que a sua letra ja estava ali, na linha de "
    "ontem, com a hora de uma subida que voce nao fez.",
    "O sol subiu sobre as copas e a floresta voltou a ser so uma floresta. Voce ficou "
    "na torre ate o fim do turno. Quando a equipe chegou, a escada estava molhada e "
    "havia marcas de passos de quem desce, nao de quem sobe.",
    "Voce respondeu. A voz repetiu seu nome, e quando percebeu, ja estava entre as "
    "arvores. A luz da torre ficou acesa atras de voce, mais um pouco do que deveria.",
    "A base chamou as seis, mas o radio ficou em silencio. O gerador estava desligado "
    "e a porta da cabana, fechada, como se alguem tivesse tomado cuidado para que "
    "ninguem visse que havia saido."
};

/* ---------- utilitarios de texto ---------- */

static int wrap_text(const char *s, int maxc, char out[][64], int maxlines) {
    int nl = 0, len = 0;
    char line[64];
    line[0] = 0;
    const char *p = s;
    while (*p && nl < maxlines) {
        while (*p == ' ') p++;
        if (!*p) break;
        const char *w = p;
        while (*p && *p != ' ') p++;
        int wl = (int)(p - w);
        if (wl > 60) wl = 60;
        if (len > 0 && len + 1 + wl > maxc) {
            line[len] = 0;
            strcpy(out[nl++], line);
            len = 0;
            line[0] = 0;
            if (nl >= maxlines) break;
        }
        if (len > 0) line[len++] = ' ';
        memcpy(line + len, w, (size_t)wl);
        len += wl;
        line[len] = 0;
    }
    if (len > 0 && nl < maxlines) { strcpy(out[nl++], line); }
    return nl;
}

static void fill_rect(Renderer *r, int x0, int y0, int x1, int y1, uint32_t col) {
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > r->w) x1 = r->w;
    if (y1 > r->h) y1 = r->h;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
            r->color[y * r->w + x] = col;
}

/* Texto com escala inteira (usado no titulo). */
static void draw_text_scaled(Renderer *r, int x, int y, const char *s, uint32_t col, int sc) {
    int cx = x;
    for (const char *p = s; *p; p++) {
        char one[2] = { *p, 0 };
        if (sc == 1) {
            font_draw(r->color, r->w, r->h, cx, y, one, col);
        } else {
            /* ampliacao simples: desenha em buffer temporario minusculo */
            uint32_t tmp[FONT_W * FONT_H];
            memset(tmp, 0, sizeof(tmp));
            int w = FONT_W, h = FONT_H;
            /* renderiza glifo sobre fundo preto em buffer 5x7 */
            font_draw(tmp, w, h, 0, 0, one, col);
            for (int yy = 0; yy < h; yy++)
                for (int xx = 0; xx < w; xx++) {
                    uint32_t v = tmp[yy * w + xx];
                    if (!v) continue;
                    for (int dy = 0; dy < sc; dy++)
                        for (int dx = 0; dx < sc; dx++) {
                            int px = cx + xx * sc + dx, py = y + yy * sc + dy;
                            if (px >= 0 && py >= 0 && px < r->w && py < r->h)
                                r->color[py * r->w + px] = v;
                        }
                }
        }
        cx += FONT_ADVANCE * sc;
    }
}

static int text_width_scaled(const char *s, int sc) {
    int n = (int)strlen(s);
    return n > 0 ? n * FONT_ADVANCE * sc - sc : 0;
}

/* ---------- utilitarios de estado ---------- */

static float feet_y(const Game *g) {
    return g->level ? TOWER_ROOM_Y : world_height(g->pos.x, g->pos.z);
}

static void sub_push(Game *g, const char *text, float seconds) {
    if (g->sub_count >= SUB_QUEUE) return;
    Subtitle *s = &g->subs[g->sub_count++];
    strncpy(s->text, text, SUB_LEN - 1);
    s->text[SUB_LEN - 1] = 0;
    s->seconds = seconds;
}

static void sub_update(Game *g, float dt) {
    if (g->sub_count == 0) return;
    g->subs[0].seconds -= dt;
    if (g->subs[0].seconds <= 0.0f) {
        memmove(&g->subs[0], &g->subs[1], sizeof(Subtitle) * (size_t)(g->sub_count - 1));
        g->sub_count--;
    }
}

static void open_note(Game *g, const char *title, const char *body) {
    g->note_title = title;
    g->note_body = body;
    g->mode = GS_NOTE;
}

static void start_transition(Game *g, Transition t, Ending e) {
    if (g->trans != TR_NONE) return;
    g->trans = t;
    if (e != ENDING_NONE) g->ending = e;
    g->fade_dir = 1;
}

static void do_transition(Game *g) {
    if (g->trans == TR_TO_TOWER) {
        g->level = 1;
        g->pos = v3(TOWER_X, TOWER_ROOM_Y, TOWER_Z + 0.4f);
        g->yaw = atan2f(CABIN_X - TOWER_X, CABIN_Z - TOWER_Z);
        if (!(g->flags & F_TOWER_VISITED)) {
            g->flags |= F_TOWER_VISITED;
            sub_push(g, "BASE PARA TORRE. CONFIRME POSICAO E VISIBILIDADE.", 4.0f);
        }
    } else if (g->trans == TR_TO_GROUND) {
        g->level = 0;
        g->pos = v3(TOWER_X, world_height(TOWER_X, TOWER_Z + 3.0f), TOWER_Z + 3.0f);
    } else if (g->trans == TR_TO_ENDING) {
        g->mode = GS_ENDING;
        g->ended_timer = 0.0f;
    }
    g->trans = TR_NONE;
    g->fade_dir = -1;
}

static void update_fade(Game *g, float dt) {
    if (g->fade_dir > 0) {
        g->fade += dt * 1.6f;
        if (g->fade >= 1.0f) {
            g->fade = 1.0f;
            do_transition(g);
        }
    } else if (g->fade_dir < 0) {
        g->fade -= dt * 1.2f;
        if (g->fade <= 0.0f) { g->fade = 0.0f; g->fade_dir = 0; }
    }
}

/* ---------- acoes de interacao ---------- */

static void action_truck(Game *g) {
    if (!(g->flags & F_TRUCK_READ)) {
        g->flags |= F_TRUCK_READ;
        open_note(g, TXT_TRUCK_TITLE, TXT_TRUCK_BODY);
        return;
    }
    if (g->choice_goal == 1) {
        start_transition(g, TR_TO_ENDING, ENDING_DESCEND);
        return;
    }
    sub_push(g, "O CAMINHAO ESTA VAZIO. A BASE NAO MANDOU NINGUEM PARA SUBSTITUIR VOCE.", 3.5f);
}

static void action_generator(Game *g) {
    g->flags ^= F_GENERATOR_ON;
    audio_trigger(&g->audio, SFX_CLICK, 0.9f);
    if (g->flags & F_GENERATOR_ON) {
        sub_push(g, "O GERADOR TOSSE TRES VEZES E PEGA. A CABANA VOLTA A TER LUZ.", 3.5f);
    } else {
        sub_push(g, "O GERADOR SE CALA. A CABANA FICA NA PENUMBRA.", 3.0f);
    }
}

static void action_lamp(Game *g) {
    if (!(g->flags & F_GENERATOR_ON)) {
        sub_push(g, "A LAMPARINA NAO ACENDE. NAO HA ENERGIA.", 3.0f);
        return;
    }
    g->flags ^= F_LAMP_ON;
    audio_trigger(&g->audio, SFX_CLICK, 0.8f);
}

static void action_radio_cabin(Game *g) {
    if (!(g->flags & F_GENERATOR_ON)) {
        sub_push(g, "O RADIO ESTA MUDO. SEM ENERGIA NAO HA CANAL.", 3.0f);
        return;
    }
    audio_trigger(&g->audio, SFX_STATIC, 0.45f);
    if (!(g->flags & F_RADIO_CABIN_TALKED)) {
        g->flags |= F_RADIO_CABIN_TALKED;
        sub_push(g, "BASE PARA POSTO CORVO. TE OUVIMOS, TOMAS. A ESTRADA DE CIMA ESTA FECHADA. FIQUE NA AREA DA CABANA.", 6.0f);
    } else if (g->figure_count >= 1 && !(g->flags & F_CABIN_TALK2)) {
        g->flags |= F_CABIN_TALK2;
        sub_push(g, "POSTO CORVO, AQUI E IVA, DA BASE. VOCE VIU MOVIMENTO NA LINHA DAS ARVORES? NAO HA NINGUEM REGISTRADO NA SERRA ESTA NOITE.", 6.5f);
    } else if ((g->flags & F_TOWER_VISITED) && !(g->flags & F_CABIN_TALK3)) {
        g->flags |= F_CABIN_TALK3;
        sub_push(g, "POSTO CORVO, QUEM SUBIU A TORRE? A ESCADA ESTA REGISTRADA COMO VAZIA DESDE O DIA 12.", 6.0f);
    } else {
        sub_push(g, "CANAL QUATRO. SO CHIADO.", 2.5f);
    }
}

static void action_logbook(Game *g) {
    g->flags |= F_LOGBOOK_READ;
    if (g->clock_min >= 240.0f) {
        open_note(g, TXT_LOG_TITLE, TXT_LOG_3);
    } else if (g->flags & F_TOWER_VISITED) {
        open_note(g, TXT_LOG_TITLE, TXT_LOG_2);
    } else {
        open_note(g, TXT_LOG_TITLE, TXT_LOG_1);
    }
}

static void action_door(Game *g) {
    world_set_door(&g->world, !g->world.door_open);
    audio_trigger(&g->audio, SFX_DOOR, 0.9f);
}

static void action_ladder(Game *g) {
    start_transition(g, TR_TO_TOWER, ENDING_NONE);
}

static void action_tower_exit(Game *g) {
    start_transition(g, TR_TO_GROUND, ENDING_NONE);
}

static void action_tower_radio(Game *g) {
    if (!(g->flags & F_FINAL_CALL)) {
        sub_push(g, "BASE AGUARDANDO CONFIRMACAO. NADA A DECLARAR.", 3.0f);
        return;
    }
    if (g->flags & F_FINAL_CHOSEN) {
        sub_push(g, "BASE: MANTENHA A POSICAO ATE O AMANHECER.", 3.0f);
        return;
    }
    g->mode = GS_CHOICE;
}

/* Escolhe o objeto interativo mais proximo dentro do seu raio. */
typedef struct { float ax, az, r; int id; } Cand;

static void dispatch(Game *g, int id) {
    switch (id) {
        case 1: action_tower_radio(g); break;
        case 2: action_tower_exit(g); break;
        case 3: action_door(g); break;
        case 4: action_truck(g); break;
        case 5: action_generator(g); break;
        case 6: action_lamp(g); break;
        case 7: action_radio_cabin(g); break;
        case 8: action_logbook(g); break;
        case 9: action_ladder(g); break;
        default: break;
    }
}

static void try_interact(Game *g) {
    float x = g->pos.x, z = g->pos.z;
    Cand tower[] = {
        { TRADIO_AX, TRADIO_AZ, 1.6f, 1 },
        { TOWER_X, TEXIT_AZ, 1.2f, 2 },
    };
    Cand ground[] = {
        { DOOR_AX, DOOR_AZ, 1.6f, 3 },
        { 4.5f, 7.6f, 2.6f, 4 },
        { -2.6f, 3.4f, 2.0f, 5 },
        { LAMP_AX, LAMP_AZ, 1.4f, 6 },
        { RADIO_AX, RADIO_AZ, 1.3f, 7 },
        { LOG_AX, LOG_AZ, 1.2f, 8 },
        { TOWER_X, LADDER_AZ, 2.0f, 9 },
    };
    Cand *list = g->level == 1 ? tower : ground;
    int n = g->level == 1 ? (int)(sizeof(tower) / sizeof(tower[0])) : (int)(sizeof(ground) / sizeof(ground[0]));
    int best = -1;
    float best_d = 1e9f;
    for (int i = 0; i < n; i++) {
        float dx = x - list[i].ax, dz = z - list[i].az;
        float d = sqrtf(dx * dx + dz * dz);
        if (d <= list[i].r && d < best_d) { best_d = d; best = i; }
    }
    if (best >= 0) dispatch(g, list[best].id);
}

/* ---------- eventos de terror ---------- */

static void begin_ending(Game *g, Ending e) {
    start_transition(g, TR_TO_ENDING, e);
}

static void ev_footprints(Game *g) {
    if (g->flags & F_FOOTPRINTS) return;
    if (g->clock_min < 45.0f || g->level != 0) return;
    float dx = g->pos.x - CABIN_X, dz = g->pos.z - CABIN_Z;
    if (dx * dx + dz * dz > 14.0f * 14.0f) return;
    g->flags |= F_FOOTPRINTS;
    g->foot_reveal = 0.0f;
}

static void ev_self_door(Game *g) {
    if (!(g->flags & F_FOOTPRINTS) || (g->flags & F_DOOR_SELF)) return;
    if (g->clock_min < 120.0f || g->level != 0 || g->world.door_open) return;
    if (g->scare_cd > 0.0f) return;
    V3 door = v3(DOOR_AX, 1.0f, DOOR_AZ);
    V3 to = v3sub(door, g->scene.cam.pos);
    float dist = v3len(to);
    if (dist < 7.0f) return;
    if (v3dot(v3mul(to, 1.0f / dist), g->scene.cam.fwd) > 0.25f) return;
    g->flags |= F_DOOR_SELF;
    world_set_door(&g->world, 1);
    audio_trigger(&g->audio, SFX_DOOR, 0.85f);
    g->scare_cd = SCARE_GAP;
}

static float grnd(Game *g) { return rng_f(&g->rng); }

static void ev_figure(Game *g) {
    if (g->figure_count >= 2 || g->clock_min < 150.0f || g->level != 0) return;
    if (g->scare_cd > 0.0f || g->figure_timer > 0.0f) return;
    if (g->figure_count == 0 && g->clock_min < 180.0f) return;
    /* chance por verificacao; a verificacao ocorre a cada 0,5 s */
    if (grnd(g) > 0.25f) return;
    V3 fw = g->scene.cam.fwd;
    V3 fh = v3norm(v3(fw.x, 0.0f, fw.z));
    V3 rt = v3(-fh.z, 0.0f, fh.x);
    float dist = 30.0f + 8.0f * grnd(g);
    float side = (grnd(g) * 2.0f - 1.0f) * 4.0f;
    V3 p = v3add(v3add(g->pos, v3mul(fh, dist)), v3mul(rt, side));
    if (fabsf(p.x) > 55.0f || fabsf(p.z) > 55.0f) return;
    if (sqrtf(p.x * p.x + p.z * p.z) < 16.0f) return;
    p.y = world_height(p.x, p.z);
    g->scene.figure.pos = p;
    g->scene.figure.active = 1;
    g->figure_target = p;
    g->figure_timer = 2.8f;
    g->figure_count++;
    g->scare_cd = SCARE_GAP;
    audio_trigger(&g->audio, SFX_DISTANT, 0.8f);
    audio_trigger(&g->audio, SFX_CREAK, 0.5f);
}

static void ev_phrase(Game *g) {
    if (!(g->flags & F_TOWER_VISITED) || (g->flags & F_PHRASE_HEARD)) return;
    if (g->clock_min < 110.0f || g->level != 0 || g->scare_cd > 0.0f) return;
    g->flags |= F_PHRASE_HEARD;
    g->scare_cd = SCARE_GAP;
    audio_trigger(&g->audio, SFX_STATIC, 0.55f);
    sub_push(g, "POSTO CORVO, VOCE JA ESTA NA TORRE. POSTO CORVO, VOCE JA ESTA NA TORRE.", 5.5f);
}

static void ev_final_call(Game *g) {
    if (g->flags & F_FINAL_CALL) return;
    if (!(g->flags & F_TOWER_VISITED) || g->figure_count < 2 || g->clock_min < 270.0f) return;
    g->flags |= F_FINAL_CALL;
    sub_push(g, "BASE PARA POSTO CORVO. A ESTRADA NAO ABRE ATE O AMANHECER. VOCE PRECISA DECIDIR O QUE FAZER COM O POSTO.", 6.0f);
    sub_push(g, "SUBA A TORRE E RESPONDA NO RADIO DA JANELA.", 4.0f);
}

static void events_update(Game *g) {
    ev_footprints(g);
    ev_self_door(g);
    ev_figure(g);
    ev_phrase(g);
    ev_final_call(g);
}

/* ---------- jogador ---------- */

static void update_player(Game *g, const Input *in, float dt) {
    float look = 2.1f * dt;
    if (in->held & IN_LOOK_L) g->yaw -= look;
    if (in->held & IN_LOOK_R) g->yaw += look;
    if (in->held & IN_LOOK_U) g->pitch += look * 0.8f;
    if (in->held & IN_LOOK_D) g->pitch -= look * 0.8f;
    g->pitch = clampf(g->pitch, -0.9f, 0.9f);

    float mf = 0.0f, mr = 0.0f;
    if (in->held & IN_UP) mf += 1.0f;
    if (in->held & IN_DOWN) mf -= 1.0f;
    if (in->held & IN_RIGHT) mr += 1.0f;
    if (in->held & IN_LEFT) mr -= 1.0f;
    V3 fwd = v3(sinf(g->yaw), 0.0f, cosf(g->yaw));
    V3 rgt = v3(cosf(g->yaw), 0.0f, -sinf(g->yaw));
    V3 dir = v3add(v3mul(fwd, mf), v3mul(rgt, mr));
    float moving = v3len(dir) > 0.01f ? 1.0f : 0.0f;
    float target = (in->held & IN_RUN) ? 3.6f : 2.2f;
    target *= moving;
    g->walk_speed = lerpf(g->walk_speed, target, clampf(dt * 8.0f, 0.0f, 1.0f));
    if (moving > 0.0f && v3len(dir) > 1e-4f) {
        dir = v3norm(dir);
        g->pos = v3add(g->pos, v3mul(dir, g->walk_speed * dt));
    }
    world_collide(&g->world, &g->pos, feet_y(g), g->level == 0);
    g->pos.y = feet_y(g);

    if (g->walk_speed > 0.2f) {
        g->bob_t += dt * g->walk_speed * 2.6f;
        if (g->level == 0) {
            g->step_acc += g->walk_speed * dt;
            float stride = (in->held & IN_RUN) ? 1.9f : 1.45f;
            if (g->step_acc >= stride) {
                g->step_acc -= stride;
                audio_trigger(&g->audio, SFX_STEP, 0.55f);
            }
        }
    }
}

/* ---------- atualizacao geral ---------- */

static void update_tension(Game *g) {
    float t = 0.04f + 0.12f * (float)g->figure_count + 0.25f * (g->clock_min / END_MIN);
    if (g->flags & F_PHRASE_HEARD) t += 0.08f;
    if (g->flags & F_DOOR_SELF) t += 0.08f;
    if (g->choice_goal == 3) t += 0.2f;
    g->tension = lerpf(g->tension, clampf(t, 0.0f, 0.85f), 0.02f);
}

static void update_scene(Game *g) {
    Scene *s = &g->scene;
    V3 eye = v3(g->pos.x, g->pos.y + 1.55f + 0.02f * sinf(g->bob_t), g->pos.z);
    render_camera_set(&s->cam, eye, g->yaw, g->pitch, HFOV, g->ren->w);

    s->lantern.pos = eye;
    s->lantern.radius = 16.0f;
    s->lantern.strength = 1.7f;
    s->lantern.on = g->lantern_on;

    s->cabin_lamp.pos = v3(LAMP_AX, 2.1f, LAMP_AZ);
    s->cabin_lamp.radius = 7.5f;
    s->cabin_lamp.strength = 2.4f;
    s->cabin_lamp.on = (g->flags & F_LAMP_ON) && (g->flags & F_GENERATOR_ON);

    s->tower_lamp.pos = v3(TOWER_X, TOWER_ROOM_Y + 1.4f, TOWER_Z);
    s->tower_lamp.radius = 9.0f;
    s->tower_lamp.strength = 2.4f;
    s->tower_lamp.on = (g->flags & F_TOWER_VISITED) != 0;

    float flick = 0.85f + 0.15f * sinf((float)g->frames_total * 0.21f);
    s->tower_glow = (g->flags & F_TOWER_VISITED) ? flick : 0.1f;
    s->footprints = (int)g->foot_reveal;
    s->draw_dist = 42.0f;

    /* penumbra da noite: lua fraca, ambiente baixo */
    s->sun_dir = v3norm(v3(-0.35f, 0.85f, -0.25f));
    s->sun_strength = 0.24f;
    s->ambient = 0.30f;
}

static void update_figure(Game *g, float dt) {
    if (!g->scene.figure.active) return;
    g->figure_timer -= dt;
    float t = 2.8f - g->figure_timer;
    g->scene.figure.alpha = clampf(sinf(3.14159f * t / 2.8f) * 0.9f, 0.0f, 0.9f);
    if (g->figure_timer <= 0.0f) {
        g->scene.figure.active = 0;
        g->scene.figure.alpha = 0.0f;
    }
}

static void update_clock(Game *g, float dt) {
    g->clock_min += CLOCK_RATE * dt;
    if (g->clock_min >= END_MIN && g->ending == ENDING_NONE && g->trans == TR_NONE) {
        begin_ending(g, ENDING_DAWN);
    }
}

static void update_walk_goal(Game *g) {
    if (g->choice_goal == 3 && g->ending == ENDING_NONE && g->trans == TR_NONE) {
        float dx = g->pos.x - g->figure_target.x, dz = g->pos.z - g->figure_target.z;
        if (dx * dx + dz * dz < 3.0f * 3.0f) {
            begin_ending(g, ENDING_WALK);
        }
    }
}

static void menu_update(Game *g, const Input *in) {
    if (in->pressed & IN_DOWN) g->menu_sel = (g->menu_sel + 1) % 3;
    if (in->pressed & IN_UP) g->menu_sel = (g->menu_sel + 2) % 3;
    if (in->pressed & (IN_ENTER | IN_USE)) {
        if (g->menu_sel == 0) {
            uint32_t seed = g->seed;
            Renderer *ren = g->ren;
            game_init(g, ren, seed);
            g->mode = GS_PLAY;
            g->fade = 1.0f;
            g->fade_dir = -1;
            sub_push(g, "O TURNO COMECA. VERIFIQUE O CAMINHAO ANTES DE ENTRAR.", 4.5f);
        } else if (g->menu_sel == 1) {
            g->mode = GS_CONTROLS;
        } else {
            g->mode = GS_ENDING;
            g->ending = ENDING_NONE;
            g->ended_timer = 99.0f;
        }
    }
}

void game_init(Game *g, Renderer *ren, uint32_t seed) {
    memset(g, 0, sizeof(*g));
    g->ren = ren;
    g->seed = seed;
    g->rng.s = seed ^ 0x51ED270Fu;
    world_init(&g->world, seed);
    audio_init(&g->audio, seed ^ 0xA5A5A5A5u);
    g->mode = GS_MENU;
    g->pos = v3(7.0f, 0.0f, 12.5f);
    g->pos.y = world_height(g->pos.x, g->pos.z);
    g->yaw = atan2f(-7.0f, -12.5f);
    g->pitch = -0.05f;
    g->level = 0;
    g->lantern_on = 1;
    g->fade = 0.0f;
    g->clock_min = 0.0f;
    g->ending = ENDING_NONE;
    update_scene(g);
}

void game_update(Game *g, const Input *in, float dt) {
    if (dt > 0.1f) dt = 0.1f;
    g->frames_total++;
    if (g->mode == GS_MENU) { menu_update(g, in); return; }
    if (g->mode == GS_CONTROLS) {
        if (in->pressed & (IN_BACK | IN_ENTER | IN_USE)) g->mode = GS_MENU;
        return;
    }
    if (g->mode == GS_ENDING) {
        g->ended_timer += dt;
        if (in->pressed & (IN_ENTER | IN_USE | IN_BACK)) g->mode = GS_MENU;
        return;
    }
    update_fade(g, dt);
    if (g->mode == GS_NOTE) {
        if (in->pressed & (IN_BACK | IN_USE | IN_ENTER)) g->mode = GS_PLAY;
        return;
    }
    if (g->mode == GS_MAP) {
        if (in->pressed & (IN_MAP | IN_BACK)) g->mode = GS_PLAY;
        return;
    }
    if (g->mode == GS_PAUSE) {
        if (in->pressed & IN_DOWN) g->pause_sel = (g->pause_sel + 1) % 2;
        if (in->pressed & IN_UP) g->pause_sel = (g->pause_sel + 1) % 2;
        if (in->pressed & (IN_BACK)) g->mode = GS_PLAY;
        if (in->pressed & (IN_ENTER | IN_USE)) {
            if (g->pause_sel == 0) g->mode = GS_PLAY;
            else g->mode = GS_MENU;
        }
        return;
    }
    if (g->mode == GS_CHOICE) {
        if (in->pressed & IN_OPT1) {
            g->choice_goal = 1;
            g->flags |= F_FINAL_CHOSEN;
            g->mode = GS_PLAY;
            sub_push(g, "ENTENDIDO. DESCA ATE O CAMINHAO E NAO OLHE PARA TRAS.", 4.5f);
        } else if (in->pressed & IN_OPT2) {
            g->choice_goal = 2;
            g->flags |= F_FINAL_CHOSEN;
            g->mode = GS_PLAY;
            start_transition(g, TR_TO_ENDING, ENDING_STAY);
        } else if (in->pressed & IN_OPT3) {
            g->choice_goal = 3;
            g->flags |= F_FINAL_CHOSEN;
            g->mode = GS_PLAY;
            sub_push(g, "A VOZ VEM DA LINHA DAS ARVORES. VA ATE ELA.", 4.5f);
        } else if (in->pressed & IN_BACK) {
            g->mode = GS_PLAY;
        }
        return;
    }

    /* modo PLAY */
    if (in->pressed & IN_MAP) { g->mode = GS_MAP; return; }
    if (in->pressed & IN_BACK) { g->mode = GS_PAUSE; g->pause_sel = 0; return; }
    if (g->trans != TR_NONE || g->fade > 0.0f) { update_scene(g); sub_update(g, dt); return; }

    if (in->pressed & IN_LANTERN) g->lantern_on = !g->lantern_on;
    if (in->pressed & IN_USE) try_interact(g);
    if (g->mode != GS_PLAY) return;  /* interacao pode abrir nota ou escolha */

    update_clock(g, dt);
    update_player(g, in, dt);
    update_figure(g, dt);
    update_walk_goal(g);

    if (g->flags & F_FOOTPRINTS) {
        if (g->foot_reveal < FOOT_MAX) g->foot_reveal += dt * 1.2f;
        if (g->foot_reveal > g->world.n_foot) g->foot_reveal = (float)g->world.n_foot;
    }

    g->scare_cd -= dt;
    if (g->scare_cd < 0.0f) g->scare_cd = 0.0f;
    g->event_timer -= dt;
    if (g->event_timer <= 0.0f) {
        g->event_timer = 0.5f;
        events_update(g);
    }

    /* voz da floresta, cada vez que o objetivo e caminhar ate a figura */
    if (g->choice_goal == 3 && g->ending == ENDING_NONE) {
        g->call_timer -= dt;
        if (g->call_timer <= 0.0f) {
            g->call_timer = 6.0f;
            sub_push(g, "TOMAS... VEM PRA CA.", 2.5f);
        }
    }

    sub_update(g, dt);
    update_tension(g);
    audio_set_wind(&g->audio, 0.4f + 0.2f * g->tension);
    audio_set_drone(&g->audio, g->tension * 0.6f);
    update_scene(g);
}

/* ---------- desenho ---------- */

static void draw_subtitles(Game *g) {
    if (g->sub_count == 0) return;
    Renderer *r = g->ren;
    char lines[6][64];
    int n = wrap_text(g->subs[0].text, 46, lines, 6);
    int hgt = n * 9 + 8;
    int y0 = r->h - hgt - 8;
    fill_rect(r, 8, y0, r->w - 8, r->h - 8, COL_PANEL);
    for (int i = 0; i < n; i++) {
        font_draw(r->color, r->w, r->h, 14, y0 + 5 + i * 9, lines[i], COL_TEXT);
    }
}

static void draw_note(Game *g) {
    Renderer *r = g->ren;
    char lines[24][64];
    int n = wrap_text(g->note_body, 44, lines, 24);
    int hgt = 26 + n * 9 + 14;
    int y0 = (r->h - hgt) / 2;
    if (y0 < 4) y0 = 4;
    fill_rect(r, 18, y0, r->w - 18, y0 + hgt, rgb(230, 224, 200));
    font_draw(r->color, r->w, r->h, 28, y0 + 8, g->note_title, COL_ACCENT);
    for (int i = 0; i < n; i++) {
        font_draw(r->color, r->w, r->h, 28, y0 + 22 + i * 9, lines[i], 0x2A2620);
    }
    font_draw(r->color, r->w, r->h, 28, y0 + hgt - 12, "ENTER PARA FECHAR", 0x6A5A40);
}

static void draw_choice(Game *g) {
    Renderer *r = g->ren;
    int y0 = 40;
    fill_rect(r, 14, y0, r->w - 14, y0 + 104, COL_PANEL);
    font_draw(r->color, r->w, r->h, 24, y0 + 10, "BASE: O QUE VOCE FAZ COM O POSTO?", COL_TEXT);
    font_draw(r->color, r->w, r->h, 24, y0 + 36, "1  DESCER E ENTREGAR O POSTO", COL_TEXT);
    font_draw(r->color, r->w, r->h, 24, y0 + 56, "2  FICAR NA TORRE ATE O AMANHECER", COL_TEXT);
    font_draw(r->color, r->w, r->h, 24, y0 + 76, "3  RESPONDER AO CHAMADO DA FLORESTA", COL_TEXT);
}

static void map_point(const Renderer *r, float wx, float wz, int *px, int *py) {
    const float cx = -23.0f, cz = -17.0f, k = 2.6f;
    *px = (int)(r->w * 0.5f + (wx - cx) * k);
    *py = (int)(r->h * 0.5f + (wz - cz) * k);
}

static void map_line(Renderer *r, float ax, float az, float bx, float bz, uint32_t col) {
    int x0, y0, x1, y1;
    map_point(r, ax, az, &x0, &y0);
    map_point(r, bx, bz, &x1, &y1);
    int steps = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0);
    for (int i = 0; i <= steps; i++) {
        int x = x0 + (x1 - x0) * i / (steps ? steps : 1);
        int y = y0 + (y1 - y0) * i / (steps ? steps : 1);
        if (x >= 0 && y >= 0 && x < r->w && y < r->h) r->color[y * r->w + x] = col;
        if (x + 1 >= 0 && y >= 0 && x + 1 < r->w && y < r->h) r->color[y * r->w + x + 1] = col;
    }
}

static void draw_map(Game *g) {
    Renderer *r = g->ren;
    fill_rect(r, 0, 0, r->w, r->h, rgb(8, 10, 12));
    /* estrada: polilinha da cabana ate a entrada da floresta */
    for (int i = 0; i < 3; i++) {
        map_line(r, ROAD_PTS_X[i], ROAD_PTS_Z[i], ROAD_PTS_X[i + 1], ROAD_PTS_Z[i + 1], rgb(120, 98, 68));
    }
    int px, py;
    map_point(r, CABIN_X, CABIN_Z, &px, &py);
    fill_rect(r, px - 3, py - 2, px + 3, py + 2, rgb(170, 120, 75));
    font_draw(r->color, r->w, r->h, px + 6, py - 3, "CABANA", COL_TEXT);
    map_point(r, TOWER_X, TOWER_Z, &px, &py);
    fill_rect(r, px - 2, py - 2, px + 2, py + 2, rgb(200, 90, 60));
    font_draw(r->color, r->w, r->h, px + 6, py - 3, "TORRE", COL_TEXT);
    map_point(r, TRUCK_MAP_X, TRUCK_MAP_Z, &px, &py);
    fill_rect(r, px - 2, py - 1, px + 2, py + 1, rgb(140, 110, 90));
    /* posicao do jogador */
    map_point(r, g->pos.x, g->pos.z, &px, &py);
    fill_rect(r, px - 2, py - 2, px + 2, py + 2, rgb(240, 240, 220));
    font_draw(r->color, r->w, r->h, px + 5, py - 3, "VOCE", COL_TEXT);
    font_draw(r->color, r->w, r->h, 8, r->h - 14, "MAPA", COL_DIM);
}

static void draw_menu(Game *g) {
    Renderer *r = g->ren;
    render_clear(r, rgb(6, 8, 10));
    const char *title = "POSTO CORVO";
    int tw = text_width_scaled(title, 2);
    draw_text_scaled(r, (r->w - tw) / 2, 36, title, COL_TEXT, 2);
    const char *items[3] = { "INICIAR TURNO", "CONTROLES", "SAIR" };
    for (int i = 0; i < 3; i++) {
        uint32_t c = i == g->menu_sel ? COL_ACCENT : COL_DIM;
        int w = font_width(items[i]);
        font_draw(r->color, r->w, r->h, (r->w - w) / 2, 96 + i * 18, items[i], c);
    }
    font_draw(r->color, r->w, r->h, 8, r->h - 12, "SETAS PARA ESCOLHER, ENTER PARA CONFIRMAR", COL_DIM);
}

static void draw_controls(Game *g) {
    Renderer *r = g->ren;
    render_clear(r, rgb(6, 8, 10));
    const char *lines[] = {
        "CONTROLES",
        "",
        "WASD  ANDAR",
        "SETAS OLHAR",
        "SHIFT CORRER",
        "E  INTERAGIR",
        "F  LANTERNA",
        "M  MAPA",
        "ESC VOLTAR AO MENU",
        "",
        "ENTER OU ESC PARA VOLTAR"
    };
    for (int i = 0; i < (int)(sizeof(lines) / sizeof(lines[0])); i++) {
        font_draw(r->color, r->w, r->h, 20, 14 + i * 13, lines[i], i == 0 ? COL_ACCENT : COL_TEXT);
    }
    (void)g;
}

static void draw_ending(Game *g) {
    Renderer *r = g->ren;
    render_clear(r, rgb(0, 0, 0));
    int idx = g->ending >= ENDING_DESCEND && g->ending <= ENDING_DAWN ? (int)g->ending : 4;
    float fade_in = clampf(g->ended_timer / 1.5f, 0.0f, 1.0f);
    uint32_t tc = color_mix(0x000000, COL_ACCENT, fade_in);
    uint32_t bc = color_mix(0x000000, COL_TEXT, fade_in);
    char lines[24][64];
    int n = wrap_text(TXT_ENDING_BODY[idx], 44, lines, 24);
    font_draw(r->color, r->w, r->h, 20, 26, TXT_ENDING_TITLE[idx], tc);
    for (int i = 0; i < n; i++) {
        font_draw(r->color, r->w, r->h, 20, 52 + i * 10, lines[i], bc);
    }
    if (fade_in >= 1.0f) {
        font_draw(r->color, r->w, r->h, 20, r->h - 14, "ENTER PARA VOLTAR AO MENU", COL_DIM);
    }
}

static void draw_scene_frame(Game *g, uint32_t frame) {
    Renderer *r = g->ren;
    /* ambiente: noite, nevoa escura */
    r->fog_color = rgb(14, 18, 24);
    r->fog_near = 14.0f;
    r->fog_far = 46.0f;
    render_clear(r, rgb(16, 20, 26));
    world_draw(&g->world, r, &g->scene);
    render_postprocess(r, frame, 3);
}

static void draw_pause(Game *g) {
    Renderer *r = g->ren;
    fill_rect(r, 96, 60, r->w - 96, 140, COL_PANEL);
    font_draw(r->color, r->w, r->h, 116, 74, "PAUSA", COL_ACCENT);
    font_draw(r->color, r->w, r->h, 116, 98, g->pause_sel == 0 ? "> CONTINUAR" : "  CONTINUAR", COL_TEXT);
    font_draw(r->color, r->w, r->h, 116, 116, g->pause_sel == 1 ? "> SAIR DO TURNO" : "  SAIR DO TURNO", COL_TEXT);
}

void game_render(Game *g, uint32_t frame) {
    Renderer *r = g->ren;
    if (g->mode == GS_MENU) { draw_menu(g); render_postprocess(r, frame, 2); return; }
    if (g->mode == GS_CONTROLS) { draw_controls(g); render_postprocess(r, frame, 2); return; }
    if (g->mode == GS_ENDING) { draw_ending(g); return; }
    if (g->mode == GS_MAP) { draw_map(g); return; }
    if (g->mode == GS_PAUSE) {
        draw_scene_frame(g, frame);
        draw_pause(g);
        return;
    }

    draw_scene_frame(g, frame);

    if (g->mode == GS_NOTE) draw_note(g);
    if (g->mode == GS_CHOICE) draw_choice(g);
    if (g->mode != GS_NOTE && g->mode != GS_CHOICE) draw_subtitles(g);

    if (g->fade > 0.0f) {
        for (int i = 0; i < r->w * r->h; i++) r->color[i] = color_mix(r->color[i], 0x000000, g->fade);
    }
}

int game_wants_quit(const Game *g) {
    return g->mode == GS_ENDING && g->ended_timer >= 99.0f;
}

void game_clock_text(const Game *g, char *buf, int n) {
    int m = ((int)(21 * 60 + g->clock_min)) % (24 * 60);
    snprintf(buf, (size_t)n, "%02d:%02d", m / 60, m % 60);
}

int game_has(const Game *g, unsigned flag) { return (g->flags & flag) != 0; }
int game_door_open(const Game *g) { return g->world.door_open; }

void game_debug_pose(Game *g, float x, float z, float yaw, float pitch, int level) {
    g->level = level ? 1 : 0;
    g->pos = v3(x, 0.0f, z);
    g->pos.y = feet_y(g);
    g->yaw = yaw;
    g->pitch = pitch;
    update_scene(g);
}

void game_debug_flags(Game *g, unsigned flags) { g->flags = flags; }

void game_debug_clock(Game *g, float minutes) { g->clock_min = minutes; }

void game_debug_settle(Game *g) {
    g->fade = 0.0f;
    g->fade_dir = 0;
    g->trans = TR_NONE;
    g->mode = GS_PLAY;
    update_scene(g);
}
