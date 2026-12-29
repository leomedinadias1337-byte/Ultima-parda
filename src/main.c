/* Sinal Perdido: ponto de entrada.
 *   ./build/sinal_perdido              abre a janela
 *   ./build/sinal_perdido --snapshot out.ppm [cena]
 *       cena: cabin (padrao), radio, map, letter, select_map
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine/engine.h"
#include "platform/platform.h"

static int snapshot(const char *path, const char *preset)
{
    static uint32_t fb[SCREEN_W * SCREEN_H];
    if (!renderer_init("assets")) { fprintf(stderr, "faltam assets/\n"); return 1; }
    game_init();
    game_debug_setup(preset);
    game_frame(0.016f);
    renderer_frame(fb);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return 1; }
    fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
        uint32_t c = fb[i];
        unsigned char px[3] = {(unsigned char)(c >> 16), (unsigned char)(c >> 8), (unsigned char)c};
        fwrite(px, 1, 3, f);
    }
    fclose(f);
    printf("snapshot: %s (%s)\n", path, preset);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc >= 3 && strcmp(argv[1], "--snapshot") == 0)
        return snapshot(argv[2], argc > 3 ? argv[3] : "cabin");
    if (argc >= 2 && strcmp(argv[1], "--self-test") == 0) {
        if (!renderer_init("assets")) return 1;
        game_init();
        for (int i = 0; i < 120; i++) game_frame(0.05f);
        printf("Teste de execucao: PASS\n");
        return 0;
    }
    int escala = 4;   /* 4 = 3840x2160 (4K); use --escala 2 para 1920x1080 */
    for (int i = 1; i + 1 < argc; i++)
        if (strcmp(argv[i], "--escala") == 0) escala = atoi(argv[i + 1]);
    return platform_run(escala);
}
