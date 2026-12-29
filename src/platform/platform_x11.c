/* Janela X11 (PC/Linux). Tela logica 960x540 ampliada por escala inteira (4 = 4K). */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/joystick.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "platform/platform.h"
#include "engine/engine.h"
#include "engine/scale.h"
#include "engine/audio.h"
#include <string.h>
#include <signal.h>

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
    case XK_q: case XK_Q: *k = K_Q; return 1;   /* LB (teste pelo teclado) */
    case XK_r: case XK_R: *k = K_R; return 1;   /* RB (teste pelo teclado) */
    default: return 0;
    }
}

/* Audio: PCM 22050 Hz mono s16 enviado por pipe ao aplay (ou SP_AUDIO_CMD; vazio = sem som). */
static FILE *aud_out = NULL;
static Audio audio;
static void audio_abre(void)
{
    audio_init(&audio, 2463534242u);
    const char *cmd = getenv("SP_AUDIO_CMD");
    if (!cmd) cmd = "aplay -q -t raw -f S16_LE -r 22050 -c 1 2>/dev/null";
    if (!cmd[0]) return;
    signal(SIGPIPE, SIG_IGN);
    aud_out = popen(cmd, "w");
}
static void audio_quadro(void)
{
    if (!aud_out) return;
    /* sons pedidos pela logica entram no motor; depois sai 1/60 s de audio */
    int id;
    while ((id = game_sfx_next()) >= 0) audio_play(&audio, id);
    int16_t pcm[AUDIO_RATE / 60];
    audio_render(&audio, pcm, AUDIO_RATE / 60);
    if (fwrite(pcm, sizeof(int16_t), AUDIO_RATE / 60, aud_out) != AUDIO_RATE / 60 || fflush(aud_out) != 0) {
        pclose(aud_out);
        aud_out = NULL;
    }
}

/* Controle (Linux, xpad/Xbox 360): LB = botao 4, RB = botao 5. Leitura nao bloqueante. */
static int joy_fd = -1;
static void joy_poll(void)
{
    if (joy_fd < 0) return;
    struct js_event e;
    while (read(joy_fd, &e, sizeof e) == (ssize_t)sizeof e) {
        if (e.type != JS_EVENT_BUTTON || !e.value) continue;   /* so o aperto, sem o solta */
        if (e.number == 4) game_turn(-1);                      /* LB: esquerda */
        if (e.number == 5) game_turn(1);                       /* RB: direita */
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
    joy_fd = open("/dev/input/js0", O_RDONLY | O_NONBLOCK);   /* sem controle: segue so com o teclado */
    audio_abre();
    static Scaler sc;
    scaler_init(&sc, SCREEN_W, SCREEN_H, JW, JH);
    struct timespec last;
    clock_gettime(CLOCK_MONOTONIC, &last);
    struct timespec deadline = last;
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
        joy_poll();
        game_frame(dt);
        audio_quadro();
        renderer_frame(fb);
        /* ampliacao bilinear suave (sem blocos de pixel) */
        scaler_begin(&sc);
        for (int y = 0; y < JH; y++)
            scaler_row(&sc, fb, y, grande + (size_t)y * JW);
        XPutImage(dpy, win, gc, img, 0, 0, 0, 0, JW, JH);
        XFlush(dpy);
        /* ritmo de 60 quadros por segundo: dorme so o que falta ate o proximo quadro (sem somar 16 ms ao trabalho) */
        deadline.tv_nsec += 16666667L;
        if (deadline.tv_nsec >= 1000000000L) { deadline.tv_nsec -= 1000000000L; deadline.tv_sec++; }
        struct timespec agora;
        clock_gettime(CLOCK_MONOTONIC, &agora);
        long fs = deadline.tv_sec - agora.tv_sec, fn = deadline.tv_nsec - agora.tv_nsec;
        if (fn < 0) { fn += 1000000000L; fs--; }
        if (fs >= 0 && (fs > 0 || fn > 0)) { struct timespec ts = {fs, fn}; nanosleep(&ts, NULL); }
        else deadline = agora;            /* atrasou: recomeca sem acumular atraso */
    }
    if (joy_fd >= 0) close(joy_fd);
    if (aud_out) pclose(aud_out);
    img->data = NULL;
    XDestroyImage(img);
    free(fb);
    free(grande);
    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    return 0;
}
