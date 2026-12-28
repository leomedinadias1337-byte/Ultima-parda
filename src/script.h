/* Roteiro: carregador de arquivos .vn (texto embutido no binario) e tabelas de execucao. */
#ifndef INTERVALO_SCRIPT_H
#define INTERVALO_SCRIPT_H

#include <stdint.h>

#define OP_MAX 4096
#define OPT_POOL_MAX 1024
#define OPT_BLOCK_MAX 8
#define POOL_BYTES 131072
#define LABEL_MAX 512
#define NAME_LEN 32
#define SYM_MAX 128
#define CLUE_MAX 48

typedef enum { COND_NONE = 0, COND_FLAG, COND_NOTFLAG, COND_REL } CondKind;
typedef enum { REL_GE = 0, REL_LT, REL_EQ } RelOp;

typedef struct {
    CondKind kind;
    int sym;     /* COND_FLAG / COND_NOTFLAG */
    int who;     /* COND_REL: personagem */
    RelOp relop;
    int val;
} Cond;

typedef enum {
    OP_SAY = 0, OP_NARR, OP_CHOICE, OP_VISITS, OP_JUMP, OP_IF, OP_SETF, OP_CLRF,
    OP_REL, OP_CLUE, OP_BG, OP_SHOW, OP_HIDE, OP_SFX, OP_FIM
} OpKind;

/* Campos por tipo:
   SAY: a=personagem, b=texto | NARR: b=texto | CHOICE/VISITS: a=primeira opcao, b=quantidade
   JUMP: a=destino | IF: cond, a=destino | SETF/CLRF: a=flag | REL: a=personagem, b=delta
   CLUE: a=indice da pista | BG: a=cenario | SHOW: a=personagem, b=expressao, c=posicao
   HIDE: a=personagem | SFX: a=som | FIM: a=titulo, b=corpo */
typedef struct {
    OpKind kind;
    int a, b, c;
    Cond cond;
} Op;

typedef struct {
    int text;
    int target;
    int cost;
    Cond cond;
} Option;

typedef struct {
    char id[NAME_LEN];
    int titulo, texto, fonte, horario;   /* offsets no pool de textos */
    char conflito_nome[NAME_LEN];
    int conflito;                        /* indice da pista em conflito, resolvido no carregamento */
} Clue;

typedef struct {
    Op ops[OP_MAX];
    int nops;
    Option opts[OPT_POOL_MAX];
    int nopts;
    char pool[POOL_BYTES];
    int pool_len;
    char labels[LABEL_MAX][NAME_LEN];
    int label_op[LABEL_MAX];
    int nlabels;
    char syms[SYM_MAX][NAME_LEN];
    int nsyms;
    Clue clues[CLUE_MAX];
    int nclues;
    int nlines;          /* falas e narracoes do capitulo */
    int errors;
    char err[256];
} Script;

/* Carrega o texto de um capitulo. Retorna 0 ou -1 (mensagem em s->err, com numero da linha). */
int script_load(Script *s, const char *fonte, const char *nome);
const char *script_text(const Script *s, int off);
int script_find_label(const Script *s, const char *nome);
int script_sym(Script *s, const char *nome, int criar);
int script_clue_index(const Script *s, const char *id);

#endif
