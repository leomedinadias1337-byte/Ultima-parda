/* Testa o decodificador de video: acesso sequencial e direto precisam dar o mesmo quadro,
   o laco volta ao inicio, e o quadro 0 fica perto da foto do jogo. Rodar a partir da raiz do projeto. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine/video.h"

static int falhas = 0, total = 0;
#define CHECK(c, msg) do { total++; if (!(c)) { falhas++; printf("FALHOU: %s\n", msg); } } while (0)

static uint32_t copia[VIDEO_W * VIDEO_H];

int main(void) {
    CHECK(video_load("assets/cabine_video.bin"), "carrega assets/cabine_video.bin");
    CHECK(video_ready(), "video pronto");

    /* sequencial: avanca quadro a quadro ate o 40 (cruza o quadro-chave 24) */
    const uint32_t *f = NULL;
    for (int i = 0; i <= 40; i++) f = video_frame_at((float)i / 24.0f + 0.001f);
    memcpy(copia, f, sizeof copia);

    /* direto: pula do 0 ao 40 sem passar pelos intermediarios */
    video_load("assets/cabine_video.bin");
    f = video_frame_at(40.0f / 24.0f + 0.001f);
    int iguais = memcmp(copia, f, sizeof copia) == 0;
    CHECK(iguais, "acesso direto ao quadro 40 e igual ao sequencial");

    /* laco: o quadro 240 (= 10 s) volta ao quadro 0 */
    video_load("assets/cabine_video.bin");
    const uint32_t *zero = video_frame_at(0.0f);
    static uint32_t zero_copia[VIDEO_W * VIDEO_H];
    memcpy(zero_copia, zero, sizeof zero_copia);
    f = video_frame_at(240.0f / 24.0f + 0.001f);
    CHECK(memcmp(zero_copia, f, sizeof zero_copia) == 0, "10 s volta ao quadro 0 (laco)");

    /* sanidade: quadro 0 parecido com a foto do jogo (diferenca media pequena) */
    FILE *pf = fopen("assets/cabine.ppm", "rb");
    CHECK(pf != NULL, "abre assets/cabine.ppm");
    if (pf) {
        static unsigned char rgb[VIDEO_W * VIDEO_H * 3];
        fseek(pf, -(long)sizeof rgb, SEEK_END);
        CHECK(fread(rgb, 1, sizeof rgb, pf) == sizeof rgb, "le a foto");
        fclose(pf);
        video_load("assets/cabine_video.bin");
        f = video_frame_at(0.0f);
        double soma = 0;
        for (int k = 0; k < VIDEO_W * VIDEO_H; k++) {
            int r = (int)((f[k] >> 16) & 255), g = (int)((f[k] >> 8) & 255), b = (int)(f[k] & 255);
            soma += abs(r - rgb[k * 3]) + abs(g - rgb[k * 3 + 1]) + abs(b - rgb[k * 3 + 2]);
        }
        double media = soma / (VIDEO_W * VIDEO_H * 3);
        printf("diferenca media quadro 0 x foto: %.2f (de 255)\n", media);
        CHECK(media < 12.0, "quadro 0 parecido com a foto (media < 12)");
    }

    printf("%d/%d verificacoes de video passaram\n", total - falhas, total);
    return falhas ? 1 : 0;
}
