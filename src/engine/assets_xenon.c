/* Recursos embutidos no executavel do Xbox 360 (gerado a partir de assets/). */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define EMBED(sym, path) \
    __asm__(".section .rodata\n.balign 16\n.global " #sym "\n" #sym ":\n" \
            ".incbin \"" path "\"\n.global " #sym "_end\n" #sym "_end:\n.previous\n"); \
    extern const uint8_t sym[]; extern const uint8_t sym##_end[];

EMBED(emb_cabine, "assets/xenon/cabine.rgb")
EMBED(emb_cabine_escuro, "assets/xenon/cabine_escuro.rgb")
EMBED(emb_anim_menu_claro, "assets/xenon/anim_menu_claro.rgb")
EMBED(emb_anim_menu_escuro, "assets/xenon/anim_menu_escuro.rgb")
EMBED(emb_anim_cabine_00, "assets/xenon/anim_cabine_00.rgb")
EMBED(emb_anim_cabine_01, "assets/xenon/anim_cabine_01.rgb")
EMBED(emb_anim_cabine_02, "assets/xenon/anim_cabine_02.rgb")
EMBED(emb_anim_cabine_03, "assets/xenon/anim_cabine_03.rgb")
EMBED(emb_anim_mapa_final, "assets/xenon/anim_mapa_final.rgb")
EMBED(emb_anim_mapa_escuro, "assets/xenon/anim_mapa_escuro.rgb")
EMBED(emb_radio, "assets/xenon/radio.rgba")
EMBED(emb_radio_sel, "assets/xenon/radio_sel.rgba")
EMBED(emb_notebook, "assets/xenon/notebook.rgba")
EMBED(emb_notebook_sel, "assets/xenon/notebook_sel.rgba")
EMBED(emb_map, "assets/xenon/map.rgba")
EMBED(emb_map_sel, "assets/xenon/map_sel.rgba")
EMBED(emb_letter, "assets/xenon/letter.rgba")
EMBED(emb_letter_sel, "assets/xenon/letter_sel.rgba")
EMBED(emb_btn_a, "assets/xenon/btn_a.rgba")
EMBED(emb_btn_b, "assets/xenon/btn_b.rgba")
EMBED(emb_view_esq_clara, "assets/xenon/views/esq_clara.rgb")
EMBED(emb_view_esq_escura, "assets/xenon/views/esq_escura.rgb")
EMBED(emb_view_dir_clara, "assets/xenon/views/dir_clara.rgb")
EMBED(emb_view_dir_escura, "assets/xenon/views/dir_escura.rgb")
EMBED(emb_view_tras_clara, "assets/xenon/views/tras_clara.rgb")
EMBED(emb_view_tras_escura, "assets/xenon/views/tras_escura.rgb")

typedef struct { const char *name; const uint8_t *beg, *end; } Blob;
static const Blob blobs[] = {
    {"cabine", emb_cabine, emb_cabine_end},
    {"cabine_escuro", emb_cabine_escuro, emb_cabine_escuro_end},
    {"anim_menu_claro", emb_anim_menu_claro, emb_anim_menu_claro_end},
    {"anim_menu_escuro", emb_anim_menu_escuro, emb_anim_menu_escuro_end},
    {"anim_cabine_00", emb_anim_cabine_00, emb_anim_cabine_00_end},
    {"anim_cabine_01", emb_anim_cabine_01, emb_anim_cabine_01_end},
    {"anim_cabine_02", emb_anim_cabine_02, emb_anim_cabine_02_end},
    {"anim_cabine_03", emb_anim_cabine_03, emb_anim_cabine_03_end},
    {"anim_mapa_final", emb_anim_mapa_final, emb_anim_mapa_final_end},
    {"anim_mapa_escuro", emb_anim_mapa_escuro, emb_anim_mapa_escuro_end},
    {"radio", emb_radio, emb_radio_end},
    {"radio_sel", emb_radio_sel, emb_radio_sel_end},
    {"notebook", emb_notebook, emb_notebook_end},
    {"notebook_sel", emb_notebook_sel, emb_notebook_sel_end},
    {"map", emb_map, emb_map_end},
    {"map_sel", emb_map_sel, emb_map_sel_end},
    {"letter", emb_letter, emb_letter_end},
    {"letter_sel", emb_letter_sel, emb_letter_sel_end},
    {"btn_a", emb_btn_a, emb_btn_a_end},
    {"btn_b", emb_btn_b, emb_btn_b_end},
    {"views/esq_clara", emb_view_esq_clara, emb_view_esq_clara_end},
    {"views/esq_escura", emb_view_esq_escura, emb_view_esq_escura_end},
    {"views/dir_clara", emb_view_dir_clara, emb_view_dir_clara_end},
    {"views/dir_escura", emb_view_dir_escura, emb_view_dir_escura_end},
    {"views/tras_clara", emb_view_tras_clara, emb_view_tras_clara_end},
    {"views/tras_escura", emb_view_tras_escura, emb_view_tras_escura_end},
};

/* devolve o bloco embutido pelo nome, ou NULL */
const uint8_t *embedded_blob(const char *name, size_t *len)
{
    for (size_t i = 0; i < sizeof blobs / sizeof blobs[0]; i++)
        if (strcmp(blobs[i].name, name) == 0) {
            *len = (size_t)(blobs[i].end - blobs[i].beg);
            return blobs[i].beg;
        }
    return NULL;
}
