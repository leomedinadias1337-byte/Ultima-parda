/* Carrega os fundos da cabine (clara e escura) e os sprites .rgba do disco (PC) ou embutidos (Xbox 360). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine/assets.h"

static Sprite sprites[AS_COUNT];
static uint32_t *bg_clara;      /* luz acesa (cabine.ppm) */
static uint32_t *bg_escura;     /* luz apagada (cabine_escuro.ppm) */
static uint32_t *background;    /* cena atual, aponta para uma das duas */
static uint32_t *bg_vista[3][2];   /* [esquerda, direita, tras][clara, escura]; NULL = arte pendente */
static const char *sprite_names[AS_COUNT] = {
    "radio", "radio_sel", "notebook", "notebook_sel",
    "map", "map_sel", "letter", "letter_sel", "btn_a", "btn_b"
};

static uint32_t *rgb_para_argb(const uint8_t *raw, size_t n)
{
    uint32_t *out = malloc(n * sizeof(uint32_t));
    if (!out) return NULL;
    for (size_t i = 0; i < n; i++)
        out[i] = 0xFF000000u | ((uint32_t)raw[i * 3] << 16) | ((uint32_t)raw[i * 3 + 1] << 8) | raw[i * 3 + 2];
    return out;
}

#ifdef SP_XENON
const uint8_t *embedded_blob(const char *name, size_t *len);

static bool load_background(const char *name, uint32_t **dst)
{
    size_t n = (size_t)SCENE_W * (size_t)SCENE_H, len = 0;
    const uint8_t *raw = embedded_blob(name, &len);
    if (!raw || len != n * 3) return false;
    *dst = rgb_para_argb(raw, n);
    return *dst != NULL;
}

static bool load_sprite_embedded(const char *name, Sprite *sp)
{
    size_t len = 0;
    const uint8_t *b = embedded_blob(name, &len);
    if (!b || len < 8) return false;
    sp->w = (int)(b[0] | (b[1] << 8) | (b[2] << 16) | ((uint32_t)b[3] << 24));
    sp->h = (int)(b[4] | (b[5] << 8) | (b[6] << 16) | ((uint32_t)b[7] << 24));
    size_t n = (size_t)sp->w * (size_t)sp->h * 4;
    if (len != 8 + n) return false;
    sp->px = malloc(n);
    if (!sp->px) return false;
    memcpy(sp->px, b + 8, n);
    return true;
}
#else
static bool load_background(const char *dir, const char *file, uint32_t **dst)
{
    char path[512];
    snprintf(path, sizeof path, "%s/%s", dir, file);
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    int w = 0, h = 0, maxv = 0;
    if (fscanf(f, "P6 %d %d %d", &w, &h, &maxv) != 3 || w != SCENE_W || h != SCENE_H) { fclose(f); return false; }
    fgetc(f);
    size_t n = (size_t)w * (size_t)h;
    uint8_t *raw = malloc(n * 3);
    if (!raw || fread(raw, 1, n * 3, f) != n * 3) { free(raw); fclose(f); return false; }
    fclose(f);
    *dst = rgb_para_argb(raw, n);
    free(raw);
    return *dst != NULL;
}

/* O pacote-fonte tambem pode trazer apenas os RGB crus usados no Xbox.
   O leitor desktop aceita esse formato como fallback, sem exigir duplicatas PPM. */
static bool load_background_raw(const char *dir, const char *file, uint32_t **dst)
{
    char path[512];
    snprintf(path, sizeof path, "%s/%s", dir, file);
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    size_t n = (size_t)SCENE_W * (size_t)SCENE_H;
    uint8_t *raw = (uint8_t *)malloc(n * 3);
    bool ok = raw && fread(raw, 1, n * 3, f) == n * 3 && fgetc(f) == EOF;
    fclose(f);
    if (!ok) { free(raw); return false; }
    *dst = rgb_para_argb(raw, n);
    free(raw);
    return *dst != NULL;
}

static bool load_background_any(const char *dir, const char *ppm, const char *raw, uint32_t **dst)
{
    if (load_background(dir, ppm, dst)) return true;
    return load_background_raw(dir, raw, dst);
}

static bool load_sprite(const char *dir, const char *name, Sprite *sp)
{
    char path[512];
    snprintf(path, sizeof path, "%s/sprites/%s.rgba", dir, name);
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    int32_t hdr[2];
    if (fread(hdr, sizeof(int32_t), 2, f) != 2) { fclose(f); return false; }
    sp->w = hdr[0];
    sp->h = hdr[1];
    size_t n = (size_t)sp->w * (size_t)sp->h * 4;
    sp->px = malloc(n);
    bool ok = sp->px && fread(sp->px, 1, n, f) == n;
    fclose(f);
    return ok;
}
#endif

bool assets_load(const char *dir)
{
#ifdef SP_XENON
    (void)dir;
    if (!load_background("cabine", &bg_clara)) return false;
    if (!load_background("cabine_escuro", &bg_escura)) return false;
    /* vistas laterais: opcionais. Sem o bloco, a tela mostra o aviso de arte pendente. */
    static const char *ARQ_X[3][2] = {{"views/esq_clara", "views/esq_escura"},
                                      {"views/dir_clara", "views/dir_escura"},
                                      {"views/tras_clara", "views/tras_escura"}};
    for (int v = 0; v < 3; v++)
        for (int e = 0; e < 2; e++) {
            bg_vista[v][e] = NULL;
            load_background(ARQ_X[v][e], &bg_vista[v][e]);
        }
    background = bg_clara;   /* sem isto, assets_background() era NULL no Xbox e a luz travava em endereco 0 */
    for (int i = 0; i < AS_COUNT; i++)
        if (!load_sprite_embedded(sprite_names[i], &sprites[i])) return false;
#else
    if (!load_background_any(dir, "cabine.ppm", "xenon/cabine.rgb", &bg_clara)) return false;
    if (!load_background_any(dir, "cabine_escuro.ppm", "xenon/cabine_escuro.rgb", &bg_escura)) return false;
    /* vistas laterais: opcionais. Sem o arquivo, a tela mostra a aviso de arte pendente. */
    static const char *ARQ[3][2] = {{"views/esq_clara.ppm", "views/esq_escura.ppm"},
                                    {"views/dir_clara.ppm", "views/dir_escura.ppm"},
                                    {"views/tras_clara.ppm", "views/tras_escura.ppm"}};
    for (int v = 0; v < 3; v++)
        for (int e = 0; e < 2; e++) {
            bg_vista[v][e] = NULL;
            char raw_path[96];
            const char *stem = ARQ[v][e] + 6; /* remove "views/" */
            size_t stem_len = strlen(stem);
            if (stem_len >= 4) stem_len -= 4; /* remove ".ppm" */
            snprintf(raw_path, sizeof raw_path, "xenon/views/%.*s.rgb", (int)stem_len, stem);
            load_background_any(dir, ARQ[v][e], raw_path, &bg_vista[v][e]);
        }
    for (int i = 0; i < AS_COUNT; i++)
        if (!load_sprite(dir, sprite_names[i], &sprites[i])) return false;
#endif
    background = bg_clara;
    return true;
}

void assets_set_escuro(bool escuro)
{
    background = escuro ? bg_escura : bg_clara;
}

const Sprite *asset(AssetId id)
{
    return &sprites[id];
}

const uint32_t *assets_fundo(int view, bool escuro)
{
    if (view == 0) return escuro ? bg_escura : bg_clara;     /* frente: sempre existe */
    if (view >= 1 && view <= 3) return bg_vista[view - 1][escuro ? 1 : 0];
    return NULL;
}

const uint32_t *assets_background(void)
{
    return background;
}
