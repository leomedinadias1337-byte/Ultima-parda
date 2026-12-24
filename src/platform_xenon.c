/* Posto Corvo - backend Xbox 360 (libXenon). Mesma interface de platform.h. */
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "platform.h"
#include <xenos/xenos.h>
#include <ppc/cache.h>
#include <ppc/timebase.h>
#include <console/console.h>
#include <input/input.h>
#include <usb/usbmain.h>
#include <xenon_soc/xenon_power.h>

struct xenon_display_info {
    uint32_t unknown1[4];
    uint32_t base;
    uint32_t unknown2[8];
    uint32_t width;
    uint32_t height;
} __attribute__((packed));

static uint32_t *fb;
static int disp_w, disp_h;
static unsigned prev_held;
static uint64_t t0;
static int inited;

static int tiled_index(int cw, int x, int y) {
    return (((y>>5)*32*cw + ((x>>5)<<10) + (x&3) + ((y&1)<<2)
            + (((x&31)>>2)<<3) + (((y&31)>>1)<<6)) ^ ((y&8)<<2));
}

static int axis_dig(int16_t v, int neg, int pos) {
    /* zona morta 20% */
    if (v > 6500) return pos;
    if (v < -6500) return neg;
    return 0;
}

int platform_open(const char *title, int w, int h, int scale) {
    (void)title; (void)w; (void)h; (void)scale;
    xenon_make_it_faster(XENON_SPEED_FULL);
    xenos_init(VIDEO_MODE_AUTO);
    console_init();
    usb_init();
    usb_do_poll();
    struct xenon_display_info *di = (struct xenon_display_info*)0xec806100ULL;
    if (!di || !di->base || !di->width || !di->height) {
        printf("POSTO CORVO: informacao de video indisponivel.\n");
        return 1;
    }
    fb = (uint32_t*)(uintptr_t)(di->base | 0x80000000u);
    disp_w = (int)di->width;
    disp_h = (int)di->height;
    t0 = mftb();
    inited = 1;
    return 0;
}

void platform_close(void) { inited = 0; }

int platform_poll(Input *in, unsigned prev) {
    (void)prev;
    if (!inited) return 0;
    struct controller_data_s c;
    memset(&c, 0, sizeof c);
    usb_do_poll();
    get_controller_data(&c, 0);
    unsigned held = 0;
    if (c.up || axis_dig(c.s1_y, 0, 1)) held |= IN_UP;
    if (c.down || axis_dig(c.s1_y, -1, 0)) held |= IN_DOWN;
    if (c.left || axis_dig(c.s1_x, -1, 0)) held |= IN_LEFT;
    if (c.right || axis_dig(c.s1_x, 0, 1)) held |= IN_RIGHT;
    if (axis_dig(c.s2_x, -1, 0)) held |= IN_LOOK_L;
    if (axis_dig(c.s2_x, 0, 1)) held |= IN_LOOK_R;
    if (axis_dig(c.s2_y, 0, 1)) held |= IN_LOOK_U;
    if (axis_dig(c.s2_y, -1, 0)) held |= IN_LOOK_D;
    if (c.rb) held |= IN_RUN;
    if (c.a) held |= IN_USE | IN_ENTER;
    if (c.x) held |= IN_LANTERN;
    if (c.y) held |= IN_MAP;
    if (c.b || c.back) held |= IN_BACK;
    if (c.start) held |= IN_ENTER;
    if (c.lb) held |= IN_OPT1;
    if (c.rt > 48) held |= IN_OPT2;
    in->held = held;
    in->pressed = held & ~prev_held;
    prev_held = held;
    return 1;
}

void platform_present(const uint32_t *pixels, int w, int h) {
    if (!inited || !fb) return;
    const int stride = disp_w < 32 ? 32 : disp_w;
    for (int y = 0; y < disp_h; y++) {
        int sy = y * h / disp_h;
        for (int x = 0; x < disp_w; x++) {
            int sx = x * w / disp_w;
            fb[tiled_index(stride, x, y)] = pixels[sy * w + sx];
        }
    }
    /* descarrega o cache para o video ler o framebuffer atualizado */
    memdcbst(fb, (size_t)disp_w * (size_t)disp_h * 4u);
}

double platform_now(void) {
    return (double)tb_diff_usec(mftb(), t0) / 1000000.0;
}

void platform_sleep(double seconds) {
    double end = platform_now() + seconds;
    while (platform_now() < end) usb_do_poll();
}
