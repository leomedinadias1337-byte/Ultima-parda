#ifndef INPUT_H
#define INPUT_H
#include <stdint.h>

/* Entrada abstrata. A plataforma converte o controle para isto (ver input.c). */
enum {
    IN_UP = 1u << 0, IN_DOWN = 1u << 1, IN_LEFT = 1u << 2, IN_RIGHT = 1u << 3,
    IN_A = 1u << 4, IN_B = 1u << 5, IN_X = 1u << 6, IN_Y = 1u << 7,
    IN_LB = 1u << 8, IN_RB = 1u << 9, IN_START = 1u << 10
};

typedef struct {
    uint32_t pressed;      /* bordas: pressionados neste quadro */
    uint32_t held;         /* segurados */
    float lx, ly, rx, ry;  /* analógicos, -1..1; ly/ry positivos = para cima */
} Input;

/* Converte o estado bruto do controle (bits XINPUT: DPAD 0x0001..0x0008,
   START 0x0010, LB 0x0100, RB 0x0200, A 0x1000, B 0x2000, X 0x4000, Y 0x8000)
   e os analógicos (-32768..32767) para Input. prev_raw = botões do quadro anterior. */
void input_from_pad(Input* in, uint32_t raw, uint32_t prev_raw,
                    int lx, int ly, int rx, int ry);
uint32_t input_map_raw(uint32_t raw);

#endif
