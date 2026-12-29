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

/* Olhos se adaptando: ao acender a luz, o quadro fica muito claro (com brilho nas altas luzes) e cai rapido. */
static void adapta_luz(uint32_t *fb)
{
    if (G.luz_apagada) return;
    float dt = G.t - G.adapt_t0;
    float k = 1.0f + 0.9f * expf(-dt * 2.2f);
    if (k < 1.01f) return;
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
        uint32_t c = fb[i];
        float ch[3] = {(float)((c >> 16) & 255), (float)((c >> 8) & 255), (float)(c & 255)};
        for (int j = 0; j < 3; j++) {
            float v = ch[j] * k + (ch[j] > 170.0f ? (ch[j] - 170.0f) * 0.5f * (k - 1.0f) : 0.0f);
            ch[j] = v > 255.0f ? 255.0f : v;
        }
        fb[i] = 0xFF000000u | ((uint32_t)ch[0] << 16) | ((uint32_t)ch[1] << 8) | (uint32_t)ch[2];
    }
}

static void draw_scene(uint32_t *fb)
{
    const uint32_t *bg = assets_background();
    for (int y = 0; y < SCENE_H; y++)
        for (int x = 0; x < SCENE_W; x++)
            fb[(y + SCENE_Y) * SCREEN_W + x] = bg[y * SCENE_W + x];
    /* mesma escala 1:1: a cena ocupa 960 x 540 */
}

/* Radio, caderno e mapa ja estao desenhados no fundo da cabine: nao sao recortados.
   So as cartas (que chegam por baixo da porta) sao desenhadas como sprite. */
static void draw_items(uint32_t *fb)
{
    for (int i = OB_LETTER0; i < OB_COUNT; i++) {
        if (!game_obj_visible(i)) continue;
        int x, y, w, h;
        game_item_rect(i, &x, &y, &w, &h);
        draw_shadow(fb, x, y, w, h);
        blit_sprite(fb, asset(AS_LETTER), x, y, w, light_gain[i]);
    }
}

/* Nome de cada item, mostrado ao lado do A quando o item esta escolhido. */
static const char *ROTULO[OB_COUNT] = {
    "Rádio", "Anotações", "Mapa", "Interruptor", "Como", "Carta", "Carta"
};

/* Botao A acima do item escolhido, com o nome ao lado (faixa escura atras do texto). */
static void draw_prompt(uint32_t *fb)
{
    int sel = game_target();
    if (G.scene != SC_CABIN || sel < 0) return;
    int x, y, w, h;
    game_item_rect(sel, &x, &y, &w, &h);
    const int size = 24, gap = 8, pad = 6, scale = 2;
    const char *txt = ROTULO[sel];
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

static void draw_message(uint32_t *fb)
{
    if (G.scene != SC_CABIN) return;
    /* aviso temporario tem prioridade; sem ele, lembra enquanto houver ligacao na linha */
    const char *txt = NULL;
    if (G.msg_t > 0) txt = G.msg;
    else if (game_pending_case() >= 0) txt = "Ligação na linha. Selecione o rádio com o D-pad e aperte E.";
    if (!txt) return;
    int w = font_width(txt, 1);
    fill_rect(fb, 0, SCREEN_H - 28, SCREEN_W, 28, 0xFF000000u);
    font_draw(fb, SCREEN_W / 2 - w / 2, SCREEN_H - 20, txt, 0xFFFFFF, 1);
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
    const int ox = RADIO_OPT_X, ow = RADIO_OPT_W, oh = RADIO_OPT_H;
    const int step = RADIO_OPT_STEP, oy0 = RADIO_OPT_Y;
    const int by = SCREEN_H - 28;

    const Stage *s = NULL;
    char shown[TEXT_MAX];
    const char *full;
    shown[0] = 0;
    if (G.dlg_case < 0) {
        full = "Só estática. Nenhuma ligação agora.";
        snprintf(shown, sizeof shown, "%s", full);
    } else {
        CaseRt *c = &G.cases[G.dlg_case];
        s = &c->def->st[c->si];
        full = s->text;
        if (G.dlg_phase == 2) {
            full = G.result;
            snprintf(shown, sizeof shown, "%s", G.result);
        } else {
            int len = (int)strlen(s->text);
            int n = (int)G.typed;
            if (G.dlg_phase >= 1) n = len;
            if (n > len) n = len;
            while (n > 0 && n < len && (((unsigned char)s->text[n]) & 0xC0) == 0x80) n--;
            memcpy(shown, s->text, (size_t)n);
            shown[n] = 0;
        }
    }

    /* faixa inferior: mesmo lugar e estilo do aviso de mensagem */
    fill_rect(fb, 0, by, SCREEN_W, 28, 0xFF000000u);
    int fw = font_width(full, 1);
    if (fw > SCREEN_W - 20) fw = SCREEN_W - 20;
    font_draw(fb, SCREEN_W / 2 - fw / 2, by + 7, shown, 0xFFFFFF, 1);

    if (!s || G.dlg_phase == 0) return;

    if (G.dlg_phase >= 1) font_wrap(fb, 40, 130, 380, 18, s->question, 0xFFFFFF, 1);

    if (G.dlg_phase == 1) {
        for (int i = 0; i < s->nopts; i++) {
            int sel = i == G.sel;
            int w = sel ? ow : ow - 60;            /* selecionada cresce, as outras diminuem */
            int h = sel ? oh + 8 : oh - 4;
            int cy = oy0 + i * step + oh / 2;
            int x = ox + (ow - w) / 2;
            int y = cy - h / 2;
            blend_rect(fb, x, y, w, h, 0x000000u, sel ? 0.85f : 0.55f);
            stroke_rect(fb, x, y, w, h, sel ? 2 : 1, 0xFFFFFFu);
            char label[256];
            snprintf(label, sizeof label, "%d  %s", i + 1, s->opt[i]);
            font_wrap(fb, x + 14, y + (h - 14) / 2, w - 28, 16, label, 0xFFFFFF, 1);
        }
        if (G.timer_on && s->secs - G.timer > 3.0f) {
            const char *esp = "... esperando sua resposta";
            font_draw(fb, SCREEN_W - 16 - font_width(esp, 1), by - 20, esp, 0xBBBBBB, 1);
        }
    }
    if (G.dlg_phase == 2)
        font_draw(fb, 40, 130, "E: continuar", 0xFFFFFF, 1);
}

static void draw_letter(uint32_t *fb)
{
    int big = strlen(G.read_text) > 120;
    int y = big ? 120 : 180, h = big ? 360 : 220;
    darken(fb, 0.6f);
    fill_rect(fb, 230, y, 500, h, 0xFFE6DFC8u);
    font_wrap(fb, 260, y + 40, 440, 22, G.read_text, 0xFF222222u, 1);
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
    if (G.trans_t >= 0.0f) {
        /* 5 quadros em 200 ms: entrada do cabine_00 ao mapa; saida ao contrario */
        static const AnimId SEQ[5] = {AN_CABINE0, AN_CABINE1, AN_CABINE2, AN_CABINE3, AN_MAPA};
        int k = (int)(G.trans_t / 0.04f);
        if (k > 4) k = 4;
        blit_quadro(fb, anim_frame(G.trans_dir > 0 ? SEQ[k] : SEQ[4 - k]));
        return;
    }
    if (G.scene == SC_MENU) { draw_menu(fb); return; }
    if (G.scene == SC_MAP) { draw_map_imagem(fb); return; }
    fill_rect(fb, 0, 0, SCREEN_W, SCREEN_H, 0xFF000000u);
    draw_scene(fb);
    adapta_luz(fb);
    draw_items(fb);
    draw_prompt(fb);
    if (G.scene == SC_RADIO) draw_radio(fb);
    if (G.scene == SC_LETTER) draw_letter(fb);
    if (G.scene == SC_OVER) draw_over(fb);
    draw_message(fb);
}
