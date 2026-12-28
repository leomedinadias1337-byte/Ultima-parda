/* Plataforma de PC: roda o jogo sem janela, com uma sequência de entradas fixa,
   e grava quadros (PPM), áudio (WAV) e o progresso (arquivo) em out/.
   Serve para verificar a lógica e a renderização sem o console. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "audio_out.h"

#define FPS 60
#define DT (1.0f / FPS)
#define SAMPLES_PER_FRAME (22050 / FPS)

static uint32_t held_prev = 0;
static FILE* wav = NULL;
static long wav_samples = 0;
static Input IN;

static void wav_header(FILE* f, long n) {
    unsigned char h[44];
    memset(h, 0, sizeof h);
    memcpy(h, "RIFF", 4);
    uint32_t riff = 36 + n * 2;
    h[4] = riff & 255; h[5] = (riff >> 8) & 255; h[6] = (riff >> 16) & 255; h[7] = riff >> 24;
    memcpy(h + 8, "WAVEfmt ", 8);
    h[16] = 16; h[20] = 1; h[22] = 1;                      /* PCM, mono */
    h[24] = 0x22; h[25] = 0x56; h[26] = 0; h[27] = 0;      /* 22050 Hz */
    h[28] = 0x44; h[29] = 0xAC; h[30] = 0; h[31] = 0;      /* byte rate 44100 */
    h[32] = 2; h[34] = 16;
    memcpy(h + 36, "data", 4);
    uint32_t d = n * 2;
    h[40] = d & 255; h[41] = (d >> 8) & 255; h[42] = (d >> 16) & 255; h[43] = d >> 24;
    fwrite(h, 1, 44, f);
}

static void write_ppm(const char* path, const uint32_t* fb, int w, int h) {
    FILE* f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        uint8_t px[3] = {(uint8_t)(fb[i] >> 16), (uint8_t)(fb[i] >> 8), (uint8_t)fb[i]};
        fwrite(px, 1, 3, f);
    }
    fclose(f);
}

/* Avança n quadros com o botão/analógico dados. */
static void step(int frames, uint32_t held, float lx, float ly, float rx, float ry) {
    for (int k = 0; k < frames; k++) {
        IN.pressed = held & ~held_prev;
        IN.held = held;
        IN.lx = lx; IN.ly = ly; IN.rx = rx; IN.ry = ry;
        held_prev = held;
        app_frame(&IN, DT);
        IN.pressed = 0;
        int16_t buf[SAMPLES_PER_FRAME];
        app_audio(buf, SAMPLES_PER_FRAME);
        fwrite(buf, sizeof(int16_t), SAMPLES_PER_FRAME, wav);
        wav_samples += SAMPLES_PER_FRAME;
        uint8_t save[512];
        int n = app_take_save(save, sizeof save);
        if (n > 0) {
            FILE* f = fopen("out/save.bin", "wb");
            if (f) { fwrite(save, 1, n, f); fclose(f); }
        }
        if (app_wants_load()) {
            uint8_t b[512]; int len = 0;
            FILE* f = fopen("out/save.bin", "rb");
            if (f) { len = (int)fread(b, 1, sizeof b, f); fclose(f); }
            app_load(b, len);
        }
    }
}

static void show(const char* title) {
    char buf[2048];
    app_describe(buf, sizeof buf);
    printf("---- %s ----\n%s", title, buf);
}

static void frame_dump(const char* name) {
    char path[128];
    snprintf(path, sizeof path, "out/%s.ppm", name);
    write_ppm(path, app_fb(), APP_W, APP_H);
}

int main(void) {
    if (system("mkdir -p out") != 0) { fprintf(stderr, "não consegui criar out/\n"); return 1; }
    wav = fopen("out/sessao.wav", "wb");
    if (!wav) { fprintf(stderr, "não consegui abrir out/sessao.wav\n"); return 1; }
    wav_header(wav, 0);

    app_init(12345);
    step(10, 0, 0, 0, 0, 0);
    show("menu");
    frame_dump("01_menu");

    /* Novo jogo: DOWN, depois A */
    step(1, IN_DOWN, 0, 0, 0, 0);
    step(1, 0, 0, 0, 0, 0);
    step(1, IN_A, 0, 0, 0, 0);
    step(1, 0, 0, 0, 0, 0);
    show("cabine inicial");
    frame_dump("02_cabine");

    /* anda para frente 1 s (analógico), depois espera a primeira ligação (22:10) */
    step(60, 0, 0, 1.0f, 0, 0);
    step(1, 0, 0, 0, 0, 0);
    step(2400, 0, 0, 0, 0, 0);
    show("após 40 s (ligação chegou?)");

    /* olha para baixo para mirar o rádio (pitch ~ -0.34) */
    step(18, 0, 0, 0, 0, -1.0f);
    step(1, 0, 0, 0, 0, 0);
    show("mirando o rádio");
    frame_dump("03_mirando");

    /* A: abre o rádio; A: mostra o texto; A: escolhe a 1ª opção; A: continua */
    step(1, IN_A, 0, 0, 0, 0);  step(1, 0, 0, 0, 0, 0);
    step(1, IN_A, 0, 0, 0, 0);  step(1, 0, 0, 0, 0, 0);
    show("rádio: opções");
    frame_dump("04_radio");
    step(1, IN_A, 0, 0, 0, 0);  step(1, 0, 0, 0, 0, 0);
    show("rádio: resultado");
    step(1, IN_A, 0, 0, 0, 0);  step(1, 0, 0, 0, 0, 0);
    show("depois da primeira etapa");

    fseek(wav, 0, SEEK_SET);
    wav_header(wav, wav_samples);
    fclose(wav);
    printf("\náudio: %.1f s em out/sessao.wav\n", wav_samples / 22050.0);
    return 0;
}
