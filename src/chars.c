#include "chars.h"

#include <string.h>

const CharInfo CHARS[CH_COUNT] = {
    { "bento", "Bento", "Você, bolsista novo",
      "Entrou no colégio com bolsa integral e um projeto de extensão. Ainda não sabe em quem confiar.",
      0xE0B090, 0x2A1E18, 0x3F5A7A, 0x7AA0C8, 0 },
    { "lia", "Lívia Duarte", "Apresentadora da Alta Frequência",
      "Comanda o programa da rádio há dois anos. Diz que estava no estúdio na noite da morte.",
      0xE8BE98, 0x6B3A22, 0xB0485A, 0xD0707A, 0 },
    { "aline", "Aline Prado", "Melhor amiga de Murilo",
      "Divide a carteira com Murilo desde o primeiro ano. O celular dele ainda tem mensagens suas.",
      0xD9A982, 0x1A1412, 0x5B7A4A, 0x90B070, 0 },
    { "reginaldo", "Prof. Reginaldo", "Professor de Química",
      "Responsável pelo laboratório. Quer que o caso feche logo e fica irritado quando perguntam das provas.",
      0xC99A74, 0x9A9A9A, 0xE0E0E8, 0x8090A0, 1 },
    { "solange", "Dona Solange", "Coordenadora pedagógica",
      "Chegou ao colégio há quinze anos. Protege a imagem da escola acima de quase tudo.",
      0xE2B69A, 0x5A4A6A, 0x7A3F6A, 0xA0608A, 0 },
    { "tonico", "Seu Tonico", "Zelador do turno da noite",
      "Trabalha no colégio há vinte e dois anos. Vê a portaria inteira e raramente comenta.",
      0x9C6B4A, 0x6A6A6A, 0x3A4A2A, 0x6A7A3A, 2 },
    { "gabriel", "Gabriel", "Colega de turma",
      "Mora com a avó e vive pedindo dinheiro emprestado para o lanche e para o crédito do celular.",
      0xD2A07C, 0x2E2A24, 0x505A66, 0x7A8898, 0 },
    { "rique", "Henrique Salgado", "Colega do terceiro ano",
      "Vai muito bem em matemática, sob pressão familiar intensa. Estava com Murilo antes da morte.",
      0xE6C0A0, 0x3E2E22, 0x2A2A2A, 0x8A3A3A, 3 },
    { "beatriz", "Beatriz Lacerda", "Ex-monitora do laboratório",
      "Formou-se no ano passado e ainda frequenta o grupo da monitoria. Sabe mais do que parece.",
      0xC08A68, 0x1E1410, 0x3A6A6A, 0x5AA0A0, 0 },
};

static const char *EXPR_NOMES[EX_COUNT] = {
    "neutra", "seria", "feliz", "nervosa", "triste", "irritada", "assustada"
};

static const char *REL_NOMES[5] = { "Desconfiado", "Cauteloso", "Neutro", "Aberto", "Confiante" };

int char_by_key(const char *chave) {
    for (int i = 0; i < CH_COUNT; i++)
        if (!strcmp(CHARS[i].chave, chave)) return i;
    return -1;
}

int expr_by_name(const char *nome) {
    for (int i = 0; i < EX_COUNT; i++)
        if (!strcmp(EXPR_NOMES[i], nome)) return i;
    return -1;
}

int pos_by_name(const char *nome) {
    if (!strcmp(nome, "esq")) return POS_ESQ;
    if (!strcmp(nome, "cen")) return POS_CEN;
    if (!strcmp(nome, "dir")) return POS_DIR;
    return -1;
}

const char *rel_nome(int nivel) {
    if (nivel < 0) nivel = 0;
    if (nivel > 4) nivel = 4;
    return REL_NOMES[nivel];
}
