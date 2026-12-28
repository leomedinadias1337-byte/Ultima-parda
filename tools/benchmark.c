#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include "game.h"
#include "cabin.h"
#include "audio.h"
#include "app.h"

#define FRAMES 120
static double clock_s(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1000000000.0;
}
int main(void) {
    Game g; Input in; CabinView view;
    uint32_t fb[APP_W * APP_H], copy[APP_W * APP_H];
    char description[2048]; int16_t samples[368];
    double logic=0, cabin=0, overlay=0, blit=0, audio=0, a, b;
    memset(&in, 0, sizeof in);
    game_init(&g, 12345); game_new(&g); game_cabin_view(&g, &view);
    for (int i=0; i<FRAMES; ++i) {
        a=clock_s(); game_frame(&g, &in, 1.0f/60.0f); b=clock_s(); logic += b-a;
        game_cabin_view(&g, &view);
        a=clock_s(); cabin_render(fb, APP_W, APP_H, &view); b=clock_s(); cabin += b-a;
        a=clock_s(); app_describe(description, sizeof description); b=clock_s(); overlay += b-a;
        a=clock_s(); memcpy(copy, fb, sizeof fb); b=clock_s(); blit += b-a;
        a=clock_s(); audio_render(samples, 368); b=clock_s(); audio += b-a;
    }
#define REPORT(name, value) printf("%-18s %9.3f ms/quadro\n", name, (value)*1000.0/FRAMES)
    printf("Benchmark Sinal Perdido: %d quadros, %dx%d, -O2, uma thread\n", FRAMES, APP_W, APP_H);
    REPORT("game_frame", logic); REPORT("cabin_render", cabin);
    REPORT("texto/app_describe", overlay); REPORT("copia framebuffer", blit);
    REPORT("audio_render", audio);
    printf("%-18s %9.3f ms/quadro\n", "TOTAL", (logic+cabin+overlay+blit+audio)*1000.0/FRAMES);
    return 0;
}
