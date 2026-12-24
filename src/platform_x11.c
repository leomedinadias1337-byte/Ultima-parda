/* Backend X11 (desktop). Le o teclado com XQueryKeymap e apresenta por XPutImage. */
#include "platform.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Display *dpy;
static Window win;
static GC gc;
static XImage *img;
static uint32_t *scaled;
static int out_w, out_h, scale_f;

typedef struct { KeySym sym; unsigned bit; } KeyBind;

static const KeyBind BINDS[] = {
    { XK_w, IN_UP }, { XK_s, IN_DOWN }, { XK_a, IN_LEFT }, { XK_d, IN_RIGHT },
    { XK_Up, IN_LOOK_U }, { XK_Down, IN_LOOK_D }, { XK_Left, IN_LOOK_L }, { XK_Right, IN_LOOK_R },
    { XK_Shift_L, IN_RUN }, { XK_Shift_R, IN_RUN },
    { XK_e, IN_USE }, { XK_space, IN_USE }, { XK_f, IN_LANTERN }, { XK_m, IN_MAP },
    { XK_Escape, IN_BACK }, { XK_Return, IN_ENTER }, { XK_KP_Enter, IN_ENTER },
    { XK_1, IN_OPT1 }, { XK_2, IN_OPT2 }, { XK_3, IN_OPT3 }, { XK_q, IN_QUIT },
};

static unsigned read_held(void) {
    char keys[32];
    unsigned held = 0;
    XQueryKeymap(dpy, keys);
    for (size_t i = 0; i < sizeof(BINDS) / sizeof(BINDS[0]); i++) {
        KeyCode kc = XKeysymToKeycode(dpy, BINDS[i].sym);
        if (kc && ((keys[kc >> 3] >> (kc & 7)) & 1)) held |= BINDS[i].bit;
    }
    return held;
}

int platform_open(const char *title, int w, int h, int scale) {
    dpy = XOpenDisplay(NULL);
    if (!dpy) return -1;
    int scr = DefaultScreen(dpy);
    out_w = w * scale;
    out_h = h * scale;
    scale_f = scale;
    win = XCreateSimpleWindow(dpy, RootWindow(dpy, scr), 0, 0, (unsigned)out_w, (unsigned)out_h,
                              0, BlackPixel(dpy, scr), BlackPixel(dpy, scr));
    XStoreName(dpy, win, title);
    XSelectInput(dpy, win, ExposureMask | KeyPressMask | KeyReleaseMask | StructureNotifyMask);
    XMapWindow(dpy, win);
    gc = XCreateGC(dpy, win, 0, NULL);
    scaled = (uint32_t *)calloc((size_t)out_w * out_h, sizeof(uint32_t));
    if (!scaled) return -1;
    img = XCreateImage(dpy, DefaultVisual(dpy, scr), (unsigned)DefaultDepth(dpy, scr), ZPixmap, 0,
                       (char *)scaled, (unsigned)out_w, (unsigned)out_h, 32, 0);
    if (!img) return -1;
    XFlush(dpy);
    return 0;
}

void platform_close(void) {
    if (img) { img->data = NULL; XDestroyImage(img); img = NULL; }
    free(scaled);
    scaled = NULL;
    if (dpy) { XFreeGC(dpy, gc); XDestroyWindow(dpy, win); XCloseDisplay(dpy); dpy = NULL; }
}

int platform_poll(Input *in, unsigned prev_held) {
    while (XPending(dpy) > 0) {
        XEvent ev;
        XNextEvent(dpy, &ev);
        if (ev.type == DestroyNotify) return 0;
    }
    in->held = read_held();
    in->pressed = in->held & ~prev_held;
    return 1;
}

void platform_present(const uint32_t *pixels, int w, int h) {
    (void)h;
    for (int y = 0; y < out_h; y++) {
        const uint32_t *src = pixels + (y / scale_f) * w;
        uint32_t *dst = scaled + y * out_w;
        for (int x = 0; x < out_w; x++) dst[x] = src[x / scale_f];
    }
    XPutImage(dpy, win, gc, img, 0, 0, 0, 0, (unsigned)out_w, (unsigned)out_h);
    XFlush(dpy);
}

double platform_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

void platform_sleep(double seconds) {
    struct timespec ts;
    ts.tv_sec = (time_t)seconds;
    ts.tv_nsec = (long)((seconds - (double)ts.tv_sec) * 1e9);
    nanosleep(&ts, NULL);
}
