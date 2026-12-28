#ifndef AUDIO_OUT_H
#define AUDIO_OUT_H
#include <stdint.h>

/* Converte 22050 Hz mono (int16) para 48000 Hz estéreo, em bytes little endian,
   que é o formato que o driver de som do libXenon espera. Interpolação linear.
   Retorna a quantidade de bytes gerados (4 por amostra de saída). */
typedef struct { double pos; int16_t prev; int started; } Resampler;

void resampler_reset(Resampler* r);
int  resampler_run(Resampler* r, const int16_t* in, int n_in, uint8_t* out, int cap_bytes);

#endif
