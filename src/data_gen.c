/* GERADO por tools/gen_data.py a partir de data/data.js. Não edite à mão. */
#include "data_gen.h"

const Node NODES[NNODES] = {
  {"Rua Amora", 0, 0, 0},
  {"Av. Central", 1, 0, 0},
  {"Rua Lima", 2, 0, 0},
  {"Praça Sul", 0, 1, 0},
  {"Mercado", 1, 1, 0},
  {"Ponte Velha", 2, 1, 0},
  {"Rua das Flores", 0, 2, 0},
  {"Hospital", 1, 2, 0},
  {"Estação", 2, 2, 0},
  {"Cabine", 1, 3, 1},
};

const Case CASES[NCASES] = {
  {0, 10, "Dona Marta: alguém forçou a fechadura dos fundos.", 3, {{"Dona Marta: \"Tem alguém forçando a fechadura do quarto. Meu filho está comigo e eu não consigo sair.\"", "O que você diz a ela?", 16, 3, {{"Trancar o quarto e ficar longe da porta", 1}, {"Pular pela janela do segundo andar", 0}, {"Ligar 190 e manter a linha aberta", 1}}}, {"Você chega à Rua Amora. A fechadura da porta dos fundos é velha. Você guia pelo rádio.", "Primeiro passo na fechadura?", 12, 3, {{"Encaixar a chave e girar devagar", 1}, {"Forçar com a mão toda", 0}, {"Bater na porta para assustar", 0}}}, {"Um pino está duro. Ela sente a resistência.", "Como você orienta?", 10, 2, {{"Pressão leve e gire aos poucos", 1}, {"Puxe a chave para trás", 0}}}}},
  {2, 40, "Garoto no porta-malas: duas vozes lá fora e uma trava lateral.", 3, {{"Garoto ao telefone: \"Acordei no porta-malas de um carro. Ouço duas vozes lá fora.\"", "Qual é a primeira orientação?", 16, 3, {{"Peça para ele ficar quieto e sentir a trava", 1}, {"Peça para gritar para chamar atenção", 0}, {"Peça para bater devagar no fundo", 1}}}, {"Você chega à Rua Lima. O painel traseiro é preso por parafusos e uma trava lateral.", "Qual parafuso soltar primeiro?", 12, 2, {{"O de cima, do lado direito", 1}, {"O de baixo, sem olhar", 0}}}, {"Ele avisa: o primeiro parafuso cedeu, mas a trava lateral ainda segura.", "Pedido final?", 10, 2, {{"Puxe a trava lateral devagar para fora", 1}, {"Empurre o painel com o ombro", 0}}}}},
  {3, 70, "Garota: um homem seguiu os passos dela desde a estação.", 1, {{"Garota: \"Um homem me segue desde a estação. Ele parou do outro lado da rua.\"", "O que você orienta?", 14, 3, {{"Entrar na farmácia mais próxima", 1}, {"Voltar pela rua mais escura", 0}, {"Ficar na praça, de frente para a rua", 1}}}}},
  {4, 100, "Caixa: fumaça na câmara fria e porta de trás trancada.", 1, {{"Caixa: \"Tem fumaça na câmara fria e a porta de trás está trancada.\"", "Orientação?", 14, 3, {{"Sair pela frente e chamar os bombeiros", 1}, {"Descer até a câmara para ver", 0}, {"Esperar sem sair do balcão", 0}}}}},
  {7, 130, "Enfermeira: paciente sumiu e alguém anda pelo andar 2.", 1, {{"Enfermeira: \"Um paciente sumiu do quarto e alguém anda pelo corredor do andar 2.\"", "O que você diz?", 14, 2, {{"Chamar a segurança pelo ramal 22 e ficar na linha", 1}, {"Ir sozinha procurar", 0}}}}},
  {8, 150, "Rapaz: um homem ofereceu carona no estacionamento.", 1, {{"Rapaz: \"Perdi o trem e um homem me ofereceu carona no estacionamento.\"", "Orientação?", 14, 2, {{"Ir ao guichê e pedir ajuda", 1}, {"Aceitar a carona para não ficar sozinho", 0}}}}},
};

const Letter LETTERS[NLETTERS] = {
  {20, "\"Sabe o caminho da Rua Lima? Vire à direita na Av. Central e siga.\"", "Carta 1: quem escreveu conhece bem o caminho da Rua Lima."},
  {65, "\"O carro é cinza. A placa começa com J. Ele não vai esperar você.\"", "Carta 2: um carro cinza, com placa começando em J."},
};

const Block BLOCKS[NBLOCKS] = {
  {1, 60, "Av. Central bloqueada por obras de emergência. O mapa recalcula a rota."},
};

const char* const CARTILHA = "CARTILHA DE EMERGÊNCIA\n\n1. Mantenha a pessoa na linha e peça que fale baixo.\n2. Pergunte onde ela está e o que vê ao redor.\n3. Não mande ninguém pular ou correr no escuro.\n4. Chame a polícia (190) quando houver ameaça direta.\n5. Oriente passos curtos e calmos. Quem força demais quebra a chave.";
