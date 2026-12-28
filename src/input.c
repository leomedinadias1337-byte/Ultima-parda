#include "input.h"

uint32_t input_map_raw(uint32_t raw) {
    uint32_t m = 0;
    if (raw & 0x0001u) m |= IN_UP;
    if (raw & 0x0002u) m |= IN_DOWN;
    if (raw & 0x0004u) m |= IN_LEFT;
    if (raw & 0x0008u) m |= IN_RIGHT;
    if (raw & 0x0010u) m |= IN_START;
    if (raw & 0x0100u) m |= IN_LB;
    if (raw & 0x0200u) m |= IN_RB;
    if (raw & 0x1000u) m |= IN_A;
    if (raw & 0x2000u) m |= IN_B;
    if (raw & 0x4000u) m |= IN_X;
    if (raw & 0x8000u) m |= IN_Y;
    return m;
}

static float axis(int v) {
    float f = (float)v / 32767.0f;
    if (f > 1.0f) f = 1.0f;
    if (f < -1.0f) f = -1.0f;
    if (f > -0.15f && f < 0.15f) f = 0.0f;   /* zona morta */
    return f;
}

void input_from_pad(Input* in, uint32_t raw, uint32_t prev_raw,
                    int lx, int ly, int rx, int ry) {
    uint32_t now = input_map_raw(raw), before = input_map_raw(prev_raw);
    in->held = now;
    in->pressed = now & ~before;
    in->lx = axis(lx);
    in->ly = axis(ly);
    in->rx = axis(rx);
    in->ry = axis(ry);
}
