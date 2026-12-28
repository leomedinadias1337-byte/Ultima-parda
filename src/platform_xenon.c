/* Backend Xbox 360 (libXenon).
   Video: le o bloco de display do Xenos, converte 0x00RRGGBB para o mosaico de 32x32 do
   scanout e amplia por inteiro com bordas pretas. Texto (menu, radio, mapa, HUD) e desenhado
   por cima com a fonte 6x12 (Latin-1) e vem de app_describe().
   Controle: quatro controles do libXenon; qualquer um serve.
   Audio: 48 kHz estereo, little endian, ja convertido por audio_out.c.
   Persistencia: a memoria do console guarda o ultimo progresso enquanto estiver ligado. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xenos/xenos.h>
#include <ppc/cache.h>
#include <console/console.h>
#include <input/input.h>
#include <usb/usbmain.h>
#include <xenon_sound/sound.h>
#include <xenon_soc/xenon_power.h>
#include <ppc/timebase.h>
#include "app.h"
#include "audio_out.h"
#include "input.h"
#include "font.h"

#define FRAME_SAMPLES (22050 / 60 + 1)
#define FRAME_BYTES (4 * (48000 / 60 + 4))
#define TXT_COLS 52                          /* colunas de texto: 52 * 6 px = 312 px */
#define TXT_ROWS 19                          /* linhas: 19 * 12 px = 228 px */

struct xenon_display_info {
    uint32_t unknown1[4];
    uint32_t base;
    uint32_t unknown2[8];
    uint32_t width;
    uint32_t height;
} __attribute__((packed));

static uint32_t *scanout;                    /* framebuffer de video, enderecado com 0x80000000 */
static int dw, dh, pad_w;                    /* tamanho do scanout; largura alinhada a 32 */
static int oy_, sc_;                         /* deslocamento vertical e escala inteira */
static int video_ok;

static Input IN;
static uint32_t prev_raw;
static int16_t mono[FRAME_SAMPLES];
static uint8_t stereo[FRAME_BYTES];
static Resampler rs;
static uint8_t save_buf[4096];
static int save_len;                         /* progresso guardado em memoria */
static uint32_t work[APP_W * APP_H];         /* copia do quadro com o texto por cima */
static char txt[2048];

/* ---------- tempo ---------- */
static double now_s(void) {
    static uint64_t t0;
    if (!t0) t0 = mftb();
    return (double)tb_diff_usec(mftb(), t0) / 1000000.0;
}

/* ---------- video ---------- */
static int video_open(void) {
    xenon_make_it_faster(XENON_SPEED_FULL);
    xenos_init(VIDEO_MODE_AUTO);
    console_init();
    usb_init();
    usb_do_poll();
    xenon_sound_init();
    struct xenon_display_info *di = (struct xenon_display_info *)0xec806100ULL;
    if (!di || !di->base || !di->width || !di->height) {
        printf("SINAL PERDIDO: informacao de video indisponivel.\n");
        return 0;
    }
    scanout = (uint32_t *)(uintptr_t)(di->base | 0x80000000u);
    dw = (int)di->width;
    dh = (int)di->height;
    pad_w = ((dw + 31) >> 5) << 5;
    int sc = dw / APP_W;
    if (dh / APP_H < sc) sc = dh / APP_H;
    sc_ = sc < 1 ? 1 : sc;
    oy_ = (dh - APP_H * sc_) / 2;
    return 1;
}

static uint32_t xtile[4096];
static void build_tiles(void) {
    for (int x = 0; x < dw && x < 4096; x++)
        xtile[x] = (uint32_t)(((x >> 5) << 10) + (x & 3) + (((x & 31) >> 2) << 3));
}

static void present(const uint32_t *px) {
    static uint32_t line[1920] __attribute__((aligned(128)));
    int ox = (dw - APP_W * sc_) / 2;
    for (int y = 0; y < dh; y++) {
        int sy = (y - oy_) / sc_;
        int black = (y < oy_) || (sy >= APP_H);
        const uint32_t *src = black ? NULL : px + (size_t)sy * APP_W;
        for (int x = 0; x < dw && x < 1920; x++) {
            int sx = (x - ox) / sc_;
            uint32_t c = (black || x < ox || sx >= APP_W) ? 0 : src[sx];
            /* 0x00RRGGBB -> formato do scanout, igual ao projeto de referencia */
            line[x] = (c << 24) | ((c & 0xff00u) << 8) | ((c >> 8) & 0xff00u);
        }
        uint32_t base = (uint32_t)((y >> 5) * 32 * pad_w + ((y & 1) << 2) + (((y & 31) >> 1) << 6));
        uint32_t flip = (uint32_t)((y & 8) << 2);
        for (int x = 0; x < dw && x < 1920; x++) scanout[base + (xtile[x] ^ flip)] = line[x];
    }
    memdcbst(scanout, (size_t)pad_w * (size_t)dh * 4u);
}

/* ---------- texto por cima do quadro ---------- */
static int utf8_next(const char **p) {
    const unsigned char *s = (const unsigned char *)*p;
    int cp;
    if (s[0] < 0x80) { cp = s[0]; *p += 1; }
    else if ((s[0] & 0xE0) == 0xC0 && s[1]) { cp = ((s[0] & 0x1F) << 6) | (s[1] & 0x3F); *p += 2; }
    else { cp = '?'; *p += 1; }
    return cp;
}

static void glyph(int x, int y, int cp, uint32_t col) {
    if (cp < FONT_FIRST || cp >= FONT_FIRST + FONT_COUNT) cp = '?';
    const uint8_t *g = FONT_GLYPHS[cp - FONT_FIRST];
    for (int r = 0; r < FONT_H; r++) {
        int py = y + r;
        if (py < 0 || py >= APP_H) continue;
        for (int c = 0; c < FONT_W; c++) {
            int px = x + c;
            if (px < 0 || px >= APP_W) continue;
            if (g[r] & (0x20 >> c)) work[py * APP_W + px] = col;
        }
    }
}

/* Quebra o texto de app_describe em linhas e escreve sobre um painel preto. */
static void draw_overlay(void) {
    int n = app_describe(txt, sizeof txt);
    if (n <= 0) return;
    int row = 0, col = 0;
    const char *p = txt;
    while (*p && row < TXT_ROWS) {
        if (*p == '\n') { p++; row++; col = 0; continue; }
        if (col >= TXT_COLS) { row++; col = 0; if (row >= TXT_ROWS) break; }
        int cp = utf8_next(&p);
        glyph(col * FONT_W, row * FONT_H + 2, cp, 0xFFE8D8);
        col++;
    }
    /* painel de fundo: escurece a area ocupada pelo texto para ler bem */
    int used = row + (col > 0 ? 1 : 0);
    if (used > TXT_ROWS) used = TXT_ROWS;
    for (int y = 0; y < used * FONT_H && y < APP_H; y++)
        for (int x = 0; x < APP_W; x++) {
            uint32_t c = work[y * APP_W + x];
            work[y * APP_W + x] = (c >> 2) & 0x3F3F3F;   /* 25% do brilho original */
        }
}

/* ---------- controle ---------- */
static void pad_poll(void) {
    struct controller_data_s pad;
    memset(&pad, 0, sizeof pad);
    usb_do_poll();
    for (int i = 0; i < 4; i++) {
        struct controller_data_s c;
        memset(&c, 0, sizeof c);
        get_controller_data(&c, i);
        if (abs(c.s1_x) > abs(pad.s1_x)) pad.s1_x = c.s1_x;
        if (abs(c.s1_y) > abs(pad.s1_y)) pad.s1_y = c.s1_y;
        if (abs(c.s2_x) > abs(pad.s2_x)) pad.s2_x = c.s2_x;
        if (abs(c.s2_y) > abs(pad.s2_y)) pad.s2_y = c.s2_y;
        pad.a |= c.a; pad.b |= c.b; pad.x |= c.x; pad.y |= c.y;
        pad.lb |= c.lb; pad.rb |= c.rb; pad.start |= c.start; pad.back |= c.back;
        pad.up |= c.up; pad.down |= c.down; pad.left |= c.left; pad.right |= c.right;
    }
    /* monta o formato XINPUT que input.c ja entende */
    uint32_t raw = 0;
    if (pad.up) raw |= 0x0001;
    if (pad.down) raw |= 0x0002;
    if (pad.left) raw |= 0x0004;
    if (pad.right) raw |= 0x0008;
    if (pad.start) raw |= 0x0010;
    if (pad.back) raw |= 0x0020;
    if (pad.lb) raw |= 0x0100;
    if (pad.rb) raw |= 0x0200;
    if (pad.a) raw |= 0x1000;
    if (pad.b) raw |= 0x2000;
    if (pad.x) raw |= 0x4000;
    if (pad.y) raw |= 0x8000;
    input_from_pad(&IN, raw, prev_raw, pad.s1_x, pad.s1_y, pad.s2_x, pad.s2_y);
    prev_raw = raw;
}

/* ---------- laço principal ---------- */
int main(void) {
    if (!video_open()) return 1;
    build_tiles();
    resampler_reset(&rs);
    app_init(0x5E1A1u);
    memset(&IN, 0, sizeof IN);

    const double frame = 1.0 / 60.0;
    double next = now_s();
    while (!app_wants_quit()) {
        pad_poll();
        app_frame(&IN, (float)frame);

        /* quadro com texto por cima, sem alterar o framebuffer do jogo */
        memcpy(work, app_fb(), sizeof work);
        draw_overlay();
        present(work);

        app_audio(mono, FRAME_SAMPLES);
        int nb = resampler_run(&rs, mono, FRAME_SAMPLES, stereo, FRAME_BYTES);
        if (nb > 0 && xenon_sound_get_unplayed() < 32768)
            xenon_sound_submit(stereo, nb);     /* bytes LE, sem troca extra */

        int ns = app_take_save(save_buf, sizeof save_buf);
        if (ns > 0) { save_len = ns; }
        if (app_wants_load()) app_load(save_buf, save_len);

        /* espera o proximo quadro de 1/60 s */
        next += frame;
        double wait = next - now_s();
        if (wait < 0) next = now_s();          /* atrasou: nao acumula */
        while (now_s() < next) usb_do_poll();
    }
    return 0;
}
