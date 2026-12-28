/* Backend X11 (desktop). Teclado por XQueryKeymap; audio por pipe para um comando externo.
   Por padrao usa aplay; a variavel INTERVALO_AUDIO_CMD troca o comando (ou desliga, se vazia). */
#include "platform.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

static Display *dpy;
static Window win;
static GC gc;
static XImage *img;
static uint32_t *scaled;
static int out_w, out_h, scale_f;
static FILE *aout;

typedef struct {
    KeySym sym;
    unsigned bit;
} KeyBind;

static const KeyBind BINDS[] = {
    { XK_w, IN_UP }, { XK_Up, IN_UP }, { XK_s, IN_DOWN }, { XK_Down, IN_DOWN },
    { XK_a, IN_LEFT }, { XK_Left, IN_LEFT }, { XK_d, IN_RIGHT }, { XK_Right, IN_RIGHT },
    { XK_Return, IN_OK }, { XK_KP_Enter, IN_OK }, { XK_e, IN_OK }, { XK_space, IN_OK },
    { XK_Escape, IN_BACK }, { XK_BackSpace, IN_BACK },
    { XK_n, IN_NOTE }, { XK_l, IN_LOG }, { XK_g, IN_GALLERY },
    { XK_Shift_L, IN_SKIP }, { XK_Shift_R, IN_SKIP }, { XK_Control_L, IN_SKIP },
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
    if (dpy) {
        XFreeGC(dpy, gc);
        XDestroyWindow(dpy, win);
        XCloseDisplay(dpy);
        dpy = NULL;
    }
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
    if (seconds <= 0) return;
    struct timespec ts;
    ts.tv_sec = (time_t)seconds;
    ts.tv_nsec = (long)((seconds - (double)ts.tv_sec) * 1e9);
    nanosleep(&ts, NULL);
}

int platform_audio_open(void) {
    const char *cmd = getenv("INTERVALO_AUDIO_CMD");
    if (!cmd) cmd = "aplay -q -t raw -f S16_LE -r 22050 -c 1 2>/dev/null";
    if (!cmd[0]) return -1;
    signal(SIGPIPE, SIG_IGN);
    aout = popen(cmd, "w");
    return aout ? 0 : -1;
}

void platform_audio_write(const int16_t *pcm, size_t frames) {
    if (!aout) return;
    if (fwrite(pcm, sizeof(int16_t), frames, aout) != frames || fflush(aout) != 0) {
        pclose(aout);
        aout = NULL;
    }
}

void platform_audio_close(void) {
    if (aout) {
        pclose(aout);
        aout = NULL;
    }
}
