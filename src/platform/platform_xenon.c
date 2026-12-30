/* Sinal Perdido no Xbox 360 (libXenon).
   Video: o quadro 960x540 e ampliado com filtro bilinear ate caber no display,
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
#include <xenon_sound/sound.h>
#include "engine/engine.h"
#include "engine/audio.h"
#include "engine/scale.h"

struct xenon_display_info {
    uint32_t unknown1[4];
    uint32_t base;
    uint32_t unknown2[8];
    uint32_t width;
    uint32_t height;
} __attribute__((packed));

static uint32_t *scanout;
static int dw, dh, pad_w;
static Scaler sc_video;               /* tabelas do filtro bilinear */
static int ox, oy, ow, oh;            /* regiao ampliada dentro do display */
static uint32_t rowbuf[1920];         /* uma linha ampliada (0xFFRRGGBB) */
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

    /* escala inteira ou fracionaria que cabe no display, mantendo a proporcao, com filtro suave */
    double sx = (double)dw / SCREEN_W, sy = (double)dh / SCREEN_H;
    double sc = sx < sy ? sx : sy;
    ow = (int)(SCREEN_W * sc);
    oh = (int)(SCREEN_H * sc);
    ox = (dw - ow) / 2;
    oy = (dh - oh) / 2;
    scaler_init(&sc_video, SCREEN_W, SCREEN_H, ow, oh);
    sc_video.fast = 1;                    /* Xbox 360: vizinho mais proximo, para manter 60 FPS */
    for (int x = 0; x < dw; x++)
        xtile[x] = (uint32_t)(((x >> 5) << 10) + (x & 3) + (((x & 31) >> 2) << 3));
    return 1;
}

static void present(const uint32_t *px)
{
    scaler_begin(&sc_video);
    for (int y = 0; y < dh; y++) {
        int inside = (y >= oy && y < oy + oh);
        if (inside) scaler_row(&sc_video, px, y - oy, rowbuf);
        uint32_t base = (uint32_t)((y >> 5) * 32 * pad_w + ((y & 1) << 2) + (((y & 31) >> 1) << 6));
        uint32_t flip = (uint32_t)((y & 8) << 2);
        for (int x = 0; x < dw; x++) {
            uint32_t c = (inside && x >= ox && x < ox + ow) ? rowbuf[x - ox] : 0xFF000000u;
            c &= 0x00FFFFFFu;
            /* 0x00RRGGBB -> formato do scanout (mesma conversao do projeto de referencia) */
            line[x] = (c << 24) | ((c & 0xff00u) << 8) | ((c >> 8) & 0xff00u);
        }
        for (int x = 0; x < dw; x++) scanout[base + (xtile[x] ^ flip)] = line[x];
    }
    memdcbst(scanout, (size_t)pad_w * (size_t)dh * 4u);
    /* barreira: o video so pode ler o quadro depois que as linhas saem do cache (faixa com lixo no mapa) */
    __asm__ volatile("sync" ::: "memory");
}

/* ---------- audio ----------
   O motor (engine/audio.c) gera PCM 22050 Hz mono s16 em memoria. O driver do console
   espera 48 kHz estereo s16 little endian: aqui se reamostra, duplica o canal e troca
   a ordem dos bytes (o PowerPC e big endian). */
#define OUT_RATE 48000
#define IN_RATE  AUDIO_RATE
static Audio audio;
static float rs_ph;
static int16_t rs_a, rs_b;

static void audio_quadro(void)
{
    int id;
    while ((id = game_sfx_next()) >= 0) audio_play(&audio, id);
    int16_t pcm[AUDIO_RATE / 60 + 8];
    int frames = IN_RATE / 60;
    audio_render(&audio, pcm, frames);
    if (xenon_sound_get_unplayed() > 32768) return;   /* buffer cheio: descarta, nao trava */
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
            int16_t sw = (int16_t)__builtin_bswap16((uint16_t)q);
            out[2 * m] = sw; out[2 * m + 1] = sw; m++;
            rs_ph += step;
        }
        rs_ph -= 1.0f;
        if (rs_ph < 0.0f) rs_ph = 0.0f;
    }
    xenon_sound_submit(out, m * 4);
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
        down[K_Q] |= c.lb;                /* LB: sala ao lado (esquerda) */
        down[K_R] |= c.rb;                /* RB: sala ao lado (direita) */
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
    xenon_sound_init();
    audio_init(&audio, 2463534242u);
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
        audio_quadro();
        next += frame;
        if (now_s() > next) next = now_s();      /* atrasou: nao acumula */
        while (now_s() < next) usb_do_poll();
    }
    return 0;
}
