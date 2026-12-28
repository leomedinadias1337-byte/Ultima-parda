#include "text.h"
#include "font.h"

int text_layout(const uint16_t *cps, int n, int cols, TextLine *lines, int max_lines) {
    int nl = 0, start = 0;
    while (start < n && nl < max_lines) {
        while (start < n && cps[start] == ' ') start++;
        if (start >= n) break;
        int rem = n - start;
        if (rem <= cols) {
            lines[nl].start = start;
            lines[nl].len = rem;
            nl++;
            break;
        }
        int brk = -1;
        for (int i = start + cols; i > start; i--) {
            if (cps[i] == ' ') { brk = i; break; }
        }
        int len = brk >= 0 ? brk - start : cols;
        lines[nl].start = start;
        lines[nl].len = len;
        nl++;
        start = brk >= 0 ? brk : start + cols;
    }
    return nl;
}

int text_draw(Canvas *c, int x, int y, const uint16_t *cps, const TextLine *lines, int nlines,
              int reveal, uint32_t col, int line_h) {
    int shown = 0;
    for (int l = 0; l < nlines; l++) {
        int cx = x;
        for (int i = 0; i < lines[l].len; i++) {
            if (shown >= reveal) return shown;
            gfx_glyph(c, cx, y + l * line_h, cps[lines[l].start + i], col, 1);
            cx += FONT_W;
            shown++;
        }
    }
    return shown;
}
