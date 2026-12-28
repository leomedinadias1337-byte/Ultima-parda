#include "scenes.h"
#include "chars.h"

#include <string.h>

static const char *BG_NOMES[BG_COUNT] = {
    "vazio", "radio", "corredor", "lab", "secretaria", "portao", "cantina"
};

int bg_by_name(const char *nome) {
    for (int i = 0; i < BG_COUNT; i++)
        if (!strcmp(BG_NOMES[i], nome)) return i;
    return -1;
}

static void bg_radio(Canvas *c) {
    gfx_clear(c, 0x1B2730);
    gfx_rect(c, 0, 150, SCR_W, 50, 0x10181E);
    gfx_rect(c, 20, 26, 40, 50, 0x3B4F5C);
    gfx_rect(c, 26, 32, 28, 4, 0x8FB4C4);
    gfx_rect(c, 26, 42, 20, 2, 0x6F8E9C);
    gfx_rect(c, 40, 118, 240, 18, 0x2A3A44);
    gfx_rect(c, 60, 92, 56, 28, 0x0E2A22);
    for (int x = 0; x < 52; x++)
        gfx_rect(c, 62 + x, 104 + ((x / 6) % 2) * 4 - 2, 1, 1, 0x52D6A0);
    gfx_rect(c, 158, 96, 4, 22, 0x6B7B84);
    gfx_ellipse(c, 160, 94, 4, 4, 0x8E9DA6);
    gfx_ellipse(c, 282, 34, 7, 7, 0x7A1C1C);
    gfx_ellipse(c, 282, 34, 4, 4, 0xD03030);
    gfx_rect(c, 232, 60, 60, 40, 0x243038);
    for (int i = 0; i < 4; i++) gfx_rect(c, 236 + i * 14, 66, 10, 30, 0x3E5560);
}

static void bg_corredor(Canvas *c) {
    gfx_clear(c, 0x1F2A30);
    gfx_rect(c, 0, 150, SCR_W, 50, 0x27323A);
    gfx_rect(c, 110, 14, 100, 4, 0xE8F0F4);
    for (int i = 0; i < 4; i++) {
        gfx_rect(c, 6 + i * 18, 52, 14, 96, 0x2F4A5A);
        gfx_rect(c, 300 - i * 18, 52, 14, 96, 0x2F4A5A);
        gfx_rect(c, 6 + i * 18 + 6, 92, 2, 2, 0x8FA6B2);
        gfx_rect(c, 300 - i * 18 + 6, 92, 2, 2, 0x8FA6B2);
    }
    gfx_rect(c, 136, 66, 48, 84, 0x101820);
    gfx_rect(c, 140, 96, 2, 2, 0xD8B040);
}

static void bg_lab(Canvas *c) {
    gfx_clear(c, 0x1C2B2E);
    gfx_rect(c, 0, 130, SCR_W, 70, 0x2A3538);
    gfx_rect(c, 0, 116, SCR_W, 14, 0x3B4A4F);
    gfx_rect(c, 226, 22, 88, 84, 0x5C7078);
    gfx_rect(c, 232, 28, 76, 72, 0x0F171A);
    gfx_rect(c, 16, 60, 60, 4, 0x6F8288);
    for (int i = 0; i < 4; i++) gfx_rect(c, 20 + i * 14, 44, 8, 16, 0x8FB0B8);
    gfx_ellipse(c, 60, 106, 6, 6, 0x3E9E8A);
    gfx_ellipse(c, 84, 108, 5, 5, 0xA0C8D8);
    gfx_ellipse(c, 200, 104, 6, 7, 0xD08A3A);
    gfx_rect(c, 0, 60, 3, 80, 0xD8B040);
    gfx_rect(c, 120, 60, 80, 2, 0x44565C);
}

static void bg_secretaria(Canvas *c) {
    gfx_clear(c, 0x2A2F38);
    gfx_rect(c, 0, 146, SCR_W, 54, 0x3A3530);
    gfx_rect(c, 30, 120, 260, 14, 0x5A4A3A);
    gfx_rect(c, 30, 30, 50, 60, 0x4A3F30);
    gfx_rect(c, 36, 36, 38, 48, 0x6A6A74);
    gfx_rect(c, 120, 30, 60, 70, 0x9AA6B0);
    for (int i = 0; i < 6; i++) gfx_rect(c, 120, 34 + i * 11, 60, 1, 0x6F7B85);
    gfx_rect(c, 200, 40, 90, 4, 0x5A4A3A);
    for (int i = 0; i < 5; i++) gfx_rect(c, 204 + i * 16, 22, 12, 18, 0xB8A070);
    gfx_rect(c, 250, 104, 20, 16, 0x222A30);
}

static void bg_portao(Canvas *c) {
    gfx_clear(c, 0x0C1420);
    gfx_ellipse(c, 270, 30, 10, 10, 0xE8ECF0);
    gfx_rect(c, 0, 150, SCR_W, 50, 0x18222A);
    gfx_rect(c, 20, 90, 70, 60, 0x26323C);
    gfx_rect(c, 32, 102, 16, 14, 0xFFD27A);
    for (int i = 0; i < 9; i++) gfx_rect(c, 110 + i * 11, 70, 2, 80, 0x4A5A66);
    gfx_rect(c, 110, 70, 100, 2, 0x4A5A66);
    gfx_rect(c, 240, 40, 3, 110, 0x2A3640);
    gfx_ellipse(c, 241, 40, 5, 4, 0xF0E0A0);
}

static void bg_cantina(Canvas *c) {
    gfx_clear(c, 0x2B2A30);
    gfx_rect(c, 0, 150, SCR_W, 50, 0x1E1D22);
    gfx_rect(c, 0, 100, SCR_W, 20, 0x5B4A40);
    gfx_ellipse(c, 80, 30, 5, 4, 0xF2C86B);
    gfx_ellipse(c, 220, 30, 5, 4, 0xF2C86B);
    gfx_rect(c, 80, 0, 1, 26, 0x6A6A70);
    gfx_rect(c, 220, 0, 1, 26, 0x6A6A70);
    gfx_rect(c, 40, 130, 60, 6, 0x6A4E3E);
    gfx_rect(c, 180, 130, 60, 6, 0x6A4E3E);
    gfx_rect(c, 52, 136, 4, 14, 0x4A3A30);
    gfx_rect(c, 204, 136, 4, 14, 0x4A3A30);
}

void scene_draw_bg(Canvas *c, int bg) {
    switch (bg) {
    case BG_RADIO: bg_radio(c); break;
    case BG_CORREDOR: bg_corredor(c); break;
    case BG_LAB: bg_lab(c); break;
    case BG_SECRETARIA: bg_secretaria(c); break;
    case BG_PORTAO: bg_portao(c); break;
    case BG_CANTINA: bg_cantina(c); break;
    default: gfx_clear(c, 0x101418); break;
    }
}

void scene_draw_char(Canvas *c, int cx, int by, int who, int ex, int dim) {
    const CharInfo *ci = &CHARS[who];
    const uint32_t escuro = 0x1A1A1A;
    gfx_rect(c, cx - 27, by - 46, 54, 48, ci->roupa);
    if (ci->acess == 3) gfx_rect(c, cx - 1, by - 46, 2, 46, ci->detalhe);
    gfx_rect(c, cx - 5, by - 56, 10, 12, ci->pele);
    gfx_ellipse(c, cx, by - 68, 17, 19, ci->cabelo);
    gfx_ellipse(c, cx, by - 66, 13, 16, ci->pele);
    if (ci->acess == 2) gfx_rect(c, cx - 15, by - 84, 30, 6, ci->detalhe);
    if (ex == EX_IRRITADA) {
        gfx_line(c, cx - 8, by - 74, cx - 3, by - 71, ci->cabelo);
        gfx_line(c, cx + 8, by - 74, cx + 3, by - 71, ci->cabelo);
    } else {
        gfx_rect(c, cx - 8, by - 72, 6, 1, ci->cabelo);
        gfx_rect(c, cx + 2, by - 72, 6, 1, ci->cabelo);
    }
    if (ex == EX_ASSUSTADA) {
        gfx_rect(c, cx - 7, by - 68, 4, 3, escuro);
        gfx_rect(c, cx + 4, by - 68, 4, 3, escuro);
    } else {
        gfx_rect(c, cx - 7, by - 68, 3, 2, escuro);
        gfx_rect(c, cx + 4, by - 68, 3, 2, escuro);
    }
    if (ci->acess == 1) {
        gfx_frame(c, cx - 10, by - 70, 9, 6, 0x9AA8B0);
        gfx_frame(c, cx + 2, by - 70, 9, 6, 0x9AA8B0);
    }
    if (ex == EX_NERVOSA) gfx_rect(c, cx + 12, by - 70, 2, 3, 0x7FC8E8);
    if (ex == EX_FELIZ) {
        gfx_rect(c, cx - 4, by - 59, 8, 1, 0x7A3A3A);
        gfx_rect(c, cx - 5, by - 60, 1, 1, 0x7A3A3A);
        gfx_rect(c, cx + 4, by - 60, 1, 1, 0x7A3A3A);
    } else if (ex == EX_TRISTE) {
        gfx_rect(c, cx - 4, by - 58, 8, 1, 0x7A3A3A);
        gfx_rect(c, cx - 5, by - 57, 1, 1, 0x7A3A3A);
        gfx_rect(c, cx + 4, by - 57, 1, 1, 0x7A3A3A);
    } else if (ex == EX_ASSUSTADA) {
        gfx_rect(c, cx - 2, by - 59, 4, 4, 0x3A1010);
    } else {
        gfx_rect(c, cx - 3, by - 58, 6, 1, 0x7A3A3A);
    }
    if (dim) gfx_darken(c, cx - 30, by - 92, 60, 94, 110);
}
