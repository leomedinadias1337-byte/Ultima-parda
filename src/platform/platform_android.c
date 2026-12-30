/* Sinal Perdido no Android (NDK, NativeActivity).
   Video: o quadro 960x540 e ampliado (vizinho mais proximo) para caber na tela,
   centralizado com bordas pretas, e escrito no buffer RGBX da janela.
   Controle por toque: botoes virtuais na parte de baixo da tela.
     Setas (esquerda inferior) = direcionais; Enter, Esc, M, E, LB, RB (direita inferior).
   Audio: AAudio, 48 kHz estereo s16 (o motor gera 22050 Hz mono e reamostramos). */
#include <android_native_app_glue.h>
#include <android/log.h>
#include <android/native_window.h>
#include <aaudio/AAudio.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "engine/engine.h"
#include "engine/audio.h"
#include "engine/scale.h"
#include "platform/platform.h"

#define LOG_TAG "SinalPerdido"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

static ANativeWindow *window;
static Scaler sc_video;
static uint32_t rowbuf[3840];
static uint32_t fb[SCREEN_W * SCREEN_H];

/* ---------- tempo ---------- */
static double now_s(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/* ---------- video ---------- */
static int ox, oy, ow, oh;   /* regiao ampliada dentro da janela */
static int dw, dh;

static void video_layout(void)
{
    dw = ANativeWindow_getWidth(window);
    dh = ANativeWindow_getHeight(window);
    double sx = (double)dw / SCREEN_W, sy = (double)dh / SCREEN_H;
    double sc = sx < sy ? sx : sy;
    ow = (int)(SCREEN_W * sc);
    oh = (int)(SCREEN_H * sc);
    ox = (dw - ow) / 2;
    oy = (dh - oh) / 2;
    scaler_init(&sc_video, SCREEN_W, SCREEN_H, ow, oh);
    sc_video.fast = 1;
    ANativeWindow_setBuffersGeometry(window, dw, dh, WINDOW_FORMAT_RGBX_8888);
}

/* fb tem 0x00RRGGBB; o buffer RGBX em little endian quer R no byte mais baixo */
static void present(void)
{
    ANativeWindow_Buffer buf;
    if (!window || ANativeWindow_lock(window, &buf, NULL) != 0) return;
    uint32_t *dst = (uint32_t *)buf.bits;
    int stride = buf.stride;
    scaler_begin(&sc_video);
    for (int y = 0; y < dh && y < buf.height; y++) {
        uint32_t *row = dst + (size_t)y * stride;
        int inside = (y >= oy && y < oy + oh);
        if (inside) scaler_row(&sc_video, fb, y - oy, rowbuf);
        for (int x = 0; x < dw && x < buf.width; x++) {
            uint32_t c = (inside && x >= ox && x < ox + ow) ? (rowbuf[x - ox] & 0x00FFFFFFu) : 0;
            row[x] = ((c >> 16) & 0xFFu) | (c & 0xFF00u) | ((c & 0xFFu) << 16);
        }
    }
    ANativeWindow_unlockAndPost(window);
}

/* ---------- controles por toque ----------
   Retangulos em coordenadas logicas 960x540. */
typedef struct { int x, y, w, h; Key key; } Botao;
static const Botao botoes[] = {
    {  40, 380, 80, 80, K_UP },
    {  40, 460, 80, 60, K_DOWN },
    { 124, 420, 70, 80, K_LEFT },
    { 194, 420, 70, 80, K_RIGHT },
    { 640, 430, 90, 70, K_Q },
    { 740, 430, 90, 70, K_ENTER },
    { 840, 430, 90, 70, K_R },
    { 640, 330, 90, 70, K_ESC },
    { 740, 330, 90, 70, K_M },
    { 840, 330, 90, 70, K_E },
};
#define NBOTOES ((int)(sizeof botoes / sizeof botoes[0]))

static bool botao_pressionado[K_COUNT];

static void desenha_botoes(void)
{
    for (int i = 0; i < NBOTOES; i++) {
        const Botao *b = &botoes[i];
        uint32_t cor = botao_pressionado[b->key] ? 0x00C8A23Cu : 0x00303030u;
        for (int y = b->y; y < b->y + b->h && y < SCREEN_H; y++)
            for (int x = b->x; x < b->x + b->w && x < SCREEN_W; x++) {
                bool borda = (x == b->x || x == b->x + b->w - 1 || y == b->y || y == b->y + b->h - 1);
                fb[y * SCREEN_W + x] = borda ? 0x00A0A0A0u : cor;
            }
    }
}

/* Converte um toque (coordenadas da janela) em coordenadas logicas. */
static void toques_para_teclas(AInputEvent *ev)
{
    bool down[K_COUNT];
    memset(down, 0, sizeof down);
    int n = (int)AMotionEvent_getPointerCount(ev);
    int acao = AMotionEvent_getAction(ev);
    int tipo = acao & AMOTION_EVENT_ACTION_MASK;
    int levantado = -1;
    if (tipo == AMOTION_EVENT_ACTION_POINTER_UP || tipo == AMOTION_EVENT_ACTION_UP || tipo == AMOTION_EVENT_ACTION_CANCEL)
        levantado = (acao & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
    if (tipo == AMOTION_EVENT_ACTION_CANCEL) n = 0;

    for (int p = 0; p < n; p++) {
        if (p == levantado) continue;
        float tx = AMotionEvent_getX(ev, p), ty = AMotionEvent_getY(ev, p);
        if (ow <= 0 || oh <= 0) continue;
        int lx = (int)((tx - ox) * SCREEN_W / ow);
        int ly = (int)((ty - oy) * SCREEN_H / oh);
        for (int i = 0; i < NBOTOES; i++) {
            const Botao *b = &botoes[i];
            if (lx >= b->x && lx < b->x + b->w && ly >= b->y && ly < b->y + b->h)
                down[b->key] = true;
        }
    }
    for (int k = 0; k < K_COUNT; k++) {
        if (down[k] != botao_pressionado[k]) {
            botao_pressionado[k] = down[k];
            game_key((Key)k, down[k]);
        }
    }
}

static int32_t on_input(struct android_app *app, AInputEvent *ev)
{
    (void)app;
    if (AInputEvent_getType(ev) != AINPUT_EVENT_TYPE_MOTION) return 0;
    toques_para_teclas(ev);
    return 1;
}

/* ---------- audio (AAudio) ----------
   O motor gera PCM 22050 Hz mono s16. Reamostramos para 48 kHz estereo s16. */
#define OUT_RATE 48000
#define IN_RATE  AUDIO_RATE
static Audio audio;
static AAudioStream *stream;
static float rs_ph;
static int16_t rs_a, rs_b;

static void audio_abrir(void)
{
    AAudioStreamBuilder *b;
    if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return;
    AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setSampleRate(b, OUT_RATE);
    AAudioStreamBuilder_setChannelCount(b, 2);
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16);
    AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_SHARED);
    if (AAudioStreamBuilder_openStream(b, &stream) == AAUDIO_OK)
        AAudioStream_requestStart(stream);
    else
        stream = NULL;
    AAudioStreamBuilder_delete(b);
}

static void audio_quadro(void)
{
    int id;
    while ((id = game_sfx_next()) >= 0) audio_play(&audio, id);
    if (!stream) return;
    int16_t pcm[AUDIO_RATE / 60 + 8];
    int frames = IN_RATE / 60;
    audio_render(&audio, pcm, frames);

    static int16_t out[2 * (OUT_RATE / 60 + 64)];
    size_t cap = sizeof(out) / sizeof(out[0]) / 2;
    int m = 0;
    const float step = (float)IN_RATE / (float)OUT_RATE;
    for (int i = 0; i < frames; i++) {
        rs_a = rs_b; rs_b = pcm[i];
        while (rs_ph < 1.0f && (size_t)m < cap) {
            float v = (float)rs_a + ((float)rs_b - (float)rs_a) * rs_ph;
            if (v > 32767.0f) v = 32767.0f;
            if (v < -32767.0f) v = -32767.0f;
            int16_t q = (int16_t)v;
            out[2 * m] = q; out[2 * m + 1] = q; m++;
            rs_ph += step;
        }
        rs_ph -= 1.0f;
        if (rs_ph < 0.0f) rs_ph = 0.0f;
    }
    /* timeout 0: se o buffer estiver cheio, descarta em vez de travar o quadro */
    AAudioStream_write(stream, out, m, 0);
}

/* ---------- ciclo de vida ---------- */
static void on_cmd(struct android_app *app, int32_t cmd)
{
    switch (cmd) {
    case APP_CMD_INIT_WINDOW:
        window = app->window;
        if (window) video_layout();
        break;
    case APP_CMD_TERM_WINDOW:
        window = NULL;
        break;
    case APP_CMD_GAINED_FOCUS:
        if (!stream) audio_abrir();
        break;
    default:
        break;
    }
}

void android_main(struct android_app *app)
{
    app_dummy();
    app->onAppCmd = on_cmd;
    app->onInputEvent = on_input;

    if (!renderer_init("assets")) {
        LOGI("recursos embutidos nao carregaram");
        return;
    }
    game_init();
    audio_init(&audio, 2463534242u);
    audio_abrir();

    const double frame = 1.0 / 60.0;
    double last = now_s(), next = last;
    while (!app->destroyRequested) {
        int events;
        struct android_poll_source *src;
        while (ALooper_pollAll(0, NULL, &events, (void **)&src) >= 0) {
            if (src) src->process(app, src);
            if (app->destroyRequested) break;
        }
        if (app->destroyRequested) break;

        double t = now_s();
        float dt = (float)(t - last);
        last = t;
        if (dt > 0.05f) dt = 0.05f;
        game_frame(dt);
        if (game_wants_quit()) {
            ANativeActivity_finish(app->activity);
            break;
        }
        renderer_frame(fb);
        desenha_botoes();
        present();
        audio_quadro();

        next += frame;
        double agora = now_s();
        if (agora > next) next = agora;
        else {
            struct timespec ts;
            double espera = next - agora;
            ts.tv_sec = (time_t)espera;
            ts.tv_nsec = (long)((espera - (double)ts.tv_sec) * 1e9);
            nanosleep(&ts, NULL);
        }
    }
    if (stream) {
        AAudioStream_requestStop(stream);
        AAudioStream_close(stream);
        stream = NULL;
    }
}
