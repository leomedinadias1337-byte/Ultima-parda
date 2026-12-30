/* Sinal Perdido: renderizacao 2D da cabine (imagem de fundo + itens) e da interface. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "engine/engine.h"
#include "engine/assets.h"
#include "engine/font.h"
#include "engine/anim.h"

#define SCENE_Y 0                  /* cena ocupa a tela inteira (16:9, sem faixas) */

static void compute_light(int ob, const Sprite *sp);

bool renderer_init(const char *assets_dir)
{
    if (!assets_load(assets_dir)) return false;
    if (!anim_load(assets_dir)) return false;

    /* so as cartas usam ganho de luz (o resto esta no fundo) */
    compute_light(OB_LETTER0, asset(AS_LETTER));
    compute_light(OB_LETTER1, asset(AS_LETTER));
    return true;
}

/* Recalcula o ganho de luz das cartas quando a cena muda de clara para escura. */
static void relight_for(bool escuro)
{
    assets_set_escuro(escuro);
    compute_light(OB_LETTER0, asset(AS_LETTER));
    compute_light(OB_LETTER1, asset(AS_LETTER));
}

static void fill_rect(uint32_t *fb, int x, int y, int w, int h, uint32_t c)
{
    for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + w; xx++)
            if (xx >= 0 && xx < SCREEN_W && yy >= 0 && yy < SCREEN_H) fb[yy * SCREEN_W + xx] = c;
}

static void darken(uint32_t *fb, float k)
{
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
        uint32_t c = fb[i];
        uint32_t r = (uint32_t)(((c >> 16) & 255) * k), g = (uint32_t)(((c >> 8) & 255) * k), b = (uint32_t)((c & 255) * k);
        fb[i] = 0xFF000000u | (r << 16) | (g << 8) | b;
    }
}

/* Ganho de luz de cada item: encaixa o sprite na iluminacao da cena (lampada no alto, centro). */
static float light_gain[OB_COUNT][3];

static void compute_light(int ob, const Sprite *sp)
{
    int x, y, w, h;
    game_item_rect(ob, &x, &y, &w, &h);
    const uint32_t *bg = assets_background();
    if (!bg) { light_gain[ob][0] = light_gain[ob][1] = light_gain[ob][2] = 1.0f; return; }
    double br = 0, bgc = 0, bb = 0; int nbg = 0;
    for (int yy = y; yy < y + h; yy++) {
        int sy = yy - SCENE_Y;
        if (sy < 0 || sy >= SCENE_H) continue;
        for (int xx = x; xx < x + w; xx++) {
            if (xx < 0 || xx >= SCENE_W) continue;
            uint32_t c = bg[sy * SCENE_W + xx];
            br += (c >> 16) & 255; bgc += (c >> 8) & 255; bb += c & 255; nbg++;
        }
    }
    if (nbg == 0) { light_gain[ob][0] = light_gain[ob][1] = light_gain[ob][2] = 1.0f; return; }
    br /= nbg; bgc /= nbg; bb /= nbg;
    double sl = 0; int ns = 0;
    for (int i = 0; i < sp->w * sp->h; i++) {
        const uint8_t *p = &sp->px[i * 4];
        if (p[3] < 128) continue;
        sl += 0.299 * p[0] + 0.587 * p[1] + 0.114 * p[2]; ns++;
    }
    double lum_s = ns ? sl / ns : 128.0;
    double lum_t = 0.299 * br + 0.587 * bgc + 0.114 * bb;
    double base = lum_s > 1 ? lum_t / lum_s : 1.0;
    if (base < 0.55) base = 0.55;
    if (base > 1.0) base = 1.0;
    /* mais escuro nas laterais, como a lampada do teto */
    double cx = x + w / 2.0;
    double side = 1.0 - 0.22 * fabs(cx - SCENE_W / 2.0) / (SCENE_W / 2.0);
    float tint[3] = {(float)(br / lum_t), (float)(bgc / lum_t), (float)(bb / lum_t)};
    for (int c = 0; c < 3; c++) {
        float t = tint[c];
        if (t < 0.9f) t = 0.9f;
        if (t > 1.12f) t = 1.12f;
        light_gain[ob][c] = (float)(base * side) * t;
    }
}

/* Respiracao e tremor leve da camera: ruido suave em varias frequencias (nunca um padrao repetido).
   Tambem leve oscilacao do brilho da cabine clara. */
static uint32_t ruido_hash(uint32_t n)
{
    n = (n << 13) ^ n;
    return n * (n * n * 15731u + 789221u) + 1376312589u;
}

static float ruido_valor(int i, uint32_t semente)
{
    return ((float)(ruido_hash((uint32_t)i * 2654435761u + semente) & 0xFFFFu) / 32768.0f) - 1.0f;
}

static float ruido_suave(float t, uint32_t semente)
{
    int i = (int)floorf(t);
    float f = t - (float)i;
    float u = f * f * (3.0f - 2.0f * f);
    return ruido_valor(i, semente) * (1.0f - u) + ruido_valor(i + 1, semente) * u;
}

static float CAM_DX, CAM_DY, CAM_GANHO;   /* deslocamento em pixels e ganho de brilho do quadro */

static void camera_atualiza(void)
{
    float t = G.t;
    CAM_DX = 1.1f * ruido_suave(t * 0.21f, 11u) + 0.45f * ruido_suave(t * 0.71f, 23u);
    CAM_DY = 0.7f * ruido_suave(t * 0.17f + 5.0f, 37u) + 0.3f * ruido_suave(t * 0.59f, 41u);
    CAM_GANHO = 1.0f + 0.018f * ruido_suave(t * 0.45f, 53u) + 0.008f * ruido_suave(t * 1.3f, 59u);
}

/* Sombra suave sob o item (objetos sobre a mesa). */
static void draw_shadow(uint32_t *fb, int x, int y, int w, int h)
{
    int cx = x + w / 2, cy = y + h - 3, rx = w * 45 / 100, ry = 7;
    for (int yy = -ry; yy <= ry; yy++)
        for (int xx = -rx; xx <= rx; xx++) {
            float d = (xx * xx) / (float)(rx * rx) + (yy * yy) / (float)(ry * ry);
            if (d > 1.0f) continue;
            int px = cx + xx, py = cy + yy;
            if (px < 0 || px >= SCREEN_W || py < 0 || py >= SCREEN_H) continue;
            uint32_t c = fb[py * SCREEN_W + px];
            float a = 0.45f * (1.0f - d);
            uint32_t r = (uint32_t)(((c >> 16) & 255) * (1 - a)), g = (uint32_t)(((c >> 8) & 255) * (1 - a)), b = (uint32_t)((c & 255) * (1 - a));
            fb[py * SCREEN_W + px] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
}

/* Desenha o sprite em (x,y) com largura w (altura pela proporcao), com transparencia e ganho de luz. */
static void blit_sprite(uint32_t *fb, const Sprite *sp, int x, int y, int w, const float *gain)
{
    int h = (int)((float)w * sp->h / sp->w + 0.5f);
    for (int yy = 0; yy < h; yy++) {
        int dy = y + yy;
        if (dy < 0 || dy >= SCREEN_H) continue;
        int sy = yy * sp->h / h;
        for (int xx = 0; xx < w; xx++) {
            int dx = x + xx;
            if (dx < 0 || dx >= SCREEN_W) continue;
            int sx = xx * sp->w / w;
            const uint8_t *p = &sp->px[(sy * sp->w + sx) * 4];
            if (p[3] == 0) continue;
            uint32_t d = fb[dy * SCREEN_W + dx];
            int a = p[3];
            int r = (int)(p[0] * gain[0]) * a / 255 + ((d >> 16) & 255) * (255 - a) / 255;
            int g = (int)(p[1] * gain[1]) * a / 255 + ((d >> 8) & 255) * (255 - a) / 255;
            int b = (int)(p[2] * gain[2]) * a / 255 + (d & 255) * (255 - a) / 255;
            if (r > 255) r = 255;
            if (g > 255) g = 255;
            if (b > 255) b = 255;
            fb[dy * SCREEN_W + dx] = 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
        }
    }
}

/* Olhos se adaptando: ao acender a luz, o quadro fica muito claro (com brilho nas altas luzes) e cai rapido.
   Cada canal e uma funcao so do valor (0..255) e do ganho k. Por isso o ganho vira uma tabela de 256
   entradas, recalculada so quando k muda de forma visivel (quantizado em 1/64). Antes, a conta de float
   rodava em todos os pixels a cada quadro, e com a luz acesa isso acontecia para sempre. */
static uint8_t lut_luz[256];
static int lut_luz_q = -1;

static void adapta_luz(uint32_t *fb)
{
    if (G.luz_apagada) return;
    float dt = G.t - G.adapt_t0;
    /* luz acesa: base mais clara (1.18) + bloom que se desfaz ao adaptar a vista */
    float k = 1.18f + 0.9f * expf(-dt * 2.2f);
    if (k < 1.01f) return;
    int q = (int)(k * 64.0f + 0.5f);
    if (q != lut_luz_q) {
        lut_luz_q = q;
        float kq = (float)q / 64.0f;
        for (int v = 0; v < 256; v++) {
            float x = (float)v;
            float y = x * kq + (x > 170.0f ? (x - 170.0f) * 0.5f * (kq - 1.0f) : 0.0f);
            lut_luz[v] = (uint8_t)(y > 255.0f ? 255 : (y < 0.0f ? 0 : (int)y));
        }
    }
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
        uint32_t c = fb[i];
        fb[i] = 0xFF000000u | ((uint32_t)lut_luz[(c >> 16) & 255] << 16)
                            | ((uint32_t)lut_luz[(c >> 8) & 255] << 8)
                            | (uint32_t)lut_luz[c & 255];
    }
}

static inline int c255(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }

/* Fundo da cabine com o deslocamento e o brilho do quadro: bilinear em inteiros (rapido). */
/* Interpolacao bilinear de 4 pixels em canais empacotados (vermelho+azul juntos, verde a parte).
   wx, wy de 0 a 256. Cada faixa fica abaixo de 65536, entao nada vaza entre canais. */
static inline uint32_t mistura_bilinear(uint32_t p, uint32_t q, uint32_t s, uint32_t t, int wx, int wy)
{
    const uint32_t M = 0xFF00FFu, G = 0x00FF00u;
    uint32_t iwx = 256u - (uint32_t)wx, iwy = 256u - (uint32_t)wy, uwx = (uint32_t)wx, uwy = (uint32_t)wy;
    uint32_t tr = (((p & M) * iwx + (q & M) * uwx) >> 8) & M;
    uint32_t br = (((s & M) * iwx + (t & M) * uwx) >> 8) & M;
    uint32_t tg = (((p & G) * iwx + (q & G) * uwx) >> 8) & G;
    uint32_t bg = (((s & G) * iwx + (t & G) * uwx) >> 8) & G;
    uint32_t rb = (((tr * iwy + br * uwy)) >> 8) & M;
    uint32_t gg = (((tg * iwy + bg * uwy)) >> 8) & G;
    return rb | gg;
}

static void draw_scene(uint32_t *fb)
{
    const uint32_t *bg = assets_fundo(G.view, G.luz_apagada);
    if (!bg) { fill_rect(fb, 0, 0, SCREEN_W, SCREEN_H, 0xFF000000u); return; }   /* arte da vista ainda nao existe */
    static int xs0[SCENE_W], xw[SCENE_W], ys0[SCENE_H], yw[SCENE_H];
    for (int x = 0; x < SCENE_W; x++) {
        float sx = (float)x - CAM_DX;
        if (sx < 0.0f) sx = 0.0f;
        if (sx > SCENE_W - 1.001f) sx = SCENE_W - 1.001f;
        xs0[x] = (int)sx;
        xw[x] = (int)((sx - (float)xs0[x]) * 256.0f);
    }
    for (int y = 0; y < SCENE_H; y++) {
        float sy = (float)y - CAM_DY;
        if (sy < 0.0f) sy = 0.0f;
        if (sy > SCENE_H - 1.001f) sy = SCENE_H - 1.001f;
        ys0[y] = (int)sy;
        yw[y] = (int)((sy - (float)ys0[y]) * 256.0f);
    }
    int gi = G.luz_apagada ? 256 : (int)(CAM_GANHO * 256.0f + 0.5f);
    for (int y = 0; y < SCENE_H; y++) {
        const uint32_t *r0 = bg + (size_t)ys0[y] * SCENE_W;
        const uint32_t *r1 = r0 + SCENE_W;
        int wy = yw[y];
        uint32_t *out = fb + (size_t)(y + SCENE_Y) * SCREEN_W;
        for (int x = 0; x < SCENE_W; x++) {
            int a = xs0[x], wx = xw[x];
            uint32_t c = mistura_bilinear(r0[a], r0[a + 1], r1[a], r1[a + 1], wx, wy);
            if (gi != 256) {          /* brilho da cena: ganho por canal */
                int r = c255((int)((c >> 16) & 255) * gi >> 8);
                int g = c255((int)((c >> 8) & 255) * gi >> 8);
                int b = c255((int)(c & 255) * gi >> 8);
                c = ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
            }
            out[x] = 0xFF000000u | c;
        }
    }
}

/* Radio, caderno e mapa ja estao desenhados no fundo da cabine: nao sao recortados.
   So as cartas (que chegam por baixo da porta) sao desenhadas como sprite. */
static void draw_items(uint32_t *fb)
{
    int ox = (int)lroundf(CAM_DX), oy = (int)lroundf(CAM_DY);   /* as cartas acompanham a mesa */
    for (int i = OB_LETTER0; i <= OB_LETTER1; i++) {   /* so as cartas tem sprite */
        if (!game_obj_visible(i)) continue;
        int x, y, w, h;
        game_item_rect(i, &x, &y, &w, &h);
        x += ox; y += oy;
        draw_shadow(fb, x, y, w, h);
        blit_sprite(fb, asset(AS_LETTER), x, y, w, light_gain[i]);
    }
}

/* Nome de cada item, mostrado ao lado do A quando o item esta escolhido. */
static const char *ROTULO[OB_COUNT] = {
    "Rádio", "Anotações", "Mapa", "Interruptor", "Como", "Carta", "Carta",
    "Persiana", "Garrafa", "Cano", "Garrafa 2", "Porta", "Rádio 2", "Armário", "Mapa 2",
    "Quadro", "Extintor", "Cadeira", "Quadro elétrico"
};

/* Botao A acima do item escolhido, com o nome ao lado (faixa escura atras do texto). */
static void draw_prompt(uint32_t *fb)
{
    int sel = game_target();
    if ((G.scene != SC_CABIN && G.scene != SC_RADIO) || sel < 0 || sel >= OB_COUNT) return;
    int x, y, w, h;
    if (!game_item_rect(sel, &x, &y, &w, &h)) return;
    const int size = 24, gap = 8, pad = 6, scale = 2;
    const char *txt = ROTULO[sel] ? ROTULO[sel] : "Objeto";
    int tw = font_width(txt, scale);
    int th = 14 * scale;                         /* altura da fonte (8x14 ampliada) */
    int bh = th > size ? th : size;              /* altura da linha: A e texto */
    int total = size + gap + tw + 2 * pad;
    int left = x + w / 2 - total / 2;
    if (left < 4) left = 4;
    if (left + total > SCREEN_W - 4) left = SCREEN_W - 4 - total;
    int top = y - bh - 4;            /* logo acima do topo do item, de fora */
    if (top < 4) top = 4;
    /* faixa escura atras do texto, com a mesma altura da linha */
    fill_rect(fb, left + size + gap, top, tw + 2 * pad, bh, 0xE6000000u);
    blit_sprite(fb, asset(AS_BTN_A), left, top + (bh - size) / 2, size, (float[3]){1, 1, 1});
    font_draw(fb, left + size + gap + pad, top + (bh - th) / 2, txt, 0xFFFFFF, scale);
}

/* Copia de s os primeiros n bytes revelados (sem cortar um caractere UTF-8 no meio). */
static void prefixo_revelado(const char *s, char *out, size_t cap)
{
    size_t len = strlen(s);
    size_t n = (size_t)G.rev;
    if (n > len) n = len;
    if (n >= cap) n = cap - 1;
    while (n > 0 && n < len && (((unsigned char)s[n]) & 0xC0) == 0x80) n--;
    memcpy(out, s, n);
    out[n] = 0;
}

/* Faixa inferior (legenda): o texto quebra em linhas e a faixa cresce com ele, sem cortar. */
#define BAND_W 880
#define BAND_LH 18
static int band_top(const char *full)
{
    int n = text_lines(full, BAND_W, 1);
    int bh = n * BAND_LH + 16;
    if (bh < 28) bh = 28;
    return SCREEN_H - bh;
}

static void band_text(uint32_t *fb, const char *full, const char *shown, uint32_t color)
{
    int top = band_top(full);
    fill_rect(fb, 0, top, SCREEN_W, SCREEN_H - top, 0xFF000000u);
    font_wrap(fb, (SCREEN_W - BAND_W) / 2, top + 8, BAND_W, BAND_LH, shown, color, 1);
}

static void draw_message(uint32_t *fb)
{
    if (G.scene != SC_CABIN) return;
    /* aviso temporario > ligacao na linha > pensamento do locutor */
    char shown[TEXT_MAX * 2];
    if (G.msg_t > 0) { prefixo_revelado(G.msg, shown, sizeof shown); band_text(fb, G.msg, shown, 0xFFFFFF); return; }
    if (game_pending_case() >= 0) {
        const char *h = "Ligação na linha. Selecione o rádio com o D-pad e aperte E.";
        band_text(fb, h, h, 0xFFFFFF);
        return;
    }
    const char *th = game_thought();
    if (th) {
        prefixo_revelado(th, shown, sizeof shown);
        band_text(fb, th, shown, 0xBBBBBB);
        if (G.interlude_active)
            font_draw(fb, SCREEN_W - 132, band_top(th) - 18, "E: continuar", 0xFFFFFF, 1);
    }
}

static void blend_rect(uint32_t *fb, int x, int y, int w, int h, uint32_t c, float a)
{
    for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + w; xx++) {
            if (xx < 0 || xx >= SCREEN_W || yy < 0 || yy >= SCREEN_H) continue;
            uint32_t d = fb[yy * SCREEN_W + xx];
            int r = (int)(((c >> 16) & 255) * a + ((d >> 16) & 255) * (1 - a));
            int g = (int)(((c >> 8) & 255) * a + ((d >> 8) & 255) * (1 - a));
            int b = (int)((c & 255) * a + (d & 255) * (1 - a));
            fb[yy * SCREEN_W + xx] = 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
        }
}

static void stroke_rect(uint32_t *fb, int x, int y, int w, int h, int t, uint32_t c)
{
    fill_rect(fb, x, y, w, t, c);
    fill_rect(fb, x, y + h - t, w, t, c);
    fill_rect(fb, x, y, t, h, c);
    fill_rect(fb, x + w - t, y, t, h, c);
}

/* Fala: na faixa inferior, no mesmo lugar do aviso "sem ligacao": "Nome: Fala".
   Escolhas: tres retangulos retos a esquerda; a selecionada cresce e as outras diminuem. */
static void draw_radio(uint32_t *fb)
{
    const Stage *s = NULL;
    char shown[TEXT_MAX];
    char linha[TEXT_MAX];
    const char *full;
    shown[0] = 0;
    linha[0] = 0;
    if (G.dlg_case < 0) {
        full = "Só estática. Nenhuma ligação agora.";
        snprintf(shown, sizeof shown, "%s", full);
    } else {
        CaseRt *c = &G.cases[G.dlg_case];
        s = &c->def->st[c->si];
        if (G.dlg_phase == 2) {
            full = G.result;
            prefixo_revelado(G.result, shown, sizeof shown);
        } else {                          /* uma fala por vez: "Nome: 'fala'" */
            int len;
            const char *lin = game_fala_linha(s, G.fala_i, &len);
            if (len >= (int)sizeof linha) len = (int)sizeof linha - 1;
            memcpy(linha, lin, (size_t)len);
            linha[len] = 0;
            full = linha;
            int n = (int)G.typed;
            if (G.dlg_phase >= 1) n = len;
            if (n > len) n = len;
            while (n > 0 && n < len && (((unsigned char)linha[n]) & 0xC0) == 0x80) n--;
            memcpy(shown, linha, (size_t)n);
            shown[n] = 0;
        }
    }
    band_text(fb, full, shown, 0xFFFFFF);
    if (s && G.dlg_phase == 0) {          /* fala ainda em curso ou terminada, esperando E */
        int len;
        game_fala_linha(s, G.fala_i, &len);
        if (G.typed >= len) {
            bool mais = G.fala_i + 1 < game_fala_total(s);
            font_draw(fb, RADIO_OPT_X, RADIO_OPT_Y, mais ? "E: próxima fala" : "E: responder", 0xFFFFFF, 1);
        }
        return;
    }
    if (!s) return;

    if (G.dlg_phase >= 1) {               /* pergunta logo acima das opcoes, com fundo para ler */
        int qn = text_lines(s->question, RADIO_OPT_W, 1);
        int qy = RADIO_OPT_Y - 14 - qn * 18;
        if (qy < 40) qy = 40;
        blend_rect(fb, RADIO_OPT_X - 12, qy - 8, RADIO_OPT_W + 24, qn * 18 + 14, 0x000000u, 0.6f);
        font_wrap(fb, RADIO_OPT_X, qy, RADIO_OPT_W, 18, s->question, 0xFFFFFF, 1);
    }

    if (G.dlg_phase == 1) {
        bool foco_mesa = game_target() >= 0;   /* com um item da mesa escolhido, nenhuma opcao fica em destaque */
        for (int i = 0; i < game_opt_count(s); i++) {
            int oy, oh;
            game_opt_box(i, &oy, &oh);
            bool sel = (i == G.sel) && !foco_mesa;
            int x, w, y, h;
            if (sel) { x = RADIO_OPT_X; w = RADIO_OPT_W; y = oy - 4; h = oh + 8; }
            else     { x = RADIO_OPT_X + 30; w = RADIO_OPT_W - 60; y = oy; h = oh; }
            blend_rect(fb, x, y, w, h, 0x000000u, sel ? 0.85f : 0.55f);
            stroke_rect(fb, x, y, w, h, sel ? 2 : 1, 0xFFFFFFu);
            char label[256];
            game_opt_label(s, i, label, sizeof label);
            int lines = text_lines(label, w - 28, 1);
            font_wrap(fb, x + 14, y + (h - lines * 16) / 2, w - 28, 16, label, 0xFFFFFF, 1);
        }
        if (G.timer_on && s->secs - G.timer > 3.0f) {
            const char *esp = "... esperando sua resposta";
            font_draw(fb, SCREEN_W - 16 - font_width(esp, 1), band_top(full) - 20, esp, 0xBBBBBB, 1);
        }
    }
    if (G.dlg_phase == 2)
        font_draw(fb, RADIO_OPT_X, RADIO_OPT_Y, "E: continuar", 0xFFFFFF, 1);
}

static void draw_letter(uint32_t *fb)
{
    int big = strlen(G.read_text) > 120;
    int y = big ? 120 : 180, h = big ? 360 : 220;
    darken(fb, 0.6f);
    fill_rect(fb, 230, y, 500, h, 0xFFE6DFC8u);
    char parcial[TEXT_MAX * 2];
    prefixo_revelado(G.read_text, parcial, sizeof parcial);
    font_wrap(fb, 260, y + 40, 440, 22, parcial, 0xFF222222u, 1);
    font_draw(fb, 260, y + h - 30, "E: fechar", 0xFF555555u, 1);
}

static void draw_over(uint32_t *fb)
{
    darken(fb, 0.15f);
    int w = font_width(G.over_title, 4);
    font_draw(fb, SCREEN_W / 2 - w / 2, 240, G.over_title, 0xC01818, 4);
    w = font_width(G.over_sub, 2);
    font_draw(fb, SCREEN_W / 2 - w / 2, 320, G.over_sub, 0xCCCCCC, 2);
}

/* Copia um quadro 960x540 para a tela logica. */
static void blit_quadro(uint32_t *fb, const uint32_t *src)
{
    for (int y = 0; y < SCENE_H; y++)
        for (int x = 0; x < SCENE_W; x++)
            fb[y * SCREEN_W + x] = src[y * SCENE_W + x];
}

/* Menu: quadro claro, ou escuro durante os pulsos; botao A na opcao escolhida. */
static void draw_menu(uint32_t *fb)
{
    int escuro = G.flick_idx >= 0 && G.flick_idx % 2 == 0;
    blit_quadro(fb, anim_frame(escuro ? AN_MENU_ESCURO : AN_MENU_CLARO));
    static const int OPC_Y[4] = {401, 432, 462, 493};   /* centro de cada linha do menu */
    int y = OPC_Y[G.menu_sel];
    blit_sprite(fb, asset(AS_BTN_A), 14, y - 12, 24, (float[3]){1, 1, 1});
}

/* Mapa: so a imagem, com B e Sair no canto inferior esquerdo. Sem viagens. */
static void draw_map_imagem(uint32_t *fb)
{
    blit_quadro(fb, anim_frame(G.luz_apagada ? AN_MAPA_ESCURO : AN_MAPA));
    blit_sprite(fb, asset(AS_BTN_B), 16, 486, 26, (float[3]){1, 1, 1});
    font_draw(fb, 50, 492, "Sair", 0xFFFFFF, 2);
}

void renderer_frame(uint32_t *fb)
{
    static bool escuro_atual = false;
    if (G.luz_apagada != escuro_atual) {
        escuro_atual = G.luz_apagada;
        relight_for(escuro_atual);
    }
    if (G.scene == SC_MENU) { draw_menu(fb); return; }
    if (G.scene == SC_MAP) { draw_map_imagem(fb); return; }   /* mapa na mesma luz da cabine */
    camera_atualiza();
    draw_scene(fb);                       /* cobre a tela inteira (960x540) */
    if (!assets_fundo(G.view, G.luz_apagada)) {   /* vista sem arte: aviso no lugar da cena */
        static const char *nomes[VIEW_COUNT] = {"Frente", "Esquerda", "Direita", "Trás"};
        const char *nome = (G.view >= 0 && G.view < VIEW_COUNT) ? nomes[G.view] : "Desconhecida";
        char aviso[96];
        snprintf(aviso, sizeof aviso, "Vista %s: imagem ainda indisponivel", nome);
        font_draw(fb, SCREEN_W / 2 - font_width(aviso, 2) / 2, SCREEN_H / 2, aviso, 0x888888u, 2);
    }
    adapta_luz(fb);
    draw_items(fb);
    draw_prompt(fb);
    if (G.scene == SC_RADIO) draw_radio(fb);
    if (G.scene == SC_LETTER) draw_letter(fb);
    if (G.scene == SC_OVER) draw_over(fb);
    draw_message(fb);
}
