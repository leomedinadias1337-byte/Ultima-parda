/* Fonte bitmap 8x14 (Latin-1, inclui acentos do portugues). */
#ifndef SP_FONT_H
#define SP_FONT_H
#include <stdint.h>

extern const uint8_t FONT_GLYPHS[256][14];

int  font_width(const char *s, int scale);
void font_draw(uint32_t *fb, int x, int y, const char *s, uint32_t color, int scale);
int  font_wrap(uint32_t *fb, int x, int y, int maxw, int lh, const char *s, uint32_t color, int scale);

#endif
