/* Carrega os quadros PPM de assets/anim e os guarda na memoria. */
#include "engine/anim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AW 960
#define AH 540
static const char *NOMES[AN_COUNT] = {
    "menu_claro", "menu_escuro", "cabine_00", "cabine_01", "cabine_02", "cabine_03", "mapa_final", "mapa_escuro"
};
static uint32_t *quadros[AN_COUNT];

#ifdef SP_XENON
const uint8_t *embedded_blob(const char *name, size_t *len);
static bool le_raw_embedded(const char *name, uint32_t *dst) {
    size_t len = 0;
    const uint8_t *raw = embedded_blob(name, &len);
    if (!raw || len != (size_t)AW * AH * 3) return false;
    for (int i = 0; i < AW * AH; i++)
        dst[i] = 0xFF000000u | ((uint32_t)raw[i * 3] << 16) | ((uint32_t)raw[i * 3 + 1] << 8) | raw[i * 3 + 2];
    return true;
}
#endif

#ifndef SP_XENON
static bool le_ppm(const char *path, uint32_t *dst) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    int w = 0, h = 0, mx = 0;
    if (fscanf(f, "P6 %d %d %d", &w, &h, &mx) != 3 || w != AW || h != AH || mx != 255) { fclose(f); return false; }
    fgetc(f);                         /* um espaco apos o cabecalho */
    unsigned char *buf = malloc((size_t)AW * AH * 3);
    bool ok = buf && fread(buf, 1, (size_t)AW * AH * 3, f) == (size_t)AW * AH * 3;
    fclose(f);
    if (ok)
        for (int i = 0; i < AW * AH; i++)
            dst[i] = 0xFF000000u | ((uint32_t)buf[i * 3] << 16) | ((uint32_t)buf[i * 3 + 1] << 8) | buf[i * 3 + 2];
    free(buf);
    return ok;
}

static bool le_raw_file(const char *path, uint32_t *dst) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    unsigned char *buf = (unsigned char *)malloc((size_t)AW * AH * 3);
    bool ok = buf && fread(buf, 1, (size_t)AW * AH * 3, f) == (size_t)AW * AH * 3 && fgetc(f) == EOF;
    fclose(f);
    if (ok)
        for (int i = 0; i < AW * AH; i++)
            dst[i] = 0xFF000000u | ((uint32_t)buf[i * 3] << 16) | ((uint32_t)buf[i * 3 + 1] << 8) | buf[i * 3 + 2];
    free(buf);
    return ok;
}
#endif

bool anim_load(const char *assets_dir) {
#ifdef SP_XENON
    (void)assets_dir;
#endif
    for (int i = 0; i < AN_COUNT; i++) {
        quadros[i] = malloc(sizeof(uint32_t) * AW * AH);
#ifdef SP_XENON
        char nome[64];
        snprintf(nome, sizeof nome, "anim_%s", NOMES[i]);
        if (!quadros[i] || !le_raw_embedded(nome, quadros[i])) return false;
#else
        char path[512];
        snprintf(path, sizeof path, "%s/anim/%s.ppm", assets_dir, NOMES[i]);
        if (!quadros[i]) return false;
        if (!le_ppm(path, quadros[i])) {
            snprintf(path, sizeof path, "%s/xenon/anim_%s.rgb", assets_dir, NOMES[i]);
            if (!le_raw_file(path, quadros[i])) return false;
        }
#endif
    }
    return true;
}

const uint32_t *anim_frame(AnimId id) {
    return (id >= 0 && id < AN_COUNT) ? quadros[id] : NULL;
}
