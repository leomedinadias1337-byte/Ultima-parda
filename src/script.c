#include "script.h"
#include "audio.h"
#include "chars.h"
#include "gfx.h"
#include "scenes.h"
#include "text.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_MAX_LEN 1024
#define OPT_TEXT_MAX 36
#define CLUE_TITLE_MAX 30
#define CLUE_TEXT_MAX 160

static void erro(Script *s, int linha, const char *msg, const char *extra) {
    if (s->errors == 0) {
        if (extra && *extra)
            snprintf(s->err, sizeof s->err, "linha %d: %s (%s)", linha, msg, extra);
        else
            snprintf(s->err, sizeof s->err, "linha %d: %s", linha, msg);
    }
    s->errors++;
}

static char *aparar(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
    return s;
}

static int nome_valido(const char *n) {
    if (!*n) return 0;
    for (const char *p = n; *p; p++)
        if (!(islower((unsigned char)*p) || isdigit((unsigned char)*p) || *p == '_')) return 0;
    return 1;
}

static int ncp(const char *s) {
    return utf8_len(s);
}

/* Separa por '|' no maximo em max campos; cada campo e aparado. Retorna a quantidade. */
static int separa(char *s, char *campos[], int max) {
    int n = 0;
    campos[n++] = s;
    for (char *p = s; *p; p++) {
        if (*p == '|' && n < max) {
            *p = 0;
            campos[n++] = p + 1;
        }
    }
    for (int i = 0; i < n; i++) campos[i] = aparar(campos[i]);
    return n;
}

/* Separa por espacos. Retorna a quantidade de tokens. */
static int tokens(char *s, char *toks[], int max) {
    int n = 0;
    char *p = s;
    while (*p && n < max) {
        while (isspace((unsigned char)*p)) p++;
        if (!*p) break;
        toks[n++] = p;
        while (*p && !isspace((unsigned char)*p)) p++;
        if (*p) *p++ = 0;
    }
    return n;
}

static int pool_add(Script *s, const char *txt) {
    size_t n = strlen(txt);
    if ((size_t)s->pool_len + n + 1 > POOL_BYTES) return -1;
    int off = s->pool_len;
    memcpy(s->pool + off, txt, n + 1);
    s->pool_len += (int)n + 1;
    return off;
}

const char *script_text(const Script *s, int off) {
    return (off >= 0 && off < s->pool_len) ? s->pool + off : "";
}

int script_sym(Script *s, const char *nome, int criar) {
    for (int i = 0; i < s->nsyms; i++)
        if (!strcmp(s->syms[i], nome)) return i;
    if (!criar || s->nsyms >= SYM_MAX) return -1;
    snprintf(s->syms[s->nsyms], NAME_LEN, "%s", nome);
    return s->nsyms++;
}

static int rotulo_obter(Script *s, const char *nome) {
    for (int i = 0; i < s->nlabels; i++)
        if (!strcmp(s->labels[i], nome)) return i;
    if (s->nlabels >= LABEL_MAX) return -1;
    snprintf(s->labels[s->nlabels], NAME_LEN, "%s", nome);
    s->label_op[s->nlabels] = -1;
    return s->nlabels++;
}

int script_find_label(const Script *s, const char *nome) {
    for (int i = 0; i < s->nlabels; i++)
        if (s->label_op[i] >= 0 && !strcmp(s->labels[i], nome)) return i;
    return -1;
}

int script_clue_index(const Script *s, const char *id) {
    for (int i = 0; i < s->nclues; i++)
        if (!strcmp(s->clues[i].id, id)) return i;
    return -1;
}

static Op *op_nova(Script *s, int linha, OpKind k) {
    if (s->nops >= OP_MAX) {
        erro(s, linha, "roteiro grande demais", NULL);
        return NULL;
    }
    Op *o = &s->ops[s->nops++];
    memset(o, 0, sizeof *o);
    o->kind = k;
    return o;
}

static Option *opcao_nova(Script *s, int linha) {
    if (s->nopts >= OPT_POOL_MAX) {
        erro(s, linha, "opcoes demais no roteiro", NULL);
        return NULL;
    }
    Option *o = &s->opts[s->nopts++];
    memset(o, 0, sizeof *o);
    return o;
}

/* Condicoes: "flag", "!flag" ou "rel_personagem>=N" (tambem < e =). */
static void cond_parse(Script *s, int linha, const char *t, Cond *c) {
    memset(c, 0, sizeof *c);
    if (!*t) return;
    if (t[0] == '!') {
        c->kind = COND_NOTFLAG;
        c->sym = script_sym(s, t + 1, 1);
        if (c->sym < 0) erro(s, linha, "condicao invalida", t);
        return;
    }
    if (!strncmp(t, "rel_", 4)) {
        const char *p = t + 4;
        char nm[NAME_LEN];
        int k = 0;
        while (*p && *p != '<' && *p != '>' && *p != '=' && k < NAME_LEN - 1) nm[k++] = *p++;
        nm[k] = 0;
        int who = char_by_key(nm);
        if (who < 0) { erro(s, linha, "personagem desconhecido em condicao", nm); return; }
        if (p[0] == '>' && p[1] == '=') { c->relop = REL_GE; p += 2; }
        else if (p[0] == '<') { c->relop = REL_LT; p++; }
        else if (p[0] == '=') { c->relop = REL_EQ; p++; }
        else { erro(s, linha, "operador de condicao invalido", t); return; }
        c->kind = COND_REL;
        c->who = who;
        c->val = atoi(p);
        return;
    }
    c->kind = COND_FLAG;
    c->sym = script_sym(s, t, 1);
    if (c->sym < 0) erro(s, linha, "condicao invalida", t);
}

static int texto_cabe(const char *txt, int max_linhas) {
    uint16_t cps[TEXT_MAX];
    TextLine ln[8];
    int n = utf8_decode(txt, cps, TEXT_MAX);
    return text_layout(cps, n, DIALOGO_COLS, ln, 8) <= max_linhas;
}

static void opcao(Script *s, int linha, char *t, int bloco) {
    Op *op = &s->ops[bloco];
    int visita = op->kind == OP_VISITS;
    char *campos[4];
    int n = separa(t + 2, campos, 4);
    int minimo = visita ? 3 : 2;
    if (n < minimo) { erro(s, linha, "opcao incompleta", t); return; }
    if (!*campos[0] || ncp(campos[0]) > OPT_TEXT_MAX) {
        erro(s, linha, "texto da opcao vazio ou com mais de 36 caracteres", campos[0]);
        return;
    }
    if (!nome_valido(campos[1])) { erro(s, linha, "rotulo de destino invalido", campos[1]); return; }
    if (op->b >= OPT_BLOCK_MAX) { erro(s, linha, "opcoes demais neste bloco", NULL); return; }
    Option *o = opcao_nova(s, linha);
    if (!o) return;
    o->text = pool_add(s, campos[0]);
    o->target = rotulo_obter(s, campos[1]);
    int ci = 2;
    if (visita) {
        for (char *d = campos[2]; *d; d++)
            if (!isdigit((unsigned char)*d)) { erro(s, linha, "custo em minutos invalido", campos[2]); return; }
        o->cost = atoi(campos[2]);
        ci = 3;
    }
    if (n > ci && *campos[ci]) cond_parse(s, linha, campos[ci], &o->cond);
    op->b++;
}

static void diretiva(Script *s, char *t, int linha, int *bloco) {
    char *resto = t + 1;
    while (*resto && !isspace((unsigned char)*resto)) resto++;
    if (*resto) *resto++ = 0;
    char *cmd = t + 1;
    resto = aparar(resto);
    char *toks[8];
    *bloco = -1;

    if (!strcmp(cmd, "fundo")) {
        int b = bg_by_name(resto);
        if (b < 0) { erro(s, linha, "cenario desconhecido", resto); return; }
        Op *o = op_nova(s, linha, OP_BG);
        if (o) o->a = b;
    } else if (!strcmp(cmd, "mostrar")) {
        if (tokens(resto, toks, 8) != 3) { erro(s, linha, "@mostrar: personagem expressao posicao", resto); return; }
        int who = char_by_key(toks[0]), ex = expr_by_name(toks[1]), ps = pos_by_name(toks[2]);
        if (who < 0 || ex < 0 || ps < 0) { erro(s, linha, "@mostrar: valor invalido", resto); return; }
        Op *o = op_nova(s, linha, OP_SHOW);
        if (o) { o->a = who; o->b = ex; o->c = ps; }
    } else if (!strcmp(cmd, "esconder")) {
        int who = char_by_key(resto);
        if (who < 0) { erro(s, linha, "@esconder: personagem desconhecido", resto); return; }
        Op *o = op_nova(s, linha, OP_HIDE);
        if (o) o->a = who;
    } else if (!strcmp(cmd, "marca") || !strcmp(cmd, "desmarca")) {
        if (!nome_valido(resto)) { erro(s, linha, "nome de marca invalido", resto); return; }
        int sym = script_sym(s, resto, 1);
        if (sym < 0) { erro(s, linha, "muitas marcas no roteiro", resto); return; }
        Op *o = op_nova(s, linha, cmd[0] == 'm' ? OP_SETF : OP_CLRF);
        if (o) o->a = sym;
    } else if (!strcmp(cmd, "rel")) {
        int ntok = tokens(resto, toks, 8);
        if (ntok != 2 || !(toks[1][0] == '+' || toks[1][0] == '-' || isdigit((unsigned char)toks[1][0]))) {
            erro(s, linha, "@rel: use personagem +N ou -N", ntok > 0 ? toks[0] : "");
            return;
        }
        int who = char_by_key(toks[0]);
        if (who < 0) { erro(s, linha, "@rel: personagem desconhecido", toks[0]); return; }
        Op *o = op_nova(s, linha, OP_REL);
        if (o) { o->a = who; o->b = atoi(toks[1]); }
    } else if (!strcmp(cmd, "ir")) {
        if (!nome_valido(resto)) { erro(s, linha, "@ir: rotulo invalido", resto); return; }
        Op *o = op_nova(s, linha, OP_JUMP);
        if (o) o->a = rotulo_obter(s, resto);
    } else if (!strcmp(cmd, "se")) {
        if (tokens(resto, toks, 8) != 2 || !nome_valido(toks[1])) {
            erro(s, linha, "@se: use condicao rotulo", resto);
            return;
        }
        Op *o = op_nova(s, linha, OP_IF);
        if (o) {
            cond_parse(s, linha, toks[0], &o->cond);
            o->a = rotulo_obter(s, toks[1]);
        }
    } else if (!strcmp(cmd, "escolha") || !strcmp(cmd, "visitas")) {
        Op *o = op_nova(s, linha, cmd[0] == 'e' ? OP_CHOICE : OP_VISITS);
        if (o) {
            o->a = s->nopts;
            o->b = 0;
            *bloco = s->nops - 1;
        }
    } else if (!strcmp(cmd, "pista")) {
        char *campos[6];
        if (separa(resto, campos, 6) != 6) {
            erro(s, linha, "@pista precisa de 6 campos separados por |", resto);
            return;
        }
        if (!nome_valido(campos[0])) { erro(s, linha, "id de pista invalido", campos[0]); return; }
        if (script_clue_index(s, campos[0]) >= 0) { erro(s, linha, "pista repetida", campos[0]); return; }
        if (s->nclues >= CLUE_MAX) { erro(s, linha, "pistas demais", NULL); return; }
        if (ncp(campos[1]) > CLUE_TITLE_MAX) { erro(s, linha, "titulo de pista longo demais", campos[1]); return; }
        if (strlen(campos[2]) > CLUE_TEXT_MAX) { erro(s, linha, "texto de pista longo demais", campos[0]); return; }
        if (!nome_valido(campos[5])) { erro(s, linha, "conflito de pista invalido", campos[5]); return; }
        Clue *c = &s->clues[s->nclues];
        memset(c, 0, sizeof *c);
        snprintf(c->id, NAME_LEN, "%s", campos[0]);
        snprintf(c->conflito_nome, NAME_LEN, "%s", campos[5]);
        c->titulo = pool_add(s, campos[1]);
        c->texto = pool_add(s, campos[2]);
        c->fonte = pool_add(s, campos[3]);
        c->horario = pool_add(s, campos[4]);
        c->conflito = -1;
        if (c->titulo < 0 || c->texto < 0 || c->fonte < 0 || c->horario < 0) {
            erro(s, linha, "textos demais no roteiro", NULL);
            return;
        }
        Op *o = op_nova(s, linha, OP_CLUE);
        if (o) o->a = s->nclues;
        s->nclues++;
    } else if (!strcmp(cmd, "som")) {
        int sfx = sfx_by_name(resto);
        if (sfx < 0) { erro(s, linha, "som desconhecido", resto); return; }
        Op *o = op_nova(s, linha, OP_SFX);
        if (o) o->a = sfx;
    } else if (!strcmp(cmd, "fim_capitulo")) {
        char *campos[2];
        if (separa(resto, campos, 2) != 2) { erro(s, linha, "@fim_capitulo: titulo | corpo", resto); return; }
        Op *o = op_nova(s, linha, OP_FIM);
        if (o) {
            o->a = pool_add(s, campos[0]);
            o->b = pool_add(s, campos[1]);
        }
    } else {
        erro(s, linha, "diretiva desconhecida", cmd);
    }
}

int script_load(Script *s, const char *fonte, const char *nome) {
    (void)nome;
    memset(s, 0, sizeof *s);
    const char *p = fonte;
    int linha_n = 0;
    int bloco = -1;
    char linha[LINE_MAX_LEN];

    while (*p && s->errors == 0) {
        linha_n++;
        size_t k = 0;
        int longa = 0;
        while (*p && *p != '\n') {
            if (k < LINE_MAX_LEN - 1) linha[k++] = *p;
            else longa = 1;
            p++;
        }
        if (*p == '\n') p++;
        linha[k] = 0;
        if (longa) { erro(s, linha_n, "linha longa demais", NULL); break; }

        char *t = aparar(linha);
        if (!*t || *t == '#') continue;
        int eh_opcao = (t[0] == '-' || t[0] == '+') && t[1] == ' ';
        if (!eh_opcao) bloco = -1;

        if (t[0] == ':') {
            char *nm = aparar(t + 1);
            if (!nome_valido(nm)) { erro(s, linha_n, "nome de rotulo invalido", nm); break; }
            int li = rotulo_obter(s, nm);
            if (li < 0) { erro(s, linha_n, "rotulos demais", NULL); break; }
            if (s->label_op[li] >= 0) { erro(s, linha_n, "rotulo repetido", nm); break; }
            s->label_op[li] = s->nops;
        } else if (t[0] == '@') {
            diretiva(s, t, linha_n, &bloco);
        } else if (eh_opcao) {
            if (bloco < 0) erro(s, linha_n, "opcao fora de @escolha ou @visitas", t);
            else opcao(s, linha_n, t, bloco);
        } else if (t[0] == '>') {
            char *txt = aparar(t + 1);
            if (!*txt) { erro(s, linha_n, "narracao vazia", NULL); break; }
            if (!texto_cabe(txt, DIALOGO_LINHAS)) { erro(s, linha_n, "texto com mais de 4 linhas", NULL); break; }
            Op *o = op_nova(s, linha_n, OP_NARR);
            if (o) o->b = pool_add(s, txt);
            s->nlines++;
        } else {
            char *dp = strchr(t, ':');
            if (!dp) { erro(s, linha_n, "linha sem falante", t); break; }
            *dp = 0;
            char *nm = aparar(t);
            char *txt = aparar(dp + 1);
            int who = char_by_key(nm);
            if (who < 0) { erro(s, linha_n, "falante desconhecido", nm); break; }
            if (!*txt) { erro(s, linha_n, "fala vazia", nm); break; }
            if (!texto_cabe(txt, DIALOGO_LINHAS)) { erro(s, linha_n, "fala com mais de 4 linhas", nm); break; }
            Op *o = op_nova(s, linha_n, OP_SAY);
            if (o) { o->a = who; o->b = pool_add(s, txt); }
            s->nlines++;
        }
    }

    if (s->errors == 0) {
        for (int i = 0; i < s->nlabels; i++)
            if (s->label_op[i] < 0) { erro(s, 0, "rotulo usado mas nao definido", s->labels[i]); break; }
    }
    if (s->errors == 0) {
        for (int i = 0; i < s->nops; i++) {
            Op *o = &s->ops[i];
            if (o->kind == OP_JUMP || o->kind == OP_IF) o->a = s->label_op[o->a];
        }
        for (int i = 0; i < s->nopts; i++) s->opts[i].target = s->label_op[s->opts[i].target];
    }
    if (s->errors == 0) {
        for (int i = 0; i < s->nclues; i++) {
            int j = script_clue_index(s, s->clues[i].conflito_nome);
            if (j < 0 || j == i) { erro(s, 0, "pista com conflito inexistente", s->clues[i].id); break; }
            s->clues[i].conflito = j;
        }
    }
    return s->errors ? -1 : 0;
}
