/* Testes do audio: cada som tem energia, nao satura, e gera um WAV em build/sons/ para ouvir. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "engine/audio.h"

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { printf("FALHOU: %s\n", msg); fails++; } } while (0)

static void grava_wav(const char *path, const int16_t *pcm, int n)
{
    FILE *f = fopen(path, "wb");
    if (!f) return;
    uint32_t dados = (uint32_t)n * 2, taxa = AUDIO_RATE;
    uint16_t canais = 1, bits = 16, bloco = 2;
    uint32_t byte_s = taxa * bloco, fmt = 16;
    uint16_t pcm_fmt = 1;
    fwrite("RIFF", 1, 4, f); uint32_t tam = 36 + dados; fwrite(&tam, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmt, 4, 1, f); fwrite(&pcm_fmt, 2, 1, f);
    fwrite(&canais, 2, 1, f); fwrite(&taxa, 4, 1, f); fwrite(&byte_s, 4, 1, f);
    fwrite(&bloco, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&dados, 4, 1, f); fwrite(pcm, 2, (size_t)n, f);
    fclose(f);
}

int main(void)
{
    if (system("mkdir -p build/sons") != 0) return 1;
    for (int sfx = 1; sfx < SFX_COUNT; sfx++) {
        Audio a;
        audio_init(&a, 12345u);
        audio_play(&a, sfx);
        int n = AUDIO_RATE * 2;                 /* 2 s: cobre o som mais longo */
        int16_t *pcm = malloc(sizeof(int16_t) * n);
        audio_render(&a, pcm, n);
        double energia = 0; int pico = 0;
        for (int i = 0; i < n; i++) {
            int v = abs(pcm[i]);
            energia += (double)pcm[i] * pcm[i];
            if (v > pico) pico = v;
        }
        char nome[256];
        snprintf(nome, sizeof nome, "CHECK_%s", sfx_nome(sfx));
        if (sfx != SFX_HUM_OFF)                /* hum_off e so um comando de desligar o zumbido */
            CHECK(pico > 500, nome);           /* audivel */
        CHECK(pico < 30001, nome);             /* sem saturar */
        char path[256];
        snprintf(path, sizeof path, "build/sons/%s.wav", sfx_nome(sfx));
        grava_wav(path, pcm, n);
        printf("%-9s pico=%5d energia_rms=%.0f -> %s\n", sfx_nome(sfx), pico, sqrt(energia / n), path);
        free(pcm);
    }
    if (fails) { printf("Testes de audio: %d falha(s)\n", fails); return 1; }
    printf("Testes de audio: PASS\n");
    return 0;
}
