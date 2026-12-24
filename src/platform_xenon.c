/* Backend Xbox 360 (libXenon). Implementa platform.h: video Xenos com framebuffer tiled,
   entrada pelo controle USB e tempo pela base de tempo do processador.
   Nao chama console_init: o texto de depuracao nao deve cobrir o jogo (crashdump o abre sozinho). */
#include "platform.h"
#include <xenos/xenos.h>
#include <ppc/cache.h>
#include <ppc/timebase.h>
#include <input/input.h>
#include <usb/usbmain.h>
#include <xenon_soc/xenon_power.h>
#include <xenon_smc/xenon_smc.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct xenon_display_info {
    uint32_t unknown1[4];
    uint32_t base;
    uint32_t unknown2[8];
    uint32_t width;
    uint32_t height;
} __attribute__((packed));

static uint32_t *fb;
static int fb_w, fb_h, fb_pw;          /* tamanho do scanout e largura com preenchimento de 32 */
static int dst_x0, dst_w, dst_h;       /* area ocupada pelo jogo, com proporcao 320:200 */
static int xmap[1920];
static int last_held_ready;
static struct controller_data_s prev_pad;
static int prev_valid;

/* Mesma ordem de endereco do console_pset do libXenon (tiles de 32x32). */
static int tiled(int x, int y) {
    return (((y >> 5) * 32 * fb_pw + ((x >> 5) << 10) + (x & 3) + ((y & 1) << 2)
            + (((x & 31) >> 2) << 3) + (((y & 31) >> 1) << 6)) ^ ((y & 8) << 2));
}

static void usb_tick(void) { usb_do_poll(); }

int platform_open(const char *title, int w, int h, int scale) {
    (void)title; (void)w; (void)h; (void)scale;
    xenon_make_it_faster(XENON_SPEED_FULL);
    xenos_init(VIDEO_MODE_AUTO);
    usb_init();
    usb_tick();
    struct xenon_display_info *di = (struct xenon_display_info *)0xec806100ULL;
    if (!di->base || !di->width || !di->height) return -1;
    fb = (uint32_t *)(uintptr_t)(di->base | 0x80000000u);
    fb_w = (int)di->width;
    fb_h = (int)di->height;
    fb_pw = ((fb_w + 31) >> 5) << 5;
    /* proporcao 320:200 centralizada; o resto fica preto */
    dst_h = fb_h;
    dst_w = fb_h * 320 / 200;
    if (dst_w > fb_w) { dst_w = fb_w; dst_h = fb_w * 200 / 320; }
    dst_x0 = (fb_w - dst_w) / 2;
    for (int x = 0; x < dst_w && x < 1920; x++) xmap[x] = x * 320 / dst_w;
    return 0;
}

void platform_close(void) { /* o console recupera a tela ao sair */ }

static float stick(int16_t v) {
    float f = (float)v / 32767.0f;
    if (f > -0.3f && f < 0.3f) return 0.0f;
    return f > 0 ? (f - 0.3f) / 0.7f : (f + 0.3f) / 0.7f;
}

static void read_pad(struct controller_data_s *out) {
    memset(out, 0, sizeof(*out));
    for (int i = 0; i < 4; i++) {
        struct controller_data_s c;
        memset(&c, 0, sizeof(c));
        get_controller_data(&c, i);
        if (abs(c.s1_x) > abs(out->s1_x)) out->s1_x = c.s1_x;
        if (abs(c.s1_y) > abs(out->s1_y)) out->s1_y = c.s1_y;
        if (abs(c.s2_x) > abs(out->s2_x)) out->s2_x = c.s2_x;
        if (abs(c.s2_y) > abs(out->s2_y)) out->s2_y = c.s2_y;
        if (c.lt > out->lt) out->lt = c.lt;
        if (c.rt > out->rt) out->rt = c.rt;
        out->a |= c.a; out->b |= c.b; out->x |= c.x; out->y |= c.y;
        out->start |= c.start; out->back |= c.back; out->logo |= c.logo;
        out->lb |= c.lb; out->rb |= c.rb;
        out->up |= c.up; out->down |= c.down; out->left |= c.left; out->right |= c.right;
    }
}

int platform_poll(Input *in, unsigned prev_held) {
    usb_tick();
    struct controller_data_s p;
    read_pad(&p);
    unsigned h = 0;
    float mx = stick(p.s1_x), my = stick(p.s1_y);
    if (p.left || mx < -0.5f) h |= IN_LEFT;
    if (p.right || mx > 0.5f) h |= IN_RIGHT;
    if (p.up || my > 0.5f) h |= IN_UP;
    if (p.down || my < -0.5f) h |= IN_DOWN;
    float rx = stick(p.s2_x), ry = stick(p.s2_y);
    if (rx < -0.3f) h |= IN_LOOK_L;
    if (rx > 0.3f) h |= IN_LOOK_R;
    if (ry > 0.3f) h |= IN_LOOK_U;
    if (ry < -0.3f) h |= IN_LOOK_D;
    if (p.a) h |= IN_ENTER | IN_USE;
    if (p.b) h |= IN_BACK;
    if (p.x) h |= IN_LANTERN;
    if (p.y) h |= IN_MAP;
    if (p.lb) h |= IN_OPT1;
    if (p.rb) h |= IN_OPT2;
    if (p.lt > 48) h |= IN_OPT3;
    if (p.rt > 48) h |= IN_RUN;
    if (p.start) h |= IN_BACK;
    if (p.logo) h |= IN_QUIT;
    (void)prev_valid; (void)prev_pad; (void)last_held_ready;
    in->held = h;
    in->pressed = h & ~prev_held;
    return 1;
}

void platform_present(const uint32_t *pixels, int w, int h) {
    if (!fb) return;
    /* tela preta fora da area do jogo (faixas laterais) */
    for (int y = 0; y < fb_h; y++) {
        int sy = y - (fb_h - dst_h) / 2;
        if (sy < 0 || sy >= dst_h) {
            for (int x = 0; x < fb_w; x++) fb[tiled(x, y)] = 0;
            continue;
        }
        const uint32_t *src = pixels + (size_t)(sy * h / dst_h) * (size_t)w;
        for (int x = 0; x < fb_w; x++) {
            int ix = x - dst_x0;
            uint32_t c = (ix < 0 || ix >= dst_w) ? 0u : src[xmap[ix]];
            /* mesma ordem de canais do console_pset: (b<<24)|(g<<16)|(r<<8) */
            fb[tiled(x, y)] = (c << 24) | ((c & 0xff00u) << 8) | ((c >> 8) & 0xff00u);
        }
    }
    memdcbst(fb, (size_t)fb_pw * (size_t)fb_h * 4u);
}

double platform_now(void) {
    static uint64_t start;
    if (!start) start = mftb();
    return (double)tb_diff_usec(mftb(), start) / 1000000.0;
}

void platform_sleep(double seconds) {
    double end = platform_now() + seconds;
    while (platform_now() < end) usb_tick();
}
