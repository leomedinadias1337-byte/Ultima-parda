/* Sinal Perdido no Xbox 360 (libXenon).
   Video: o quadro 960x600 e ampliado com vizinho mais proximo ate caber no display,
   centralizado com bordas pretas, e gravado no mosaico do scanout.
   Controle: o analogico esquerdo e o direcional andam pelas setas; A confirma (Enter);
   B volta (Esc); X abre o mapa (M); Y usa o item (E). Os quatro controles contam. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xenos/xenos.h>
#include <ppc/cache.h>
#include <console/console.h>
#include <input/input.h>
#include <usb/usbmain.h>
#include <xenon_soc/xenon_power.h>
#include <ppc/timebase.h>
#include "platform/platform.h"
#include "engine/engine.h"

struct xenon_display_info {
    uint32_t unknown1[4];
    uint32_t base;
    uint32_t unknown2[8];
    uint32_t width;
    uint32_t height;
} __attribute__((packed));

static uint32_t *scanout;
static int dw, dh, pad_w;
static int xmap[1920];                /* coluna de destino -> coluna de origem (-1 = borda) */
static int ymap[1080];                /* linha de destino -> linha de origem (-1 = borda) */
static uint32_t xtile[1920];
static uint32_t line[1920] __attribute__((aligned(128)));
static uint32_t fb[SCREEN_W * SCREEN_H];

static double now_s(void)
{
    static uint64_t t0;
    if (!t0) t0 = mftb();
    return (double)tb_diff_usec(mftb(), t0) / 1000000.0;
}

static int video_open(void)
{
    xenon_make_it_faster(XENON_SPEED_FULL);
    xenos_init(VIDEO_MODE_AUTO);
    console_init();
    usb_init();
    usb_do_poll();
    struct xenon_display_info *di = (struct xenon_display_info *)0xec806100ULL;
    if (!di || !di->base || !di->width || !di->height) {
        printf("SINAL PERDIDO: informacao de video indisponivel.\n");
        return 0;
    }
    scanout = (uint32_t *)(uintptr_t)(di->base | 0x80000000u);
    dw = (int)di->width > 1920 ? 1920 : (int)di->width;
    dh = (int)di->height > 1080 ? 1080 : (int)di->height;
    pad_w = ((dw + 31) >> 5) << 5;

    /* escala que cabe no display mantendo a proporcao (nearest, sem blur) */
    double sx = (double)dw / SCREEN_W, sy = (double)dh / SCREEN_H;
    double sc = sx < sy ? sx : sy;
    int ow = (int)(SCREEN_W * sc), oh = (int)(SCREEN_H * sc);
    int ox = (dw - ow) / 2, oy = (dh - oh) / 2;
    for (int x = 0; x < dw; x++) {
        int s = (x - ox);
        xmap[x] = (s < 0 || s >= ow) ? -1 : (int)((s * SCREEN_W) / ow);
        xtile[x] = (uint32_t)(((x >> 5) << 10) + (x & 3) + (((x & 31) >> 2) << 3));
    }
    for (int y = 0; y < dh; y++) {
        int s = (y - oy);
        ymap[y] = (s < 0 || s >= oh) ? -1 : (int)((s * SCREEN_H) / oh);
    }
    return 1;
}

static void present(const uint32_t *px)
{
    for (int y = 0; y < dh; y++) {
        int sy = ymap[y];
        const uint32_t *src = sy < 0 ? NULL : px + (size_t)sy * SCREEN_W;
        for (int x = 0; x < dw; x++) {
            int sx = xmap[x];
            uint32_t c = (!src || sx < 0) ? 0 : src[sx];
            /* 0x00RRGGBB -> formato do scanout (mesma conversao do projeto de referencia) */
            line[x] = (c << 24) | ((c & 0xff00u) << 8) | ((c >> 8) & 0xff00u);
        }
        uint32_t base = (uint32_t)((y >> 5) * 32 * pad_w + ((y & 1) << 2) + (((y & 31) >> 1) << 6));
        uint32_t flip = (uint32_t)((y & 8) << 2);
        for (int x = 0; x < dw; x++) scanout[base + (xtile[x] ^ flip)] = line[x];
    }
    memdcbst(scanout, (size_t)pad_w * (size_t)dh * 4u);
}

/* ---------- controle -> teclas do motor ---------- */
static bool prev_down[K_COUNT];

static bool stick_dir(int16_t v, bool positive)
{
    if (positive) return v > 16000;
    return v < -16000;
}

static void pad_poll(void)
{
    usb_do_poll();
    bool down[K_COUNT];
    memset(down, 0, sizeof down);
    for (int i = 0; i < 4; i++) {
        struct controller_data_s c;
        memset(&c, 0, sizeof c);
        get_controller_data(&c, i);
        down[K_UP] |= c.up || stick_dir(c.s1_y, true);
        down[K_DOWN] |= c.down || stick_dir(c.s1_y, false);
        down[K_LEFT] |= c.left || stick_dir(c.s1_x, false);
        down[K_RIGHT] |= c.right || stick_dir(c.s1_x, true);
        down[K_ENTER] |= c.a;
        down[K_ESC] |= c.b || c.back;
        down[K_M] |= c.x;
        down[K_E] |= c.y;
    }
    for (int k = 0; k < K_COUNT; k++) {
        if (down[k] != prev_down[k]) {
            game_key((Key)k, down[k]);
            prev_down[k] = down[k];
        }
    }
}

/* ---------- laco principal ---------- */
int platform_run(int escala)
{
    (void)escala;   /* o console usa a resolucao do display */
    if (!video_open()) return 1;
    if (!renderer_init("assets")) {
        printf("SINAL PERDIDO: recursos embutidos nao carregaram.\n");
        return 1;
    }
    game_init();
    const double frame = 1.0 / 60.0;
    double last = now_s(), next = last;
    for (;;) {
        pad_poll();
        double t = now_s();
        float dt = (float)(t - last);
        last = t;
        if (dt > 0.05f) dt = 0.05f;
        game_frame(dt);
        if (game_wants_quit()) break;          /* SAIR no menu: volta ao XeLL */
        renderer_frame(fb);
        present(fb);
        next += frame;
        if (now_s() > next) next = now_s();      /* atrasou: nao acumula */
        while (now_s() < next) usb_do_poll();
    }
    return 0;
}
