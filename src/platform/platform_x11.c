/* Janela X11 (PC/Linux). Tela logica 960x540 ampliada por escala inteira (4 = 4K). */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "platform/platform.h"
#include "engine/engine.h"

static int map_key(KeySym ks, Key *k)
{
    switch (ks) {
    case XK_Up: *k = K_UP; return 1;
    case XK_Down: *k = K_DOWN; return 1;
    case XK_Left: *k = K_LEFT; return 1;
    case XK_Right: *k = K_RIGHT; return 1;
    case XK_w: case XK_W: *k = K_W; return 1;
    case XK_a: case XK_A: *k = K_A; return 1;
    case XK_s: case XK_S: *k = K_S; return 1;
    case XK_d: case XK_D: *k = K_D; return 1;
    case XK_Shift_L: case XK_Shift_R: *k = K_SHIFT; return 1;
    case XK_e: case XK_E: *k = K_E; return 1;
    case XK_m: case XK_M: *k = K_M; return 1;
    case XK_Return: case XK_KP_Enter: *k = K_ENTER; return 1;
    case XK_Escape: *k = K_ESC; return 1;
    case XK_1: *k = K_1; return 1;
    case XK_2: *k = K_2; return 1;
    case XK_3: *k = K_3; return 1;
    case XK_4: *k = K_4; return 1;
    default: return 0;
    }
}

int platform_run(int escala)
{
    if (escala < 1) escala = 1;
    const int JW = SCREEN_W * escala, JH = SCREEN_H * escala;
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, "Sinal Perdido: nao foi possivel abrir o display X11 (use --snapshot para gerar imagem).\n");
        return 1;
    }
    int scr = DefaultScreen(dpy);
    Window win = XCreateSimpleWindow(dpy, RootWindow(dpy, scr), 0, 0, JW, JH, 0,
                                     BlackPixel(dpy, scr), BlackPixel(dpy, scr));
    XStoreName(dpy, win, "SINAL PERDIDO");
    XSelectInput(dpy, win, KeyPressMask | KeyReleaseMask | ButtonPressMask | PointerMotionMask | StructureNotifyMask);
    Atom wm_del = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(dpy, win, &wm_del, 1);
    XMapWindow(dpy, win);
    GC gc = XCreateGC(dpy, win, 0, NULL);

    uint32_t *fb = malloc(sizeof(uint32_t) * SCREEN_W * SCREEN_H);
    uint32_t *grande = malloc(sizeof(uint32_t) * (size_t)JW * JH);
    if (!fb || !grande) return 1;
    XImage *img = XCreateImage(dpy, DefaultVisual(dpy, scr), DefaultDepth(dpy, scr), ZPixmap, 0,
                               (char *)grande, JW, JH, 32, 0);

    if (!renderer_init(getenv("SP_ASSETS") ? getenv("SP_ASSETS") : "assets")) {
        fprintf(stderr, "Sinal Perdido: nao encontrei a pasta assets/ (rode a partir da raiz do projeto).\n");
        return 1;
    }
    game_init();
    struct timespec last;
    clock_gettime(CLOCK_MONOTONIC, &last);
    int running = 1;
    while (running) {
        if (game_wants_quit()) break;
        while (XPending(dpy)) {
            XEvent ev;
            XNextEvent(dpy, &ev);
            if (ev.type == KeyPress || ev.type == KeyRelease) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                Key k;
                if (map_key(ks, &k)) game_key(k, ev.type == KeyPress);
            } else if (ev.type == MotionNotify) {
                game_mouse(ev.xmotion.x / escala, ev.xmotion.y / escala);
            } else if (ev.type == ButtonPress && ev.xbutton.button == 1) {
                game_click(ev.xbutton.x / escala, ev.xbutton.y / escala);
            } else if (ev.type == ClientMessage && (Atom)ev.xclient.data.l[0] == wm_del) {
                running = 0;
            }
        }
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        float dt = (float)(now.tv_sec - last.tv_sec) + (float)(now.tv_nsec - last.tv_nsec) * 1e-9f;
        last = now;
        if (dt > 0.05f) dt = 0.05f;
        game_frame(dt);
        renderer_frame(fb);
        /* ampliacao por vizinho mais proximo: cada pixel logico vira um bloco escala x escala */
        for (int y = 0; y < JH; y++) {
            const uint32_t *src = fb + (y / escala) * SCREEN_W;
            uint32_t *dst = grande + (size_t)y * JW;
            for (int x = 0; x < JW; x++) dst[x] = src[x / escala];
        }
        XPutImage(dpy, win, gc, img, 0, 0, 0, 0, JW, JH);
        XFlush(dpy);
        struct timespec ts = {0, 16000000L};
        nanosleep(&ts, NULL);
    }
    img->data = NULL;
    XDestroyImage(img);
    free(fb);
    free(grande);
    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    return 0;
}
