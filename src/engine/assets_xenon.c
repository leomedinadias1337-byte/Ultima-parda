/* Recursos embutidos no executavel do Xbox 360: a foto da cabine e os sprites entram
   no .rodata via .incbin. O console nao usa sistema de arquivos neste projeto. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define EMBED(sym, path)                                                          \
    __asm__(".section .rodata\n.balign 16\n.global " #sym "\n" #sym ":\n"         \
            ".incbin \"" path "\"\n.global " #sym "_end\n" #sym "_end:\n.previous\n"); \
    extern const uint8_t sym[]; extern const uint8_t sym##_end[];

EMBED(emb_cabine, "assets/xenon/cabine.rgb")
EMBED(emb_radio, "assets/xenon/radio.rgba")
EMBED(emb_radio_sel, "assets/xenon/radio_sel.rgba")
EMBED(emb_notebook, "assets/xenon/notebook.rgba")
EMBED(emb_notebook_sel, "assets/xenon/notebook_sel.rgba")
EMBED(emb_map, "assets/xenon/map.rgba")
EMBED(emb_map_sel, "assets/xenon/map_sel.rgba")
EMBED(emb_letter, "assets/xenon/letter.rgba")
EMBED(emb_letter_sel, "assets/xenon/letter_sel.rgba")
EMBED(emb_btn_a, "assets/xenon/btn_a.rgba")

typedef struct { const char *name; const uint8_t *beg, *end; } Blob;
static const Blob blobs[] = {
    {"cabine", emb_cabine, emb_cabine_end},
    {"radio", emb_radio, emb_radio_end}, {"radio_sel", emb_radio_sel, emb_radio_sel_end},
    {"notebook", emb_notebook, emb_notebook_end}, {"notebook_sel", emb_notebook_sel, emb_notebook_sel_end},
    {"map", emb_map, emb_map_end}, {"map_sel", emb_map_sel, emb_map_sel_end},
    {"letter", emb_letter, emb_letter_end}, {"letter_sel", emb_letter_sel, emb_letter_sel_end},
    {"btn_a", emb_btn_a, emb_btn_a_end},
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
