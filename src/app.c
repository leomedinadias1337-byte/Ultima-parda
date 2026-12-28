#include <stdio.h>
#include <string.h>
#include "app.h"
#include "game.h"
#include "cabin.h"
#include "audio.h"

static Game G;
static CabinView CV;
static uint32_t FB[APP_W * APP_H];

void app_init(uint32_t seed) {
    game_init(&G, seed);
    audio_init(seed);
}

void app_frame(const Input* in, float dt) {
    game_frame(&G, in, dt);
    game_cabin_view(&G, &CV);
    cabin_render(FB, APP_W, APP_H, &CV);
    int id;
    while ((id = game_pop_sfx(&G)) >= 0) audio_play(id);
}

const uint32_t* app_fb(void) { return FB; }
void app_audio(int16_t* out, int n) { audio_render(out, n); }

int app_take_save(uint8_t* buf, int cap) {
    if (!G.dirty) return 0;
    G.dirty = 0;
    return game_save_bytes(&G, buf, cap);
}

int app_wants_load(void) {
    int w = G.wantLoad;
    G.wantLoad = 0;
    return w;
}

void app_load(const uint8_t* buf, int len) {
    if (len <= 0 || game_load_bytes(&G, buf, len) != 0) {
        game_set_notice(&G, "Nenhum progresso salvo.");
        return;
    }
    G.dirty = 0;
}

int app_wants_quit(void) { return G.wantQuit; }

int app_describe(char* out, int cap) {
    char tmp[600];
    int p = 0;
    const char* modes[] = {"menu", "cabine", "rádio", "mapa", "painel", "fim"};
    p += snprintf(out + p, cap - p, "[modo: %s]\n", modes[G.mode]);
    if (G.mode == MODE_MENU) {
        for (int i = 0; i < 4; i++)
            p += snprintf(out + p, cap - p, "%s%s\n", i == G.menuSel ? "> " : "  ", GAME_MENU[i]);
    }
    if (G.mode == MODE_OVER) {
        p += snprintf(out + p, cap - p, "%s\n%s\n", G.overTitle, G.overSub);
    }
    if (G.mode == MODE_CABIN || G.mode == MODE_RADIO || G.mode == MODE_MAP || G.mode == MODE_PANEL) {
        game_hud(&G, tmp, sizeof tmp);
        p += snprintf(out + p, cap - p, "HUD: %s\n", tmp);
    }
    if (G.mode == MODE_CABIN && G.hov >= 0) {
        game_hover_label(&G, tmp, sizeof tmp);
        p += snprintf(out + p, cap - p, "%s\n", tmp);
    }
    RadioView rv;
    if (game_radio_view(&G, &rv)) {
        p += snprintf(out + p, cap - p, "%s\n%s\n", rv.head, rv.text);
        if (rv.q[0]) p += snprintf(out + p, cap - p, "%s\n", rv.q);
        for (int i = 0; i < rv.nopts; i++)
            p += snprintf(out + p, cap - p, "%s%s\n", i == rv.sel ? "> " : "  ", rv.opts[i]);
        if (rv.timer[0]) p += snprintf(out + p, cap - p, "%s\n", rv.timer);
        if (rv.res[0]) p += snprintf(out + p, cap - p, "%s\n", rv.res);
        p += snprintf(out + p, cap - p, "[%s]\n", rv.hint);
    }
    if (G.mode == MODE_MAP) {
        p += snprintf(out + p, cap - p, "MAPA DA CIDADE\n");
        for (int r = 0; r < 4; r++) {
            for (int c = 0; c < 3; c++) {
                int node = game_map_cell(&G, r, c);
                if (node < 0) { p += snprintf(out + p, cap - p, "%-16s", "."); continue; }
                int f = game_cell_flags(&G, node);
                p += snprintf(out + p, cap - p, "%s%s%s%s%s",
                              (f & CELL_HERE) ? "*" : "", (f & CELL_SEL) ? "[" : "",
                              NODES[node].name, (f & CELL_SEL) ? "]" : "",
                              (f & CELL_BLK) ? " (bloq.)" : (f & CELL_EMERG) ? " (!)" : "");
                p += snprintf(out + p, cap - p, " | ");
            }
            p += snprintf(out + p, cap - p, "\n");
        }
        game_map_info(&G, tmp, sizeof tmp);
        p += snprintf(out + p, cap - p, "%s\n", tmp);
    }
    if (G.mode == MODE_PANEL) {
        p += snprintf(out + p, cap - p, "%s\n%s\n", G.panelTitle, G.panelBody);
    }
    if (G.msgT > 0 && G.msg[0]) p += snprintf(out + p, cap - p, "MSG: %s\n", G.msg);
    if (G.noticeT > 0 && G.notice[0]) p += snprintf(out + p, cap - p, "AVISO: %s\n", G.notice);
    return p;
}
