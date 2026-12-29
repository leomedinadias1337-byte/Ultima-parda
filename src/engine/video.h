/* Fundo em video: quadros RGB565 com delta e zlib (gerados por tools/video_to_bin.py). */
#ifndef SP_VIDEO_H
#define SP_VIDEO_H

#include <stdbool.h>
#include <stdint.h>

#define VIDEO_W 960
#define VIDEO_H 540

/* Carrega o arquivo .bin para a memoria. Retorna false se faltar ou estiver corrompido. */
bool video_load(const char *path);
bool video_ready(void);
/* Quadro do instante t (segundos, em loop). Buffer 960x540 em 0xRRGGBB, valido ate a proxima chamada. */
const uint32_t *video_frame_at(float t);

#endif
