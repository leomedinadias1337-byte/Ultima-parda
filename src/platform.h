/* Camada de plataforma: janela, entrada, apresentacao e saida de audio.
   Trocar este arquivo (e o platform_*.c correspondente) porta o jogo. */
#ifndef INTERVALO_PLATFORM_H
#define INTERVALO_PLATFORM_H

#include <stddef.h>
#include <stdint.h>

/* Bits de entrada. Teclado no X11; gamepad no Xbox 360 (ver BUILD_XBOX360.md). */
enum {
    IN_UP = 1u << 0,
    IN_DOWN = 1u << 1,
    IN_LEFT = 1u << 2,
    IN_RIGHT = 1u << 3,
    IN_OK = 1u << 4,      /* confirmar: Enter, E, Espaco | Xbox: A */
    IN_BACK = 1u << 5,    /* voltar: Esc, Backspace | Xbox: B */
    IN_NOTE = 1u << 6,    /* caderno de pistas: N | Xbox: X */
    IN_LOG = 1u << 7,     /* historico de falas: L | Xbox: Y */
    IN_GALLERY = 1u << 8, /* galeria: G | Xbox: LB */
    IN_SKIP = 1u << 9     /* acelerar digitacao: Shift ou Ctrl | Xbox: RB */
};

typedef struct {
    unsigned held;
    unsigned pressed;
} Input;

int platform_open(const char *title, int w, int h, int scale);
void platform_close(void);
/* Preenche in; retorna 0 quando a janela foi fechada. prev = held do quadro anterior. */
int platform_poll(Input *in, unsigned prev_held);
/* Envia o framebuffer w*h 0xRRGGBB, ampliado pela escala aberta. */
void platform_present(const uint32_t *pixels, int w, int h);
double platform_now(void);
void platform_sleep(double seconds);

/* Saida de audio: PCM 22050 Hz mono s16. Retorna 0 se o backend estiver ativo. */
int platform_audio_open(void);
void platform_audio_write(const int16_t *pcm, size_t frames);
void platform_audio_close(void);

#endif
