/* Backend Xbox 360 (libXenon) para platform.h.
   Video: le o bloco de display do Xenos, converte 0xRRGGBB para o formato em mosaico do
   scanout e amplia com vizinho mais proximo (320x200 centralizado, com bordas pretas).
   Controle: os quatro controles do libXenon, qualquer um serve.
   Audio: 22050 Hz mono s16 do jogo, reamostrado para 48 kHz estereo, bytes em little endian. */
#include "platform.h"
#include <xenos/xenos.h>
#include <ppc/cache.h>
#include <console/console.h>
#include <input/input.h>
#include <usb/usbmain.h>
#include <xenon_sound/sound.h>
#include <xenon_soc/xenon_power.h>
#include <ppc/timebase.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct xenon_display_info {
    uint32_t unknown1[4];
    uint32_t base;
    uint32_t unknown2[8];
    uint32_t width;
    uint32_t height;
} __attribute__((packed));

static uint32_t *fb_scanout;         /* framebuffer de video, endereco fisico com 0x80000000 */
static int dw, dh, pad_w;            /* tamanho do scanout e largura alinhada a tiles de 32 */
static bool open_ok;
static int oy_, sc_;                 /* deslocamento vertical e escala inteira da imagem */

/* ---------- tempo ---------- */
double platform_now(void) {
    static uint64_t start;
    if (!start) start = mftb();
    return (double)tb_diff_usec(mftb(), start) / 1000000.0;
}

void platform_sleep(double seconds) {
    if (seconds <= 0.0) return;
    double until = platform_now() + seconds;
    while (platform_now() < until) usb_do_poll();   /* espera ocupada, mantendo o USB vivo */
}

/* ---------- video ---------- */
int platform_open(const char *title, int w, int h, int scale) {
    (void)title; (void)w; (void)h; (void)scale;
    xenon_make_it_faster(XENON_SPEED_FULL);
    xenos_init(VIDEO_MODE_AUTO);
    console_init();
    usb_init();
    usb_do_poll();
    xenon_sound_init();
    struct xenon_display_info *di = (struct xenon_display_info *)0xec806100ULL;
    if (!di || !di->base || !di->width || !di->height) {
        printf("INTERVALO: informacao de video indisponivel.\n");
        return -1;
    }
    fb_scanout = (uint32_t *)(uintptr_t)(di->base | 0x80000000u);
    dw = (int)di->width;
    dh = (int)di->height;
    pad_w = ((dw + 31) >> 5) << 5;
    open_ok = true;
    return 0;
}

void platform_close(void) { open_ok = false; }

/* Tabela de mosaico: coluna x dentro de um tile de 32 px, em unidades de pixel. */
static uint32_t xtile[1920];
static int xmap[1920];
static int map_w, map_h;

static void build_maps(int w, int h) {
    /* escala inteira (ou 1x se nao couber); centraliza com bordas pretas */
    int sc = dw / w; if (dh / h < sc) sc = dh / h; if (sc < 1) sc = 1;
    int ox = (dw - w * sc) / 2, oy = (dh - h * sc) / 2;
    for (int x = 0; x < dw && x < 1920; x++) {
        int sx = (x - ox) / sc;
        xmap[x] = (x < ox || sx >= w) ? -1 : sx;
        xtile[x] = (uint32_t)(((x >> 5) << 10) + (x & 3) + (((x & 31) >> 2) << 3));
    }
    map_w = w; map_h = h;
    oy_ = oy; sc_ = sc;
}

static void present_rows(const uint32_t *px, int w, int h) {
    static uint32_t line[1920] __attribute__((aligned(128)));
    if (map_w != w || map_h != h) build_maps(w, h);
    for (int y = 0; y < dh; y++) {
        int sy = (y - oy_) / sc_;
        bool black = y < oy_ || sy >= h;
        const uint32_t *src = black ? NULL : px + (size_t)sy * (size_t)w;
        for (int x = 0; x < dw && x < 1920; x++) {
            int sx = xmap[x];
            uint32_t c = (black || sx < 0) ? 0 : src[sx];
            /* 0xRRGGBB -> formato do scanout (BGRA em big endian, como o Xenos espera) */
            line[x] = (c << 24) | ((c & 0xff00u) << 8) | ((c >> 8) & 0xff00u);
        }
        uint32_t base = (uint32_t)((y >> 5) * 32 * pad_w + ((y & 1) << 2) + (((y & 31) >> 1) << 6));
        uint32_t flip = (uint32_t)((y & 8) << 2);
        for (int x = 0; x < dw && x < 1920; x++) fb_scanout[base + (xtile[x] ^ flip)] = line[x];
    }
    memdcbst(fb_scanout, (size_t)pad_w * (size_t)dh * 4u);
}

void platform_present(const uint32_t *pixels, int w, int h) {
    if (!open_ok || !pixels || w <= 0 || h <= 0) return;
    present_rows(pixels, w, h);
}

/* ---------- entrada ---------- */
static float stick_axis(int16_t v) {
    float f = (float)v / 32767.0f;
    if (f > -0.25f && f < 0.25f) return 0.0f;
    return f > 0 ? (f - 0.25f) / 0.75f : (f + 0.25f) / 0.75f;
}

static void read_pads(struct controller_data_s *out) {
    for (int i = 0; i < 4; i++) {
        struct controller_data_s c;
        memset(&c, 0, sizeof(c));
        get_controller_data(&c, i);
        if (abs(c.s1_x) > abs(out->s1_x)) out->s1_x = c.s1_x;
        if (abs(c.s1_y) > abs(out->s1_y)) out->s1_y = c.s1_y;
        out->a |= c.a; out->b |= c.b; out->x |= c.x; out->y |= c.y;
        out->lb |= c.lb; out->rb |= c.rb; out->start |= c.start; out->back |= c.back;
        out->up |= c.up; out->down |= c.down; out->left |= c.left; out->right |= c.right;
    }
}

int platform_poll(Input *in, unsigned prev_held) {
    if (!in) return 0;
    usb_do_poll();
    struct controller_data_s c;
    memset(&c, 0, sizeof(c));
    read_pads(&c);
    unsigned h = 0;
    float sx = stick_axis(c.s1_x), sy = stick_axis(c.s1_y);
    bool su = sy > 0.6f, sd = sy < -0.6f;
    /* analogico tambem navega; o flanco vira um toque para o menu */
    if (c.left || sx < -0.5f) h |= IN_LEFT;
    if (c.right || sx > 0.5f) h |= IN_RIGHT;
    if (c.up || su) h |= IN_UP;
    if (c.down || sd) h |= IN_DOWN;
    if (c.a) h |= IN_OK;
    if (c.b || c.back) h |= IN_BACK;
    if (c.start) h |= IN_OK;
    if (c.x) h |= IN_NOTE;
    if (c.y) h |= IN_LOG;
    if (c.lb) h |= IN_GALLERY;
    if (c.rb) h |= IN_SKIP;
    in->held = h;
    in->pressed = h & ~prev_held;
    return 1;
}

/* ---------- audio ---------- */
#define OUT_RATE 48000
#define IN_RATE  22050
static float rs_ph;
static int16_t rs_a, rs_b;

int platform_audio_open(void) { return 0; }   /* o driver ja foi iniciado em platform_open */
void platform_audio_close(void) {}

void platform_audio_write(const int16_t *pcm, size_t frames) {
    if (!pcm || frames == 0) return;
    if (xenon_sound_get_unplayed() > 32768) return;   /* buffer cheio: descarta, nao trava */
    static int16_t out[2 * (OUT_RATE / 60 + 64)];
    size_t cap = sizeof(out) / sizeof(out[0]) / 2;
    int m = 0;
    const float step = (float)IN_RATE / (float)OUT_RATE;
    for (size_t i = 0; i < frames; i++) {
        rs_a = rs_b; rs_b = pcm[i];
        while (rs_ph < 1.0f && (size_t)m < cap) {
            float v = (float)rs_a + ((float)rs_b - (float)rs_a) * rs_ph;
            if (v > 32767.0f) v = 32767.0f;
            if (v < -32767.0f) v = -32767.0f;
            int16_t q = (int16_t)v;
            /* o driver espera little endian; o PowerPC e big endian */
            int16_t sw = (int16_t)__builtin_bswap16((uint16_t)q);
            out[2 * m] = sw; out[2 * m + 1] = sw; m++;
            rs_ph += step;
        }
        rs_ph -= 1.0f;
        if (rs_ph < 0.0f) rs_ph = 0.0f;
    }
    xenon_sound_submit(out, m * 4);
}
