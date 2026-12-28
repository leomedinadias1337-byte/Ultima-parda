/* Fichas dos personagens, expressoes e posicoes de sprite. */
#ifndef INTERVALO_CHARS_H
#define INTERVALO_CHARS_H

#include <stdint.h>

typedef enum {
    CH_BENTO = 0, CH_LIA, CH_ALINE, CH_REGINALDO, CH_SOLANGE,
    CH_TONICO, CH_GABRIEL, CH_RIQUE, CH_BEATRIZ, CH_COUNT
} CharId;

typedef enum {
    EX_NEUTRA = 0, EX_SERIA, EX_FELIZ, EX_NERVOSA, EX_TRISTE, EX_IRRITADA, EX_ASSUSTADA, EX_COUNT
} Expr;

typedef enum { POS_ESQ = 0, POS_CEN, POS_DIR } Pos;

typedef struct {
    const char *chave;   /* nome usado nos arquivos .vn */
    const char *nome;
    const char *papel;
    const char *ficha;
    uint32_t pele, cabelo, roupa, detalhe;
    int acess;           /* 0 nenhum, 1 oculos, 2 bone, 3 jaqueta com zíper */
} CharInfo;

extern const CharInfo CHARS[CH_COUNT];

int char_by_key(const char *chave);
int expr_by_name(const char *nome);
int pos_by_name(const char *nome);
const char *rel_nome(int nivel);

#endif
