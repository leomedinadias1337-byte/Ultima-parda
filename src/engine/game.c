/* Sinal Perdido: logica do jogo (sem desenho). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "engine/engine.h"
#include "engine/audio.h"

Game G;

static void open_map(void);
static void interact(void);

static const char *NODE_NAME[NODE_COUNT] = {
    "Rua Amora", "Av. Central", "Rua Lima", "Praça Sul", "Mercado",
    "Ponte Velha", "Rua das Flores", "Hospital", "Estação", "Cabine",
    "Escola", "Posto de Gasolina", "Igreja"
};
static const int NODE_C[NODE_COUNT] = {0, 1, 2, 0, 1, 2, 0, 1, 2, 1, 2, 0, 1};
static const int NODE_R[NODE_COUNT] = {0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 4, 4};

static const char *CARTILHA =
    "CADERNO DE MARA E CRIS\n\n"
    "EMERGÊNCIA\n"
    "1. Mantenha a pessoa na linha e confirme onde está.\n"
    "2. Não incentive confronto, invasão ou entrada em locais perigosos.\n"
    "3. Em ameaça imediata, peça que acione 190 ou a equipe local.\n"
    "4. Oriente a pessoa a permanecer em local público e iluminado.\n\n"
    "COMUNICAÇÃO\n"
    "5. Confirme avisos por um canal oficial; voz no rádio não é autorização.\n"
    "6. Preserve gravações originais, datas, frequências e números de protocolo.\n\n"
    "MECÂNICA E ELETRICIDADE\n"
    "7. Não mexa em fios, painéis ou aparelhos molhados.\n"
    "8. Não tente ligar equipamento desconhecido nem forçar fechaduras.\n"
    "9. Se não souber, diga isso e procure assistência qualificada.\n\n"
    "CONSULTAR CRIS\n"
    "Durante uma decisão, escolha Consultar Cris para pedir uma orientação.\n"
    "Ela pode lembrar de algo, consultar o caderno ou admitir que não sabe.\n"
    "A consulta só pode ser feita uma vez por etapa; a decisão final é sua.";

static const char *LETTER_TEXT[2] = {
    "\"Não reproduza a fita 04 em um aparelho desconhecido. Preserve a etiqueta e anote a data. — A.\"",
    "\"A ligação não foi apagada de todos os registros. A linha interna ainda recebe 98.7. — A.\""
};
static const int LETTER_WHEN[2] = {20, 65};

/* Campanha nova: Mara e Cris atendem chamados de Santa Aurora sem sair da cabine. */
#define N_INTERLUDES 11
#define INTERLUDE_LINES 10
#define INTERLUDE_SECONDS 8.0f

static const CaseDef CASES[MAX_CASES] = {
    { "Arquivo Municipal", 10, 3, {
        { "RAFAEL: Alô?! Tem alguém na linha?\nMARA: Aqui é Mara, da Rádio Horizonte. Como posso ajudar?\nRAFAEL: Sou segurança do arquivo municipal. Estou preso no subsolo. A água está entrando e ouvi alguém trancar a porta atrás de mim.",
          "O que Mara deve dizer primeiro?", 18, 3,
          {"Rafael, afaste-se da água e descreva a sala onde está.", "Atravesse o corredor alagado antes que a água suba.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"RAFAEL: Tem uma sala seca ao lado. Vou ficar aqui e falar com você.", "RAFAEL: A água está mais funda do que pensei! Não consigo voltar!", ""},
          "CRIS: Não mande ninguém atravessar água sem saber a profundidade. Peça que ele procure um ponto elevado e identifique uma saída seca. O caderno tem a orientação de não tocar em equipamento elétrico molhado." },
        { "RAFAEL: Achei uma caixa metálica numa prateleira alta. Tem uma fita dentro. Está escrito ARQUIVO 04 e, embaixo, Rádio Horizonte.\nMARA: Não mexa em fios nem tente ligar a fita. Consegue ler mais alguma coisa?\nRAFAEL: Só uma data: dezessete anos atrás.",
          "Qual informação Mara deve pedir?", 0, 3,
          {"Descreva a etiqueta inteira e guarde a fita sem danificá-la.", "Reproduza a fita no aparelho mais próximo.", "Consultar Cris"},
          {1, 0, -1}, 0,
          {"RAFAEL: Tem um carimbo da antiga central telefônica. Vou guardar a caixa.", "RAFAEL: O aparelho soltou faísca! Desliguei, mas perdi parte da etiqueta.", ""},
          "CRIS: ARQUIVO 04 parece um código de preservação, não um número de sala. Peça para ele registrar a etiqueta e não reproduzir a fita num equipamento desconhecido." },
        { "RAFAEL: Encontrei uma escada de serviço. A porta está destrancada, mas ouvi passos do outro lado.\nMARA: Não confronte ninguém. Consegue pedir ajuda pelo telefone de emergência do prédio?\nRAFAEL: Sim. Está chamando.",
          "Como encerrar o atendimento?", 14, 3,
          {"Peça que permaneça na área segura até a equipe confirmar a saída.", "Diga para abrir a porta e verificar quem está lá.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"RAFAEL: A equipe chegou. Estou saindo acompanhado. Obrigado por ficar na linha.", "RAFAEL: Abri. Tem alguém no corredor!", ""},
          "CRIS: A prioridade agora é não transformar uma suspeita em confronto. Oriente Rafael a esperar a equipe e manter a fita com ele apenas se puder transportá-la sem risco." }
    }},
    { "Terminal Rodoviário", 45, 3, {
        { "DANIEL: Meu nome é Daniel, sou motorista do último ônibus. O alto-falante do terminal acabou de anunciar que a plataforma três está liberada. Ela está interditada há semanas.\nMARA: Há passageiros com você?\nDANIEL: Três. Uma senhora, um rapaz e uma criança.",
          "Qual é a primeira orientação?", 16, 3,
          {"Mantenha todos juntos numa área iluminada e não siga o anúncio.", "Envie um passageiro sozinho para conferir a plataforma.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"DANIEL: Certo. Todos estão comigo, longe da plataforma.", "DANIEL: O rapaz foi conferir e não voltou!", ""},
          "CRIS: Anúncios de terminal devem ser confirmados com a equipe local. Se a plataforma está interditada, ninguém deve ser enviado para lá. Pergunte se há um funcionário ou segurança visível." },
        { "DANIEL: A voz repetiu a mensagem e falou meu nome. Parece uma gravação velha, com chiado.\nMARA: Ela pediu que você fizesse alguma coisa?\nDANIEL: Disse: 'Daniel, sua saída está autorizada'. Eu não autorizei nada.",
          "Como Mara deve tratar a mensagem?", 0, 3,
          {"Ignore a voz e confirme a situação por uma linha oficial do terminal.", "Responda ao alto-falante e pergunte quem está falando.", "Consultar Cris"},
          {1, 0, -1}, 0,
          {"DANIEL: Confirmei com a segurança. O sistema de anúncios está desligado no painel deles.", "DANIEL: A voz respondeu com outra mensagem. Agora está chamando os passageiros pelo nome.", ""},
          "CRIS: Se a segurança confirma que o sistema está desligado, a mensagem provavelmente vem de outra fonte. Não responda nem siga instruções; mantenha as pessoas com você." },
        { "DANIEL: A senhora está muito nervosa e a criança começou a chorar. A saída lateral está aberta, mas dá para um estacionamento pouco iluminado.\nMARA: Você consegue chamar a segurança para encontrar vocês?\nDANIEL: Sim, estão vindo.",
          "O que Daniel deve fazer?", 14, 3,
          {"Esperar a segurança e sair em grupo pelo caminho confirmado.", "Levar todos sozinho pelo estacionamento escuro.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"DANIEL: A segurança chegou. Estamos todos juntos e indo para a área pública.", "DANIEL: Acho que alguém está seguindo a gente!", ""},
          "CRIS: A saída só é segura quando alguém do terminal confirma o trajeto. Peça escolta até a área pública e não separe o grupo." }
    }},
    { "Cinema Municipal", 80, 3, {
        { "JÚLIA: Sou Júlia, do cinema municipal. Meu colega entrou na cabine de projeção e não voltou. O projetor ligou sozinho.\nMARA: Você está onde agora?\nJÚLIA: No saguão. Ouço uma voz vindo dos alto-falantes.",
          "Qual deve ser a prioridade?", 16, 3,
          {"Fique no saguão, perto da saída, e chame a segurança.", "Entre na cabine para procurar seu colega.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"JÚLIA: Estou perto da porta principal. Já chamei a segurança.", "JÚLIA: A porta fechou atrás de mim!", ""},
          "CRIS: Não entre num cômodo isolado sem saber quem está lá. Peça que ela mantenha uma rota de saída livre e chame a equipe do cinema." },
        { "JÚLIA: A tela mostrou uma frase: O ARQUIVO NUNCA FOI APAGADO. Depois apareceu só o número quatro.\nMARA: Há alguma etiqueta no equipamento?\nJÚLIA: Está escrito Central de Reprodução, mas o cinema não usa esse nome há anos.",
          "O que Mara deve pedir?", 0, 3,
          {"Leia a etiqueta completa e não toque no equipamento.", "Tente reiniciar o projetor para ver a próxima mensagem.", "Consultar Cris"},
          {1, 0, -1}, 0,
          {"JÚLIA: Tem um código de patrimônio antigo e uma data de dezessete anos atrás.", "JÚLIA: O projetor estalou e apagou todas as luzes!", ""},
          "CRIS: 'Central de Reprodução' pode ser uma identificação antiga reaproveitada. A data e o número são mais importantes que a frase. Anote tudo e deixe o equipamento desligado." },
        { "JÚLIA: Meu colega respondeu pelo telefone interno. Está na sala de funcionários e não está ferido. A segurança chegou ao saguão.\nMARA: Ótimo. Fique com eles.\nJÚLIA: Antes de desligar, quero dizer uma coisa: alguém escreveu o número quatro na parte de dentro da porta.",
          "Como encerrar a ligação?", 12, 3,
          {"Peça que a segurança registre a inscrição e acompanhe os dois para fora.", "Diga para ela voltar sozinha e fotografar a porta.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"JÚLIA: A segurança vai registrar. Estamos saindo juntos. Obrigada, Mara.", "JÚLIA: Voltei e a porta está aberta. Tem alguém aqui!", ""},
          "CRIS: Não vale a pena arriscar uma pessoa por uma foto. A equipe pode registrar a inscrição com segurança e preservar o local." }
    }},
    { "Estufa Municipal", 115, 3, {
        { "BELA: Aqui é Bela, da estufa. Estou ouvindo portas abrindo, mas o prédio deveria estar vazio.\nMARA: Você viu alguém?\nBELA: Não. Só encontrei um crachá no chão, com o número 04.",
          "O que Mara deve orientar?", 16, 3,
          {"Não procure a pessoa. Vá para um setor com saída e peça ajuda.", "Siga o barulho para descobrir quem entrou.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"BELA: Estou perto da saída de serviço. Vou chamar a segurança.", "BELA: Tem alguém no corredor. Acho que me viu!", ""},
          "CRIS: Ela não deve tentar identificar ou confrontar ninguém. O crachá pode esperar; a saída e a segurança vêm primeiro." },
        { "BELA: No verso do crachá está escrito Manutenção de Transmissão. Não é um crachá da estufa.\nMARA: Você consegue ler o nome?\nBELA: Está raspado. Só sobrou uma letra: A.",
          "Qual informação deve ser preservada?", 0, 3,
          {"Registre número, texto, letra e local onde achou o crachá.", "Raspe o restante para tentar descobrir o nome.", "Consultar Cris"},
          {1, 0, -1}, 0,
          {"BELA: Anotei tudo. Vou deixar o crachá onde está para a equipe recolher.", "BELA: O plástico quebrou e a inscrição sumiu.", ""},
          "CRIS: Uma letra isolada não identifica ninguém. Registre exatamente o que existe, sem alterar o objeto. O caderno recomenda preservar possíveis provas." },
        { "BELA: A segurança está na entrada. Estou ouvindo alguém bater na porta do setor de plantas.\nMARA: Não volte para lá.\nBELA: Já estou com o segurança. Vou sair com ele.",
          "Como concluir?", 12, 3,
          {"Saia acompanhada e entregue o relato à equipe.", "Peça para o segurança entrar sozinho no setor sem apoio.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"BELA: Estamos fora. Obrigada por não desligar.", "BELA: Ele entrou sozinho e parou de responder!", ""},
          "CRIS: A equipe deve entrar seguindo o protocolo dela, nunca sozinha por causa de uma suspeita. Bela deve sair e permanecer disponível para prestar depoimento." }
    }},
    { "Farol da Enseada", 150, 3, {
        { "ARTUR: Sou Artur, do farol. Uma frequência que estava desativada começou a transmitir. A voz diz que o quarto número continua faltando.\nMARA: Você está sozinho?\nARTUR: Sim. A tempestade derrubou a linha principal.",
          "O que deve fazer primeiro?", 16, 3,
          {"Afaste-se do transmissor e use apenas o canal de emergência confirmado.", "Responda à voz para descobrir quem está transmitindo.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"ARTUR: Estou no aparelho de emergência. Consegui contato com a guarda costeira.", "ARTUR: A voz respondeu usando meu sobrenome!", ""},
          "CRIS: Meu pai falava de frequências de manutenção antigas. Não responda ao sinal. A prioridade é confirmar a emergência por um canal independente." },
        { "ARTUR: A voz disse: A transmissão precisa ser restaurada. Depois repetiu o número 98.7.\nMARA: Essa é a frequência da nossa rádio.\nARTUR: Tem uma etiqueta com o nome de vocês no painel.",
          "Como registrar a descoberta?", 0, 3,
          {"Anote frequência, horário e texto, sem alterar o equipamento.", "Mude a frequência até conseguir falar com a voz.", "Consultar Cris"},
          {1, 0, -1}, 0,
          {"ARTUR: Registrei tudo. Não vou tocar nos controles.", "ARTUR: O sinal ficou mais forte e perdi o canal de emergência!", ""},
          "CRIS: 98.7 é a nossa frequência pública; isso não prova que a chamada veio daqui. Guarde o registro e mantenha o canal de emergência separado." },
        { "ARTUR: A guarda costeira confirmou que está a caminho. A voz parou, mas o transmissor continua ligado.\nMARA: Não tente consertar agora.\nARTUR: Vou esperar no abrigo indicado.",
          "Qual é o encerramento seguro?", 12, 3,
          {"Espere a equipe e entregue o registro da transmissão.", "Volte ao transmissor para desligá-lo antes da chegada.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"ARTUR: Estou aguardando. Obrigado por me manter focado.", "ARTUR: A porta do abrigo está aberta. Tem alguém aqui!", ""},
          "CRIS: Ele já conseguiu contato com a equipe. Não deve voltar a uma área de risco. O registro pode ser entregue quando a guarda chegar." }
    }},
    { "Acervo Histórico", 185, 3, {
        { "DORA: Sou Dora, do acervo histórico. Encontrei fitas telefônicas escondidas numa caixa sem registro. Uma delas tem o nome da Rádio Horizonte.\nMARA: Você reconhece a data?\nDORA: Dezessete anos atrás. E tem o número 04.",
          "Qual deve ser a primeira orientação?", 16, 3,
          {"Preserve a caixa, anote a identificação e não reproduza a fita.", "Coloque a fita no aparelho mais próximo para ouvir.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"DORA: Coloquei a caixa numa mesa e não vou tocar mais nela.", "DORA: O aparelho engoliu a fita e começou a chiar!", ""},
          "CRIS: Meu pai trabalhava com gravações antigas. Fita sem procedência pode se danificar facilmente; registre a caixa e preserve o original." },
        { "DORA: Uma etiqueta diz: ligação recebida, resposta pendente. O áudio tem uma mulher pedindo ajuda e chamando alguém de Álvaro.\nMARA: Há mais alguma coisa?\nDORA: O trecho termina no meio de uma frase.",
          "O que Mara deve perguntar?", 0, 3,
          {"Peça a data e o código do registro, sem editar o áudio.", "Peça que corte o chiado para ouvir melhor e descarte o original.", "Consultar Cris"},
          {1, 0, -1}, 0,
          {"DORA: A data coincide com o dia em que a central antiga fechou.", "DORA: Tentei limpar o áudio e o arquivo original foi sobrescrito.", ""},
          "CRIS: Álvaro era o nome do meu pai. A data e o código podem confirmar a ligação. Nunca se deve substituir a única cópia original por uma versão tratada." },
        { "DORA: Tem alguém na porta do depósito. A maçaneta está se mexendo.\nMARA: Você tem uma saída segura?\nDORA: Sim, uma porta de serviço que dá para a recepção.",
          "Como Dora deve sair?", 14, 3,
          {"Vá para a recepção e encontre a segurança; não confronte ninguém.", "Fique na porta para perguntar quem chegou.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"DORA: Estou com a segurança. A caixa ficou preservada.", "DORA: Abri a porta e alguém tentou entrar!", ""},
          "CRIS: A fita é importante, mas a segurança da Dora vem primeiro. Ela deve sair sem levar nada que atrapalhe e informar a equipe sobre a caixa." }
    }},
    { "Estacionamento do Mercado", 220, 3, {
        { "CAIO: Meu nome é Caio. Minha mãe está atrás de mim. Ela não está agindo como ela mesma. Tem um carro aqui e eu preciso entrar.\nMARA: O carro é seu?\nCAIO: Era do meu pai. A chave ficou lá dentro. Eu queria uma chave de fenda para forçar a porta.",
          "Como Mara deve responder?", 18, 3,
          {"Não force o veículo. Vá para a guarita iluminada e peça ajuda oficial.", "Tente abrir a porta com a ferramenta que encontrar.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"CAIO: Tem uma guarita! Vou correr para perto do segurança.", "CAIO: A porta não cedeu e ela está chegando!", ""},
          "CRIS: Não vou orientar a forçar a fechadura de um carro. Procurei no caderno: há um procedimento de assistência rodoviária e a orientação é ficar com segurança, em local iluminado, e chamar a polícia se houver ameaça." },
        { "CAIO: Estou na guarita. O segurança está aqui, mas minha mãe apareceu do outro lado do estacionamento. Ela está chamando meu nome com uma voz que não parece dela.\nMARA: Você consegue permanecer dentro da guarita?\nCAIO: Sim. A porta está trancada.",
          "Qual informação Mara deve confirmar?", 0, 3,
          {"Peça ao segurança que confirme a identidade dela sem abrir a porta.", "Saia para conversar com ela e acalmá-la.", "Consultar Cris"},
          {1, 0, -1}, 0,
          {"CAIO: O segurança chamou a polícia. Ele não vai abrir.", "CAIO: Ela segurou meu braço!", ""},
          "CRIS: A voz pode ser imitação ou uma pessoa em crise; não dá para concluir. O segurança deve manter Caio protegido e deixar a polícia verificar a situação." },
        { "CAIO: A polícia chegou. Minha mãe está bem, mas disse que não saiu de casa hoje. A pessoa que eu vi foi embora antes da viatura.\nMARA: Você está seguro?\nCAIO: Estou. O segurança viu a mesma pessoa por alguns segundos.",
          "Como encerrar?", 12, 3,
          {"Peça para Caio ficar com a polícia e relatar exatamente o que viu.", "Diga para ele voltar sozinho ao estacionamento e procurar a pessoa.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"CAIO: Vou prestar depoimento. Obrigado por não me mandar sair daqui.", "CAIO: Voltei, mas não tem ninguém. Acho que me enganei.", ""},
          "CRIS: A polícia já chegou. Caio não deve procurar a pessoa. O relato dele e do segurança podem ajudar a entender o que ocorreu." }
    }},
    { "Planetário", 255, 3, {
        { "LUCAS: Sou Lucas, do planetário. O projetor ligou sozinho e mostrou uma mensagem sobre a antiga central telefônica.\nMARA: Você está em segurança?\nLUCAS: Sim, na recepção. O sistema exibiu CENTRAL_04.",
          "O que Mara deve pedir?", 16, 3,
          {"Fique na recepção e peça à equipe para isolar o equipamento.", "Entre na sala escura para desligar o projetor.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"LUCAS: A recepção está fechada e ninguém vai entrar na sala.", "LUCAS: A porta travou quando entrei!", ""},
          "CRIS: CENTRAL_04 tem o mesmo padrão do arquivo encontrado por Rafael. Não é motivo para arriscar alguém; peça que a equipe desligue o sistema pelo procedimento oficial." },
        { "LUCAS: Encontrei uma folha de manutenção. O horário do arquivo coincide com o registro da fita da Dora. A frequência anotada é 98.7.\nMARA: É a nossa frequência.\nLUCAS: Exatamente.",
          "Como preservar a pista?", 0, 3,
          {"Anote horário, frequência e código; não apague o arquivo.", "Apague o arquivo para impedir novas projeções.", "Consultar Cris"},
          {1, 0, -1}, 0,
          {"LUCAS: Fiz uma cópia do registro e deixei o original intacto.", "LUCAS: Apaguei. Agora não sei se era a única cópia.", ""},
          "CRIS: A melhor prova é o registro original, acompanhado de uma cópia de segurança. Não apague nem altere o arquivo." },
        { "LUCAS: A segurança do prédio chegou. Eles vão acompanhar a manutenção e me levar para fora.\nMARA: Ótimo.\nLUCAS: Antes de desligar, ouvi a mesma voz dizer: a última linha está aberta.",
          "O que fazer com essa informação?", 12, 3,
          {"Registre a frase e entregue-a à equipe junto com o horário.", "Volte sozinho e tente ouvir a mensagem de novo.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"LUCAS: Anotei. Estou saindo com a equipe.", "LUCAS: Voltei, mas a projeção começou outra vez!", ""},
          "CRIS: A frase pode ser uma pista, mas não vale colocar Lucas em risco. Registre o que ouviu e deixe a equipe cuidar do equipamento." }
    }},
    { "Pedágio da Rodovia", 290, 3, {
        { "SÉRGIO: Aqui é Sérgio, do pedágio. Uma van sem identificação está numa área restrita. Meu rádio começou a repetir meu nome e mandar liberar a cancela.\nMARA: Você reconhece a voz?\nSÉRGIO: Não. Parece alguém lendo um roteiro.",
          "Qual é a orientação?", 16, 3,
          {"Não libere a cancela sem ordem confirmada e chame a supervisão.", "Obedeça ao anúncio para evitar confusão.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"SÉRGIO: A supervisão confirmou que não autorizou nenhuma van.", "SÉRGIO: A cancela abriu e a van está entrando!", ""},
          "CRIS: A ordem precisa vir por canal oficial e ser confirmada com a supervisão. Uma voz no rádio não é autorização." },
        { "SÉRGIO: Encontrei um papel na cabine. Está escrito Sistema de Restauração de Frequência, lote 04.\nMARA: Está assinado?\nSÉRGIO: Só aparece uma letra A.",
          "O que deve ser preservado?", 0, 3,
          {"Fotografe o papel, anote o local e não tente rastrear o sinal.", "Ligue para a frequência e desafie quem está transmitindo.", "Consultar Cris"},
          {1, 0, -1}, 0,
          {"SÉRGIO: Registrei o papel e avisei a supervisão.", "SÉRGIO: O rádio respondeu. Agora alguém sabe que encontrei o papel.", ""},
          "CRIS: A letra A pode ser uma inicial, mas não identifica uma pessoa. Preserve o papel e a frequência registrada; não provoque quem está transmitindo." },
        { "SÉRGIO: A polícia chegou e isolou a van. A pessoa que estava perto dela fugiu antes da abordagem.\nMARA: Você está bem?\nSÉRGIO: Sim. A equipe está comigo.",
          "Como encerrar?", 12, 3,
          {"Entregue o registro à polícia e permaneça com a equipe.", "Saia da cabine para procurar quem fugiu.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"SÉRGIO: Entreguei tudo. Obrigado pela orientação.", "SÉRGIO: Não encontrei ninguém e perdi a equipe de vista.", ""},
          "CRIS: A polícia está no local e pode cuidar da busca. Sérgio deve permanecer com a equipe e fornecer o depoimento." }
    }},
    { "Hospital Desativado", 325, 4, {
        { "MIGUEL: Sou Miguel, técnico de manutenção do hospital desativado. Encontrei documentos de chamadas antigas. Uma delas foi marcada como encerrada, mas há uma anotação: resposta nunca enviada.\nMARA: Você está sozinho?\nMIGUEL: Sim, e ouvi um barulho no corredor.",
          "Qual deve ser a prioridade?", 16, 3,
          {"Não investigue o barulho. Vá para a saída e chame a segurança.", "Siga o barulho para descobrir quem está no corredor.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"MIGUEL: Estou perto da saída. Já pedi ajuda.", "MIGUEL: Tem alguém no corredor!", ""},
          "CRIS: Documentos podem esperar. O hospital está desativado e não é seguro investigar sozinho. Primeiro, leve Miguel para um ponto público." },
        { "MIGUEL: A caixa tem registros telefônicos. Um deles diz: Interrupção autorizada. Outro menciona uma operadora chamada Helena e um supervisor chamado Álvaro.\nCRIS: Álvaro era meu pai.\nMARA: Cris, você tem certeza?\nCRIS: Tenho.",
          "O que Mara deve perguntar a Miguel?", 0, 3,
          {"Peça a data e o número do protocolo, sem retirar os documentos.", "Peça para ele levar tudo para a rua sozinho.", "Consultar Cris"},
          {1, 0, -1}, 0,
          {"MIGUEL: O protocolo é 04-17. A data é de dezessete anos atrás.", "MIGUEL: A caixa é pesada e deixei documentos pelo corredor.", ""},
          "CRIS: Meu pai falava de uma ligação que não pôde responder. O número de protocolo pode confirmar se é o mesmo caso. Não mova os originais." },
        { "MIGUEL: Tem uma gravação anexada. Uma mulher diz: Álvaro, não desligue. Depois pede ajuda e o áudio corta.\nCRIS: Essa voz... é da minha mãe.\nMARA: Cris, respira. Miguel, a equipe já está chegando?\nMIGUEL: Estou ouvindo a sirene.",
          "Como conduzir o restante?", 14, 3,
          {"Peça a Miguel que aguarde a equipe e preserve a gravação.", "Peça que reproduza o áudio inteiro antes de sair.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"MIGUEL: A equipe chegou. Não vou mexer em mais nada.", "MIGUEL: O áudio começou a tocar sozinho. Estou ouvindo passos!", ""},
          "CRIS: Eu reconheço a voz, mas não consigo ouvir isso agora. Precisamos preservar a gravação e tirar Miguel daí. Depois eu explico o que sei." },
        { "MIGUEL: Estou do lado de fora com a equipe. A caixa ficou preservada. A polícia quer que eu entregue o protocolo.\nMARA: Faça isso. Obrigada por ligar.\nMIGUEL: Mara... alguém já tinha perguntado por esse arquivo hoje.",
          "O que fazer com o aviso?", 12, 3,
          {"Registre a informação e peça proteção à equipe antes de encerrar.", "Diga para voltar ao hospital e descobrir quem perguntou.", "Consultar Cris"},
          {1, 0, -1}, 0,
          {"MIGUEL: Já avisei a polícia. Vou prestar depoimento.", "MIGUEL: Voltei, mas a pessoa ainda pode estar lá.", ""},
          "CRIS: Se alguém procurou o arquivo antes, isso deve entrar no depoimento. Não devemos mandar Miguel voltar." }
    }},
    { "Linha Interna", 360, 4, {
        { "O RESTAURADOR: Finalmente, Mara. Você passou a madrugada ouvindo pessoas que não deveriam ter encontrado aquelas pistas.\nMARA: Quem está falando?\nO RESTAURADOR: Alguém que se lembra da ligação que vocês esqueceram.\nCRIS: Essa chamada não veio de uma linha externa.",
          "Como Mara deve responder?", 18, 3,
          {"Identifique-se e explique por que está usando a linha interna.", "Desligue imediatamente sem ouvir mais nada.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"O RESTAURADOR: Meu nome é Augusto Neri. Eu restaurei as fitas da central.", "O RESTAURADOR: Você sempre desliga antes de ouvir a verdade.", ""},
          "CRIS: Não dê informações pessoais. Pergunte o nome e mantenha a conversa gravada pela própria estação, se o registro automático estiver ativo." },
        { "AUGUSTO: Dezessete anos atrás, Helena fez uma ligação de emergência. A chamada foi interrompida antes que a ajuda chegasse. Álvaro tentou preservar a gravação, mas recebeu ordem para apagá-la.\nCRIS: Meu pai nunca me contou tudo.\nMARA: Por que você está contando isso agora?",
          "Qual pergunta é mais importante?", 0, 3,
          {"Pergunte quem autorizou a interrupção e onde está a prova.", "Acuse Cris de ter escondido tudo e encerre a ligação.", "Consultar Cris"},
          {1, 0, -1}, 0,
          {"AUGUSTO: O registro aponta para a direção da central. A fita original está no arquivo de vocês.", "CRIS: Mara, eu não sabia da ordem. Não faz isso agora.", ""},
          "CRIS: Meu pai só dizia que a gravação precisava sobreviver. Eu não sabia quem deu a ordem. Peça a Augusto nomes, protocolo e uma prova verificável." },
        { "AUGUSTO: Eu espalhei as pistas para reconstruir o caminho da fita. Não queria que ninguém se machucasse, mas precisava que o arquivo aparecesse.\nMARA: Você colocou pessoas em risco.\nAUGUSTO: Eu sei. E agora a fita está com vocês.",
          "Como Mara deve conduzir a confissão?", 14, 3,
          {"Peça que ele pare, preserve os registros e aguarde as autoridades.", "Prometa que vai esconder a gravação se ele desligar.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"AUGUSTO: Vou aguardar. Não vou destruir mais nada.", "AUGUSTO: Então vocês também querem enterrar a verdade.", ""},
          "CRIS: Não prometa segredo. A gravação deve ser entregue às autoridades e preservada. O importante é impedir outra interrupção." },
        { "AUGUSTO: A última parte da fita está pronta. Helena diz: Álvaro, não deixe que apaguem o arquivo. Depois a linha cai.\nCRIS: É a voz da minha mãe.\nMARA: Cris, eu sinto muito.\nAUGUSTO: Agora a escolha é de vocês.",
          "Qual será a decisão final?", 18, 3,
          {"Transmitir a prova e encaminhar uma cópia às autoridades.", "Guardar a fita em segredo até ter certeza absoluta.", "Consultar Cris"},
          {1, 0, -1}, 1,
          {"CRIS: Vamos transmitir. Minha mãe merece ser ouvida.", "CRIS: Se escondermos de novo, nada muda.", ""},
          "CRIS: Eu quero ouvir minha mãe, mas não quero repetir o que fizeram. Preserve o original, envie cópias às autoridades e não deixe a única prova desaparecer." }
    }}
};

/* Dez conversas entre as ocorrencias e um epilogo. Cada fala fica visivel por 8 segundos.
   O jogador pode avançar com E, mas a proxima ligacao nunca entra automaticamente no meio da conversa. */
static const char *INTERLUDES[N_INTERLUDES][INTERLUDE_LINES] = {
    {"MARA: Certo... primeira ligação da noite e já temos uma fita com o nome da nossa rádio.",
     "CRIS: E o Rafael ouviu alguém no prédio antes de achar a caixa. Não parece coincidência.",
     "MARA: Você acha que alguém colocou a fita ali para ser encontrada?",
     "CRIS: Ou alguém estava tentando tirá-la de lá e não conseguiu.",
     "MARA: ARQUIVO 04. Vou anotar isso no caderno.",
     "CRIS: Anota também a data. Dezessete anos é tempo demais para uma fita aparecer por acaso.",
     "MARA: Você parece conhecer esse tipo de arquivo.",
     "CRIS: Meu pai trabalhava com comunicação. Algumas coisas eu lembro, outras não.",
     "MARA: Quando lembrar, me fala. Não quero tirar conclusões sozinha.",
     "CRIS: Combinado. E agora vamos torcer por uma ligação normal."},
    {"MARA: A voz do terminal sabia o nome do motorista.",
     "CRIS: Isso significa que a gravação tinha dados sobre ele ou que alguém estava observando o terminal.",
     "MARA: A segunda opção me preocupa mais.",
     "CRIS: A mim também. O sistema estava desligado, segundo a segurança.",
     "MARA: Então a mensagem veio de fora do sistema oficial.",
     "CRIS: Ou de um equipamento antigo ligado a outra frequência.",
     "MARA: A mesma frequência que apareceu no arquivo do Rafael?",
     "CRIS: Ainda não sabemos. Mas eu gostaria de ver a etiqueta dessa fita.",
     "MARA: Quando a polícia liberar o prédio, vamos pedir o registro.",
     "CRIS: E, por favor, não atende a próxima chamada dizendo 'que noite tranquila'."},
    {"MARA: O cinema mostrou uma frase igual à da fita.",
     "CRIS: O arquivo nunca foi apagado. Parece uma mensagem, não uma ameaça direta.",
     "MARA: Talvez alguém esteja tentando avisar que a prova ainda existe.",
     "CRIS: Ou está tentando nos fazer procurar no lugar errado.",
     "MARA: A etiqueta de reprodução tinha a mesma idade da gravação.",
     "CRIS: Isso aponta para um equipamento que foi reaproveitado.",
     "MARA: Você sabe se a antiga central usava projetores ou transmissores?",
     "CRIS: Não exatamente. Meu pai nunca falava do trabalho em detalhes.",
     "MARA: Tudo bem. Não vou te pressionar.",
     "CRIS: Obrigada. Só não quero que a próxima pessoa pague por essa história."},
    {"MARA: O crachá da estufa tinha a inscrição Manutenção de Transmissão.",
     "CRIS: Então alguém com acesso técnico circulou por lugares que não têm relação entre si.",
     "MARA: Arquivo, terminal, cinema e estufa.",
     "CRIS: Talvez os locais guardem partes de um mesmo sistema antigo.",
     "MARA: Ou sejam pontos onde alguém deixou pistas.",
     "CRIS: A letra A no crachá pode ser uma inicial, mas não é suficiente.",
     "MARA: Não vamos transformar uma letra em acusação.",
     "CRIS: Meu pai dizia exatamente isso: uma pista não é uma prova.",
     "MARA: Você lembra de muita coisa dele quando a gente fala dessas gravações.",
     "CRIS: Acho que eu passei anos tentando não lembrar."},
    {"MARA: Agora a frequência da rádio apareceu no farol.",
     "CRIS: E a voz pediu para restaurar uma transmissão.",
     "MARA: Você mencionou que seu pai usava frequências antigas.",
     "CRIS: Ele consertava transmissores. Tinha um caderno cheio de códigos.",
     "MARA: Você ainda tem esse caderno?",
     "CRIS: Tenho. Mas nunca consegui entender tudo.",
     "MARA: Talvez ele ajude com a próxima pista.",
     "CRIS: Se a gente chegar até ela sem colocar ninguém em risco.",
     "MARA: Essa é a regra daqui para frente.",
     "CRIS: Então deixa o café pronto. Acho que a madrugada ainda está longe de acabar."},
    {"MARA: A Dora encontrou uma ligação de emergência de dezessete anos atrás.",
     "CRIS: E alguém chamou meu pai pelo nome.",
     "MARA: Você parece estar tentando encaixar uma lembrança.",
     "CRIS: Meu pai chegou em casa naquela época com uma fita e disse que eu não devia ouvir.",
     "MARA: Você chegou a ouvir?",
     "CRIS: Só um pedaço. Uma mulher dizia que precisava de ajuda.",
     "MARA: Você acha que era sua mãe?",
     "CRIS: Na época eu não reconheci. Agora tenho medo de reconhecer.",
     "MARA: Não precisa ouvir nada sozinha. Estou aqui.",
     "CRIS: Eu sei. Obrigada por não desligar."},
    {"MARA: O Caio pediu uma chave de fenda para forçar um carro.",
     "CRIS: E eu não ia deixar a gente orientar alguém a arrombar um veículo sem saber a história toda.",
     "MARA: Você encontrou uma alternativa no caderno.",
     "CRIS: Assistência rodoviária, guarita e polícia. O importante era tirar o Caio da exposição.",
     "MARA: A parte mais estranha foi a mãe dele aparecer e depois negar que saiu de casa.",
     "CRIS: O segurança também viu alguém. Não parece ter sido só imaginação.",
     "MARA: Você percebeu que a pessoa usou o nome dele?",
     "CRIS: Sim. Como a voz do terminal. Alguém sabe quem está do outro lado.",
     "MARA: E parece saber quem está escutando daqui.",
     "CRIS: Então não devemos dizer nossos nomes desnecessariamente no ar."},
    {"MARA: O planetário guardava o mesmo horário e a mesma frequência.",
     "CRIS: E a frase 'a última linha está aberta'.",
     "MARA: Talvez exista uma linha interna que nunca foi desligada.",
     "CRIS: Meu pai dizia que os sistemas antigos tinham circuitos de reserva.",
     "MARA: Você consegue lembrar como eram identificados?",
     "CRIS: Alguns usavam números de lote. O quatro era um dos setores.",
     "MARA: ARQUIVO 04 pode ser o setor, não só a gravação.",
     "CRIS: Isso explicaria por que o mesmo código aparece em lugares diferentes.",
     "MARA: Vou deixar essa hipótese anotada, sem tratar como certeza.",
     "CRIS: Boa. A gente precisa de prova, não de mais uma teoria."},
    {"MARA: A van tinha um papel com Sistema de Restauração de Frequência.",
     "CRIS: A inicial A voltou a aparecer.",
     "MARA: Talvez seja o nome de alguém.",
     "CRIS: Ou o início de uma palavra. Precisamos de mais contexto.",
     "MARA: Você está mais quieta desde a última chamada.",
     "CRIS: Acho que estou chegando perto de uma lembrança que tentei esquecer.",
     "MARA: Não precisa carregar isso sozinha.",
     "CRIS: Se o nome do meu pai estiver nos documentos, vou precisar saber.",
     "MARA: Vamos descobrir juntas.",
     "CRIS: Só espero que a próxima ligação explique por que estão nos procurando."},
    {"MARA: Miguel reconheceu sua mãe na gravação.",
     "CRIS: Eu reconheci antes de ele terminar a frase.",
     "MARA: Você não precisa fingir que está bem.",
     "CRIS: Passei dezessete anos achando que ela tinha ido embora.",
     "MARA: E agora sabemos que ela tentou pedir ajuda.",
     "CRIS: Meu pai guardou a gravação, mas alguém mandou interromper o registro.",
     "MARA: A próxima chamada pode ser a pessoa que sabe quem mandou.",
     "CRIS: Ou alguém tentando impedir que a gente descubra.",
     "MARA: Vamos manter a linha e as provas preservadas.",
     "CRIS: Eu não vou deixar apagarem a voz dela outra vez."},
    {"MARA: A madrugada está quase terminando, mas ainda não parece real.",
     "CRIS: O arquivo está preservado. Agora precisamos decidir o que fazer com ele.",
     "MARA: A gravação deve ser entregue às autoridades e ao público, sem destruir o original.",
     "CRIS: E meu pai finalmente vai deixar de ser só uma lembrança cheia de perguntas.",
     "MARA: Você quer ouvir a fita novamente?",
     "CRIS: Quero. Mas não agora. Primeiro preciso respirar.",
     "MARA: Eu fico aqui com você.",
     "CRIS: Obrigada por não me deixar sozinha na cabine.",
     "MARA: A gente começou essa noite como colegas de turno.",
     "CRIS: E terminou como duas pessoas que sabem que a verdade não pode ser apagada."}
};


/* Texto da tela "Como" (ao lado do post-it da parede). */
static const char *COMO_TEXT =
    "Você acompanha Mara e Cris na Rádio Horizonte 98.7, em Santa Aurora. "
    "Mara atende as ligações e toma as decisões; Cris ajuda com conhecimentos, lembranças e consultas. "
    "Durante uma etapa, escolha Consultar Cris para pedir uma orientação. Ela só pode ser consultada uma vez por etapa e nem sempre saberá a resposta. "
    "Cada decisão é definitiva: não existe voltar atrás. Algumas respostas salvam pessoas; outras podem piorar a situação. "
    "Depois de cada ocorrência, Mara e Cris conversam antes da próxima chamada. "
    "Use o caderno para conhecimentos de emergência e o mapa apenas como referência. "
    "Mara permanece na cabine durante toda a madrugada. E ou Esc fecha esta tela.";

/* Comentários curtos de Mara e Cris nos intervalos de espera. */
#define N_THOUGHTS 14
static const char *THOUGHTS[N_THOUGHTS] = {
    "MARA: A linha está quieta. Aproveita para respirar, Cris.",
    "CRIS: Estou bem. Só queria que o telefone parasse de tocar por alguns minutos.",
    "MARA: Vou deixar o caderno aberto. Talvez a próxima pessoa precise de uma orientação rápida.",
    "CRIS: Não quero que a gente confunda uma pista com uma certeza.",
    "MARA: A cidade parece distante daqui, mas cada voz chega muito perto.",
    "CRIS: Quando alguém liga com medo, a gente precisa ouvir antes de mandar fazer qualquer coisa.",
    "MARA: Confere as anotações. Não quero depender só da memória.",
    "CRIS: Meu pai dizia que uma gravação preservada vale mais que dez lembranças incompletas.",
    "MARA: Ainda temos tempo. Vamos com calma.",
    "CRIS: E, se eu não souber alguma coisa, vou falar. Não vou inventar resposta.",
    "MARA: Boa. Prefiro uma dúvida honesta a uma certeza perigosa.",
    "CRIS: A frequência está limpa por enquanto. Isso não quer dizer que estamos sozinhas.",
    "MARA: Quando a próxima pessoa ligar, deixa ela terminar de falar.",
    "CRIS: Estou aqui. Vamos atender juntas."
};

/* Itens na cena 2D (coordenadas da tela 960x540).
   Posicoes medidas sobre a cabine clara (assets/cabine.ppm), que e a cena padrao.
   Ordem = ordem das setas. Interruptor e Como sao pontos de clique sem sprite. */
static const int ITEM_X[OB_COUNT] = {227, 391, 436, 290, 515, 170, 690,
                                   180, 866, 60, 10, 180, 705, 550,
                                   484, 225, 528, 266, 654};
static const int ITEM_Y[OB_COUNT] = {247, 411, 156, 203, 257, 418, 458,
                                   10, 466, 0, 470, 140, 230, 170,
                                   246, 128, 168, 312, 152};
static const int ITEM_W[OB_COUNT] = {202, 167, 136, 40, 36, 84, 76,
                                   600, 50, 55, 35, 250, 145, 335,
                                   42, 256, 62, 138, 124};
static const int ITEM_H[OB_COUNT] = {161, 64, 100, 38, 42, 56, 54,
                                   480, 40, 500, 35, 365, 55, 335,
                                   62, 172, 146, 195, 165};
/* Em que vista cada item aparece (frente, esquerda, direita ou tras). */
static const int ITEM_VIEW[OB_COUNT] = {0, 0, 0, 0, 0, 0, 0,
                                        1, 1, 1, 1,  2, 2, 2, 2,  3, 3, 3, 3};
/* Texto ao examinar cada item das vistas laterais e traseira. */
static const char *ITEM_READ[12] = {
    "A persiana está fechada. Pelas frestas, dá para ver a rua vazia e um poste apagado.",
    "Garrafa térmica com café frio. Ninguém bebeu desde a meia-noite.",
    "Um cano de água corre pela parede, com a válvula apertada demais. Quando alguém passa no corredor, ele treme.",
    "Outra garrafa, vazia, junto ao rodapé. A tampa está rosqueada de forma torta.",
    "A porta de madeira está encostada. Uma fresta deixa passar o corredor escuro.",
    "Um segundo transmissor, desligado. Não há ninguém do outro lado.",
    "Armário de metal trancado. Um LED vermelho pisca de vez em quando.",
    "Mapa menor, com alfinetes em alguns pontos da cidade.",
    "Quadro de avisos com um bilhete antigo: Não deixe a linha aberta sem ninguém.",
    "Extintor de incêndio. O lacre está rompido e o pino caído no chão.",
    "Cadeira de escritório, virada de costas para a parede, como se alguém tivesse saído às pressas.",
    "Quadro elétrico. Uma das chaves está desligada, com uma etiqueta escrita Porão."
};
static const char *VIEW_NAME[VIEW_COUNT] = {"Frente", "Esquerda", "Direita", "Trás"};

bool game_item_rect(int i, int *x, int *y, int *w, int *h)
{
    /* A selecao pode sobreviver a uma troca de vista ou a um input repetido.
       Nunca indexar as tabelas com um item invalido. */
    if (i < 0 || i >= OB_COUNT || !x || !y || !w || !h) return false;
    *x = ITEM_X[i]; *y = ITEM_Y[i]; *w = ITEM_W[i]; *h = ITEM_H[i];
    return true;
}

void game_sfx(int sfx)
{
    int prox = (G.sfx_head + 1) % 32;
    if (prox == G.sfx_tail) return;       /* fila cheia: descarta */
    G.sfx_q[G.sfx_head] = sfx;
    G.sfx_head = prox;
}

int game_sfx_next(void)
{
    if (G.sfx_tail == G.sfx_head) return -1;
    int s = G.sfx_q[G.sfx_tail];
    G.sfx_tail = (G.sfx_tail + 1) % 32;
    return s;
}

static void say(const char *s, float secs)
{
    snprintf(G.msg, sizeof G.msg, "%s", s);
    G.msg_t = secs;
    G.rev_ptr = NULL;                     /* o texto da faixa comeca a aparecer de novo */
}

/* RB (dir=+1) e LB (dir=-1). Esquerda: RB volta a frente. Direita: LB volta a frente. */
const char *game_texto_revelavel(void)
{
    if (G.scene == SC_LETTER) return G.read_text;
    if (G.scene == SC_RADIO && G.dlg_case >= 0 && G.dlg_phase == 2) return G.result;
    if (G.scene == SC_CABIN) {
        if (G.msg_t > 0) return G.msg;
        if (game_pending_case() >= 0) return NULL;      /* aviso fixo, sem digitacao */
        return game_thought();
    }
    return NULL;
}

/* Salas ao redor: todas as outras, da mais perto para a mais longe (LB/RB na cabine). */
void game_turn(int dir)
{
    if (G.scene != SC_CABIN && G.scene != SC_RADIO) return;
    if (dir == 0) return;

    /* Anel fixo e validado: frente -> direita -> tras -> esquerda.
       Se algum estado antigo/corrompido trouxer uma vista invalida, recupera frente. */
    static const int ANEL[4] = {VIEW_FRENTE, VIEW_DIR, VIEW_TRAS, VIEW_ESQ};
    int pos = 0;
    bool encontrado = false;
    for (int k = 0; k < 4; k++) {
        if (ANEL[k] == G.view) { pos = k; encontrado = true; break; }
    }
    if (!encontrado) {
        G.view = VIEW_FRENTE;
        pos = 0;
    }
    int passo = dir > 0 ? 1 : 3;
    int nv = ANEL[(pos + passo) % 4];
    if (nv < 0 || nv >= VIEW_COUNT) nv = VIEW_FRENTE;
    G.view = nv;
    G.target = -1;
    char msg[64];
    snprintf(msg, sizeof msg, "Vista: %s", VIEW_NAME[nv]);
    say(msg, 1.5f);
}

bool game_obj_visible(int i)
{
    if (i < 0 || i >= OB_COUNT) return false;
    if (G.view < VIEW_FRENTE || G.view >= VIEW_COUNT) return false;
    if (i == OB_COMO) return false;       /* o Como saiu do jogo */
    if (ITEM_VIEW[i] != G.view) return false;   /* so os itens da vista em que a sala esta */
    if (i == OB_LETTER0) return G.min >= 22 * 60 + LETTER_WHEN[0] && !G.letter_got[0];
    if (i == OB_LETTER1) return G.min >= 22 * 60 + LETTER_WHEN[1] && !G.letter_got[1];
    return true;
}

/* Item sob a posicao (x,y) da tela, ou -1. */
static int item_at(int x, int y)
{
    for (int i = 0; i < OB_COUNT; i++) {
        if (!game_obj_visible(i)) continue;
        if (x >= ITEM_X[i] && x <= ITEM_X[i] + ITEM_W[i] && y >= ITEM_Y[i] && y <= ITEM_Y[i] + ITEM_H[i])
            return i;
    }
    return -1;
}

/* Item escolhido pelo jogador (setas ou mouse). -1 quando nada foi escolhido ainda. */
int game_target(void)
{
    if (G.target < 0 || G.target >= OB_COUNT || !game_obj_visible(G.target)) return -1;
    if (G.scene == SC_RADIO && G.target == OB_RADIO) return -1;   /* na ligacao o radio nao entra no D-pad */
    return G.target;
}

/* Seta anda pela ordem dos itens visiveis. Sem escolha, a primeira seta cai no
   primeiro item (direita/baixo) ou no ultimo (esquerda/cima). */
static void select_step(int dir)
{
    int cur = game_target();
    int base = cur >= 0 ? cur : (dir > 0 ? -1 : OB_COUNT);
    for (int k = 1; k <= OB_COUNT; k++) {
        int n = ((base + dir * k) % OB_COUNT + OB_COUNT) % OB_COUNT;
        if (!game_obj_visible(n)) continue;
        if (G.scene == SC_RADIO && n == OB_RADIO) continue;   /* durante a ligacao, so os itens da mesa */
        G.target = n;
        return;
    }
}

void game_mouse(int x, int y)
{
    if (G.interlude_active) { G.target = -1; return; }
    int hit = item_at(x, y);
    if (hit >= 0 && G.scene == SC_CABIN) G.target = hit;
}

void game_clock(char *buf, int n)
{
    int m = (int)G.min;
    snprintf(buf, n, "%02d:%02d", (m / 60) % 24, m % 60);
}

const char *game_node_name(int i)
{
    return NODE_NAME[i];
}

/* Variacao visual das posicoes no mapa (so desenho; as rotas continuam na grade). */
static const int NODE_JX[NODE_COUNT] = {-14, 10, 16, -8, 6, -18, 12, -6, 14, 0, 8, -10, 6};
static const int NODE_JY[NODE_COUNT] = {10, 12, 8, 14, -10, 12, -6, 10, -12, 0, 10, -8, 12};

void game_node_xy(int i, int *x, int *y)
{
    *x = 200 + NODE_C[i] * 200 + NODE_JX[i];
    *y = 90 + NODE_R[i] * 108 + NODE_JY[i];
}

int game_travel_cost(int a, int b)
{
    int c = abs(NODE_C[a] - NODE_C[b]) + abs(NODE_R[a] - NODE_R[b]);
    return c * 2 > 1 ? c * 2 : 1;
}

void game_route(int to, char *buf, int n)
{
    int dc = NODE_C[to] - NODE_C[G.pos], dr = NODE_R[to] - NODE_R[G.pos];
    char part[3][64];
    int np = 0;
    if (dc > 0) snprintf(part[np++], 64, "%d quadra%s para a direita", dc, dc > 1 ? "s" : "");
    if (dc < 0) snprintf(part[np++], 64, "%d quadra%s para a esquerda", -dc, -dc > 1 ? "s" : "");
    if (dr > 0) snprintf(part[np++], 64, "%d quadra%s para baixo", dr, dr > 1 ? "s" : "");
    if (dr < 0) snprintf(part[np++], 64, "%d quadra%s para cima", -dr, -dr > 1 ? "s" : "");
    buf[0] = 0;
    if (np == 0) { snprintf(buf, n, "já está aqui"); return; }
    for (int i = 0; i < np; i++) {
        size_t used = strlen(buf);
        snprintf(buf + used, (size_t)n - used, "%s%s", i ? ", " : "", part[i]);
    }
}

int game_pending_case(void)
{
    for (int i = 0; i < MAX_CASES; i++)
        if (G.cases[i].state == CS_RINGING || G.cases[i].state == CS_ACTIVE) return i;
    return -1;
}

static void hurt(void)
{
    G.lives--;
    G.flash = 1.0f;
    G.shake = 0.6f;
}

static void start_stage(int ci)
{
    if (ci < 0 || ci >= MAX_CASES) return;
    CaseRt *c = &G.cases[ci];
    if (!c->def || c->si < 0 || c->si >= c->def->nstages) return;
    const Stage *s = &c->def->st[c->si];
    c->state = c->si == 0 ? CS_RINGING : CS_ACTIVE;
    G.scene = SC_RADIO;
    if (c->si == 0) game_sfx(SFX_ESTATICA);
    G.dlg_case = ci;
    G.dlg_phase = 0;
    G.typed = 0;
    G.fala_i = 0;
    G.sel = 0;
    G.timer = s->secs;
    G.timer_on = s->secs > 0;
    G.timer_sec = -1;
    G.consult_used = false;
    G.consulting = false;
    G.result[0] = 0;
}

/* Linha i do texto da etapa (uma fala por linha). */
const char *game_fala_linha(const Stage *s, int i, int *len)
{
    const char *p = s->text;
    for (int k = 0; k < i; k++) {
        const char *nl = strchr(p, '\n');
        if (!nl) break;
        p = nl + 1;
    }
    const char *nl = strchr(p, '\n');
    *len = nl ? (int)(nl - p) : (int)strlen(p);
    return p;
}

int game_fala_total(const Stage *s)
{
    int n = 1;
    for (const char *p = s->text; *p; p++) if (*p == '\n') n++;
    return n;
}

static void open_radio(void)
{
    int ci = game_pending_case();
    G.scene = SC_RADIO;
    if (G.target == OB_RADIO) G.target = -1;
    if (ci < 0) { G.dlg_case = -1; return; }
    start_stage(ci);
}

static void start_interlude(int ci)
{
    if (ci < 0) ci = 0;
    if (ci >= N_INTERLUDES) ci = N_INTERLUDES - 1;
    G.scene = SC_CABIN;
    G.dlg_case = -1;
    G.dlg_phase = 0;
    G.timer_on = false;
    G.result[0] = 0;
    G.msg[0] = 0;
    G.msg_t = 0.0f;
    G.interlude_active = true;
    G.target = -1;
    G.interlude_case = ci;
    G.interlude_line = 0;
    G.interlude_timer = INTERLUDE_SECONDS;
    G.gap_t = 0.0f;
    G.prev_pend = -1;
    G.rev_ptr = NULL;
    G.th_show = 0.0f;
    game_sfx(SFX_VINHETA);
}

static void finish_campaign(void)
{
    G.over = true;
    G.scene = SC_OVER;
    game_sfx(SFX_FIM);
    if (G.story_score >= 23 && G.lives >= 2 && G.failed_cases <= 1) {
        snprintf(G.over_title, sizeof G.over_title, "VERDADE RESTAURADA");
        snprintf(G.over_sub, sizeof G.over_sub,
                 "A gravação foi preservada e a verdade veio a público. Enter para jogar novamente.");
    } else if (G.story_score >= 9 && G.lives >= 1) {
        snprintf(G.over_title, sizeof G.over_title, "VERDADE INCOMPLETA");
        snprintf(G.over_sub, sizeof G.over_sub,
                 "Parte das provas sobreviveu, mas algumas respostas se perderam. Enter para jogar novamente.");
    } else {
        snprintf(G.over_title, sizeof G.over_title, "SINAL PERDIDO");
        snprintf(G.over_sub, sizeof G.over_sub,
                 "O ARQUIVO 04 desapareceu novamente. Enter para tentar outra vez.");
    }
}

static void advance_interlude(void)
{
    if (!G.interlude_active) return;
    G.interlude_line++;
    if (G.interlude_line < INTERLUDE_LINES) {
        G.interlude_timer = INTERLUDE_SECONDS;
        G.rev_ptr = NULL;
        return;
    }
    int finished_case = G.interlude_case;
    G.interlude_active = false;
    G.interlude_timer = 0.0f;
    G.rev_ptr = NULL;
    if (finished_case >= MAX_CASES - 1) {
        finish_campaign();
        return;
    }
    /* Pausa curta depois da conversa: a próxima chamada só toca depois disso. */
    G.gap_t = 3.0f;
    G.prev_pend = -1;
    G.th_t = 2.0f;
}

static void after_result(void)
{
    int ci = G.dlg_case;
    if (ci < 0 || ci >= MAX_CASES) { G.scene = SC_CABIN; return; }
    CaseRt *c = &G.cases[ci];

    /* Consulta não consome a decisão nem avança a etapa. */
    if (G.consulting) {
        G.consulting = false;
        G.scene = SC_RADIO;
        G.dlg_phase = 1;
        G.sel = 0;
        G.timer_sec = -1;
        const Stage *s = &G.cases[ci].def->st[G.cases[ci].si];
        G.timer_on = s->secs > 0.0f && G.timer > 0.0f;
        return;
    }

    if (c->state == CS_DONE) {
        if (!c->failure_counted) { G.failed_cases++; c->failure_counted = true; }
        start_interlude(ci);
        return;
    }
    c->si++;
    if (c->si >= c->def->nstages) {
        c->state = CS_DONE;
        G.solved++;
        start_interlude(ci);
        return;
    }
    start_stage(ci);
}

static void answer(int i)
{
    if (G.dlg_case < 0 || G.dlg_case >= MAX_CASES) return;
    CaseRt *c = &G.cases[G.dlg_case];
    if (!c->def || c->si < 0 || c->si >= c->def->nstages) return;
    const Stage *s = &c->def->st[c->si];
    if (i < 0 || i >= s->nopts) return;
    int ok = s->good[i];
    if (ok == -1) {
        if (G.consult_used) return;
        G.consult_used = true;
        G.consulting = true;
        G.timer_on = false;
        snprintf(G.result, sizeof G.result, "%s",
                 (s->consult && s->consult[0]) ? s->consult :
                 "CRIS: Não tenho certeza. Vamos nos ater ao que sabemos e evitar colocar alguém em risco.");
        G.dlg_phase = 2;
        game_sfx(SFX_PAPEL);
        return;
    }
    if (ok != 0 && ok != 1) return;
    game_sfx(ok ? SFX_ACERTO : SFX_ERRO);
    if (ok) G.story_score++;
    else {
        G.story_score--;
        c->fails++;
        if (s->critical) hurt();
    }
    if (c->si == 0 && !ok) {
        c->state = CS_DONE;
        snprintf(G.result, sizeof G.result, "%s",
                 (s->reaction[i] && s->reaction[i][0]) ? s->reaction[i] :
                 "A ligação termina sem que a orientação consiga ajudar a pessoa.");
    } else {
        snprintf(G.result, sizeof G.result, "%s",
                 (s->reaction[i] && s->reaction[i][0]) ? s->reaction[i] :
                 (ok ? "A orientação foi compreendida." : "A situação fica mais difícil, mas a conversa continua."));
    }
    G.dlg_phase = 2;
}

static void timeout_answer(void)
{
    if (G.dlg_case < 0 || G.dlg_case >= MAX_CASES) return;
    CaseRt *c = &G.cases[G.dlg_case];
    if (!c->def || c->si < 0 || c->si >= c->def->nstages) return;
    const Stage *s = &c->def->st[c->si];
    c->fails++;
    G.story_score--;
    game_sfx(SFX_ERRO);
    if (c->si == 0 || s->critical) hurt();
    snprintf(G.result, sizeof G.result,
             "O tempo terminou. %s", c->si == 0 ?
             "A pessoa encerra a ligação sem receber orientação." :
             "A situação piora porque ninguém conseguiu responder a tempo.");
    if (c->si == 0) c->state = CS_DONE;
    G.dlg_phase = 2;
}

static void radio_key(Key k)
{
    /* esquerda/direita escolhem um item da mesa durante a ligacao (nunca o radio); nao giram a cabeca */
    if (k == K_LEFT) { select_step(-1); return; }
    if (k == K_RIGHT) { select_step(1); return; }
    if (k == K_M) { open_map(); return; }
    if ((k == K_E || k == K_ENTER) && game_target() >= 0) { interact(); return; }
    if (G.dlg_case < 0) {
        if (k == K_E || k == K_ENTER || k == K_ESC) G.scene = SC_CABIN;
        return;
    }
    const Stage *s = &G.cases[G.dlg_case].def->st[G.cases[G.dlg_case].si];
    if (G.dlg_phase == 0) {
        if (k == K_E || k == K_ENTER || k == K_ESC) {
            int len;
            game_fala_linha(s, G.fala_i, &len);
            if (G.typed < len) { G.typed = (float)len; return; }     /* 1o aperto: completa a linha */
            if (G.fala_i + 1 < game_fala_total(s)) { G.fala_i++; G.typed = 0; }   /* proxima fala */
            else { G.dlg_phase = 1; G.typed = 9999.0f; }              /* ultima fala: abre as opcoes */
        }
        return;
    }
    if (G.dlg_phase == 1) {
        int n = game_opt_count(s);
        if (n <= 0) return;
        if (k == K_UP || k == K_W || k == K_DOWN || k == K_S) G.target = -1;   /* volta o foco para as opcoes */
        if (k == K_UP || k == K_W) G.sel = (G.sel + n - 1) % n;
        if (k == K_DOWN || k == K_S) G.sel = (G.sel + 1) % n;
        if (k == K_1 && n >= 1) G.sel = 0;
        if (k == K_2 && n >= 2) G.sel = 1;
        if (k == K_3 && n >= 3) G.sel = 2;
        if (k == K_E || k == K_ENTER) answer(G.sel);
        return;
    }
    if (G.dlg_phase == 2 && (k == K_E || k == K_ENTER)) after_result();
}

void game_travel(int to)
{
    G.scene = SC_CABIN;
    if (to == G.pos) return;
    int cost = game_travel_cost(G.pos, to);
    G.min += cost;
    G.pos = to;
    char msg[160];
    snprintf(msg, sizeof msg, "Você chegou a %s. (%d min)", NODE_NAME[to], cost);
    say(msg, 2.5f);
    for (int i = 0; i < MAX_CASES; i++) {
        CaseRt *c = &G.cases[i];
        if (c->state != CS_TRAVEL || strcmp(c->def->at, NODE_NAME[to]) != 0) continue;
        if (c->si >= c->def->nstages) {
            c->state = CS_DONE;
            G.solved++;
            say("Pessoa segura.", 3);
        } else {
            start_stage(i);
        }
        return;
    }
}

static void open_map(void)
{
    /* abertura instantanea, na luz que estiver acesa (sem quadros da cabine clara) */
    G.map_origem = G.scene;
    G.scene = SC_MAP;
    game_sfx(SFX_PAPEL);
}

static void close_map(void)
{
    game_sfx(SFX_PAPEL);
    G.scene = G.map_origem;
    if (G.scene == SC_RADIO) G.target = -1;
}

static void map_key(Key k)
{
    /* o mapa so guia a pessoa por fala: sem viagens. B (Esc) sai. */
    if (k == K_M || k == K_ESC) close_map();
}

/* Menu: 0 NOVO JOGO, 1 CONTINUAR (sem progresso salvo: desativado), 2 COMO JOGAR, 3 SAIR. */
static void menu_key(Key k)
{
    /* 0 NOVO JOGO, 1 CONTINUAR (sem progresso: desativado), 2 COMO JOGAR (retirado), 3 SAIR. */
    if (k == K_UP || k == K_W) { do G.menu_sel = (G.menu_sel + 3) % 4; while (G.menu_sel == 1 || G.menu_sel == 2); }
    if (k == K_DOWN || k == K_S) { do G.menu_sel = (G.menu_sel + 1) % 4; while (G.menu_sel == 1 || G.menu_sel == 2); }
    if (k == K_E || k == K_ENTER) {
        if (G.menu_sel == 3) { G.quit = true; return; }
        if (G.menu_sel == 2) {
            G.read_text = COMO_TEXT;
            G.letter_back = SC_MENU;
            G.scene = SC_LETTER;
            return;
        }
        game_init();
        G.scene = SC_CABIN;
        game_sfx(SFX_VINHETA);
    }
}

static void interact(void)
{
    Scene origem = G.scene;               /* cabine ou radio (durante a ligacao) */
    int t = game_target();
    if (t < 0) {
        if (origem == SC_CABIN) {
            if (game_pending_case() >= 0) { open_radio(); return; }
            say("Nada para mexer agora.", 1.5f);
        }
        return;
    }
    if (t == OB_RADIO) { open_radio(); return; }
    if (t == OB_NOTEBOOK) { G.read_text = CARTILHA; G.letter_back = origem; G.scene = SC_LETTER; game_sfx(SFX_PAPEL); return; }
    if (t == OB_MAP) { open_map(); return; }
    if (t == OB_SWITCH) {
        G.luz_apagada = !G.luz_apagada;
        game_sfx(SFX_CLIQUE);
        G.adapt_t0 = G.t;   /* olhos se adaptando: clarao que cai rapido */
        say(G.luz_apagada ? "Você apagou a luz da cabine." : "Você acendeu a luz da cabine.", 2);
        return;
    }
    if (t >= OB_PERSIANA) {
        G.read_text = ITEM_READ[t - OB_PERSIANA];
        G.letter_back = origem;
        G.scene = SC_LETTER;
        game_sfx(SFX_PAPEL);
        return;
    }
    int li = t - OB_LETTER0;
    G.letter_got[li] = true;
    G.read_text = LETTER_TEXT[li];
    G.letter_back = origem;
    G.scene = SC_LETTER;
    game_sfx(SFX_PAPEL);
}

void game_init(void)
{
    memset(&G, 0, sizeof G);
    G.scene = SC_MENU;
    G.adapt_t0 = -100.0f;     /* sem clarao de adaptacao no inicio */
    G.trans_t = -1.0f;        /* sem transicao (0 seria transicao ativa) */
    G.trans_dir = 1;
    G.flick_idx = -1;
    G.menu_t = 3.0f;
    G.th_t = 2.0f;             /* primeiro pensamento do locutor logo no inicio */
    G.gap_t = 8.0f;            /* primeira ligacao 8 s depois do inicio */
    G.prev_pend = -1;
    G.story_score = 0;
    G.failed_cases = 0;
    G.interlude_active = false;
    G.interlude_case = -1;
    G.interlude_line = 0;
    G.interlude_timer = 0.0f;
    G.min = 22 * 60;
    G.lives = 3;
    G.pos = CABIN_NODE;
    G.map_sel = CABIN_NODE;
    G.dlg_case = -1;
    G.target = -1;
    for (int i = 0; i < MAX_CASES; i++) {
        G.cases[i].def = &CASES[i];
        G.cases[i].state = CS_WAIT;
    }
    say("00h00. Rádio Horizonte 98.7, Santa Aurora. Mara e Cris iniciam a transmissão da madrugada.", 5);
}

static uint32_t rng_estado = 88172645u;

static float rnd_entre(float a, float b)
{
    rng_estado ^= rng_estado << 13;
    rng_estado ^= rng_estado >> 17;
    rng_estado ^= rng_estado << 5;
    return a + (b - a) * ((float)(rng_estado & 0xFFFF) / 65535.0f);
}

/* Menu: de tempos em tempos, pulsos curtos no escuro (5 etapas: escuro, claro, escuro, claro, escuro). */
static void menu_update(float dt)
{
    static const float DUR[5] = {0.09f, 0.06f, 0.05f, 0.10f, 0.12f};
    if (G.flick_idx >= 0) {
        G.flick_t += dt;
        if (G.flick_t >= DUR[G.flick_idx]) {
            G.flick_t = 0.0f;
            G.flick_idx++;
            if (G.flick_idx >= 5) {
                G.flick_idx = -1;
                G.menu_t = rnd_entre(4.0f, 8.0f);
            }
        }
    } else {
        G.menu_t -= dt;
        if (G.menu_t <= 0.0f) { G.flick_idx = 0; G.flick_t = 0.0f; game_sfx(SFX_TIQUE); }
    }
}

bool game_wants_quit(void)
{
    return G.quit;
}

void game_frame(float dt)
{
    G.t += dt;
    G.msg_t -= dt;
    G.flash = fmaxf(0.0f, G.flash - dt * 1.5f);
    G.shake = fmaxf(0.0f, G.shake - dt);
    if (G.scene == SC_MENU) menu_update(dt);
    if (G.over) return;
    /* zumbido da sala: ligado na cabine e no radio */
    int quer_zumbido = (G.scene == SC_CABIN || G.scene == SC_RADIO);
    if (quer_zumbido != G.hum_on) { G.hum_on = quer_zumbido; game_sfx(quer_zumbido ? SFX_HUM_ON : SFX_HUM_OFF); }
    if (G.lives <= 0) {
        G.over = true; G.scene = SC_OVER;
        game_sfx(SFX_FIM);
        snprintf(G.over_title, sizeof G.over_title, "SINAL PERDIDO");
        snprintf(G.over_sub, sizeof G.over_sub, "Salvas: %d. Enter para tentar de novo.", G.solved);
        return;
    }
    if (G.min >= 30 * 60 && !G.interlude_active) {
        G.over = true; G.scene = SC_OVER;
        game_sfx(SFX_VINHETA); game_sfx(SFX_SINO);
        snprintf(G.over_title, sizeof G.over_title, "AMANHECEU");
        snprintf(G.over_sub, sizeof G.over_sub, "Salvas: %d de %d. Enter para jogar de novo.", G.solved, MAX_CASES);
        return;
    }
    /* Durante o interlúdio, nenhuma ligação nova pode entrar. */
    bool estava_em_interludio = G.interlude_active;
    if (G.interlude_active && G.scene == SC_CABIN) {
        G.interlude_timer -= dt;
        if (G.interlude_timer <= 0.0f) advance_interlude();
    }
    if (!G.interlude_active && !estava_em_interludio && !G.over) {
        /* As chamadas são sequenciais: o próximo caso só entra após a conversa entre Mara e Cris. */
        int pend = game_pending_case();
        if (G.prev_pend >= 0 && pend < 0) G.gap_t = 3.0f;
        G.prev_pend = pend;
        if (pend < 0 && G.gap_t > 0.0f) {
            G.gap_t -= dt;
        } else if (pend < 0) {
            for (int i = 0; i < MAX_CASES; i++) {
                CaseRt *c = &G.cases[i];
                if (c->state != CS_WAIT) continue;
                c->state = CS_RINGING;
                G.ring_t = 0.0f;
                char aviso[160];
                snprintf(aviso, sizeof aviso, "Rádio Horizonte: chamada de %s. Atenda no rádio.", c->def->at);
                say(aviso, 4);
                break;
            }
        }
    }
    /* telefone toca so enquanto uma ligacao espera ser atendida (CS_RINGING), nao durante a conversa */
    int chamando = 0;
    for (int i = 0; i < MAX_CASES; i++) if (G.cases[i].state == CS_RINGING) chamando = 1;
    if (!chamando) G.ring_t = 0.0f;
    if (chamando && G.scene == SC_CABIN) {
        G.ring_t -= dt;
        if (G.ring_t <= 0.0f) { game_sfx(SFX_TOQUE); G.ring_t = 3.5f; }
    }
    if (G.scene == SC_RADIO && G.dlg_case >= 0) {
        const Stage *s = &G.cases[G.dlg_case].def->st[G.cases[G.dlg_case].si];
        if (G.dlg_phase == 0) {
            int len;
            game_fala_linha(s, G.fala_i, &len);
            float antes = G.typed;
            G.typed += dt * 70.0f;
            if (G.typed > (float)len) G.typed = (float)len;   /* para no fim da linha, espera E */
            if ((int)(G.typed / 3.0f) > (int)(antes / 3.0f)) game_sfx(SFX_CLIQUE);   /* clique a cada 3 letras */
        } else if (G.dlg_phase == 1) {
            if (G.timer_on) {
                G.timer -= dt;
                int seg = (int)ceilf(G.timer);
                if (G.timer <= 3.0f && G.timer > 0.0f && seg != G.timer_sec) { G.timer_sec = seg; game_sfx(SFX_TIQUE); }
                if (G.timer <= 0) timeout_answer();
            }
        }
    }
    /* texto da faixa e cartas: aparece letra por letra, com clique a cada 3 caracteres */
    const char *texto = game_texto_revelavel();
    if (texto != G.rev_ptr || G.scene != G.rev_scene) { G.rev_ptr = texto; G.rev_scene = G.scene; G.rev = 0.0f; }
    if (texto) {
        float len = (float)strlen(texto);
        if (G.rev < len) {
            float antes = G.rev;
            G.rev += dt * 70.0f;
            if (G.rev > len) G.rev = len;
            if ((int)(G.rev / 3.0f) > (int)(antes / 3.0f)) game_sfx(SFX_CLIQUE);
        }
    }
    if (G.scene == SC_CABIN) G.min += dt * 0.50f;
    /* pensamentos do locutor: so quando nenhuma ligacao esta na linha */
    if (game_pending_case() >= 0) {
        G.th_show = 0.0f;
    } else if (G.scene == SC_CABIN) {
        if (G.th_show > 0.0f) {
            G.th_show -= dt;
        } else {
            G.th_t -= dt;
            if (G.th_t <= 0.0f) {
                G.th_idx = (G.th_idx + 1 + (int)rnd_entre(0.0f, (float)(N_THOUGHTS - 2))) % N_THOUGHTS;
                G.th_show = 6.0f;
                G.th_t = rnd_entre(3.0f, 6.0f);
            }
        }
    }
}

void game_key(Key k, bool down)
{
    G.held[k] = down;
    if (!down) return;
    if (G.interlude_active && G.scene == SC_CABIN) {
        if (k == K_E || k == K_ENTER) {
            const char *line = game_thought();
            if (line && G.rev < (float)strlen(line)) G.rev = (float)strlen(line);
            else advance_interlude();
        }
        return;
    }
    if (G.over) { if (k == K_ENTER || k == K_E) { game_init(); G.scene = SC_CABIN; } return; }
    if (k == K_Q) { game_turn(-1); return; }
    if (k == K_R) { game_turn(1); return; }
    switch (G.scene) {
    case SC_MENU:  menu_key(k); break;
    case SC_CABIN:
        /* esquerda/direita so GIRAM a cabeca (nao ha cidade para andar); cima/baixo escolhem o item */
        if (k == K_LEFT) game_turn(-1);
        else if (k == K_RIGHT) game_turn(1);
        else if (k == K_UP) select_step(-1);
        else if (k == K_DOWN) select_step(1);
        else if (k == K_M) open_map();
        else if (k == K_E || k == K_ENTER) interact();
        break;
    case SC_RADIO: radio_key(k); break;
    case SC_MAP:   map_key(k); break;
    case SC_LETTER:
        if (k == K_E || k == K_ENTER || k == K_ESC) {
            G.scene = G.letter_back;
            G.letter_back = SC_CABIN;
            if (G.scene == SC_RADIO) G.target = -1;
        }
        break;
    default: break;
    }
}

/* Clique do mouse: escolhe opcoes no radio e destinos no mapa (coords 960x600). */
void game_click(int x, int y)
{
    if (G.over) { game_init(); G.scene = SC_CABIN; return; }
    if (G.scene == SC_RADIO && G.dlg_case >= 0 && G.dlg_phase == 1) {
        const Stage *s = &G.cases[G.dlg_case].def->st[G.cases[G.dlg_case].si];
        for (int i = 0; i < game_opt_count(s); i++) {
            int oy, oh;
            game_opt_box(i, &oy, &oh);
            if (x >= RADIO_OPT_X && x <= RADIO_OPT_X + RADIO_OPT_W && y >= oy - 4 && y <= oy + oh + 4) {
                G.sel = i;
                G.target = -1;
                answer(i);
                return;
            }
        }
    }
    if (G.scene == SC_RADIO) {          /* clique na mesa durante a ligacao: escolhe o item (nunca o radio) */
        int hit = item_at(x, y);
        if (hit >= 0 && hit != OB_RADIO) G.target = hit;
    }
}

void game_debug_setup(const char *preset)
{
    if (strcmp(preset, "menu") == 0) { G.scene = SC_MENU; return; }
    G.scene = SC_CABIN;
    if (strncmp(preset, "vista_", 6) == 0) {         /* vista_esq, vista_dir, vista_tras */
        const char *v = preset + 6;
        if (strncmp(v, "frente", 6) == 0) G.view = VIEW_FRENTE;
        else if (strncmp(v, "esq", 3) == 0) G.view = VIEW_ESQ;
        else if (strncmp(v, "dir", 3) == 0) G.view = VIEW_DIR;
        else if (strncmp(v, "tras", 4) == 0) G.view = VIEW_TRAS;
        else G.view = VIEW_FRENTE;
        G.luz_apagada = strstr(v, "_escuro") != NULL;
        if (strstr(v, "_sel_extintor") != NULL) G.target = OB_EXTINTOR;
        else if (strstr(v, "_sel_cadeira") != NULL) G.target = OB_CADEIRA;
        else if (strstr(v, "_sel_eletrico") != NULL) G.target = OB_QUADROELET;
        else if (strstr(v, "_sel") != NULL)
            G.target = G.view == VIEW_TRAS ? OB_QUADRO :
                       G.view == VIEW_DIR ? OB_PORTA :
                       G.view == VIEW_ESQ ? OB_PERSIANA : OB_RADIO;
        return;
    }
    if (strcmp(preset, "interlude") == 0) {
        G.scene = SC_CABIN;
        G.interlude_active = true;
        G.interlude_case = 0;
        G.interlude_line = 0;
        G.interlude_timer = INTERLUDE_SECONDS;
        G.msg_t = 0.0f;
        G.target = -1;
        G.rev_ptr = NULL;
    } else if (strcmp(preset, "radio") == 0) {
        G.min = 22 * 60 + 11;
        G.cases[0].state = CS_RINGING;
        open_radio();
        G.dlg_phase = 1;
        G.typed = 9999;
        G.timer = G.cases[0].def->st[0].secs;
        G.fala_i = game_fala_total(&G.cases[0].def->st[0]) - 1;   /* ultima fala: opcoes ja abertas */
    } else if (strcmp(preset, "radio_fala1") == 0) {          /* primeira fala da conversa, esperando E */
        G.min = 22 * 60 + 11;
        G.cases[0].state = CS_RINGING;
        open_radio();
        G.dlg_phase = 0;
        G.fala_i = 0;
        G.typed = 9999;
    } else if (strcmp(preset, "map") == 0) {
        G.scene = SC_MAP;
    } else if (strcmp(preset, "letter") == 0) {
        G.read_text = CARTILHA;
        G.scene = SC_LETTER;
    } else if (strcmp(preset, "select_map") == 0) {
        G.target = OB_MAP;
    } else if (strcmp(preset, "select_radio") == 0) {
        G.target = OB_RADIO;
    } else if (strcmp(preset, "select_notebook") == 0) {
        G.target = OB_NOTEBOOK;
    } else if (strcmp(preset, "select_switch") == 0) {
        G.target = OB_SWITCH;
    } else if (strcmp(preset, "select_como") == 0) {
        G.target = OB_COMO;
    } else if (strcmp(preset, "escuro") == 0) {
        G.luz_apagada = true;
    } else if (strcmp(preset, "map_escuro") == 0) {
        G.luz_apagada = true;
        G.scene = SC_MAP;
    } else if (strcmp(preset, "select_carta0") == 0) {
        G.min = 22 * 60 + 30;          /* carta 0 ja chegou */
        G.target = OB_LETTER0;
    } else if (strcmp(preset, "select_carta1") == 0) {
        G.min = 23 * 60 + 10;          /* carta 1 ja chegou */
        G.target = OB_LETTER1;
    }
}

/* Largura do texto em linhas (mesma quebra de font_wrap, sem desenhar). */
int text_lines(const char *s, int maxw, int scale)
{
    if (!s || maxw <= 0 || scale <= 0) return 0;
    int maxc = maxw / (8 * scale);
    if (maxc < 1) maxc = 1;
    int lines = 0;
    const char *p = s;
    while (1) {
        const char *nl = strchr(p, '\n');
        const char *end = nl ? nl : p + strlen(p);
        if (end == p) lines++;
        int cur = 0, has = 0;
        const char *q = p;
        while (q < end) {
            while (q < end && *q == ' ') q++;
            if (q >= end) break;
            const char *w = q;
            while (q < end && *q != ' ') q++;
            int wl = 0;
            for (const char *c = w; c < q; c++) if ((((unsigned char)*c) & 0xC0) != 0x80) wl++;
            if (has && cur + 1 + wl > maxc) { lines++; cur = wl; }
            else cur = has ? cur + 1 + wl : wl;
            has = 1;
        }
        if (has) lines++;
        if (!nl) break;
        p = nl + 1;
    }
    return lines;
}

int game_opt_count(const Stage *s)
{
    if (!s || s->nopts < 0 || s->nopts > MAX_OPTS) return 0;
    if (G.consult_used) {
        int n = 0;
        for (int i = 0; i < s->nopts; i++) if (s->good[i] != -1) n++;
        return n;
    }
    return s->nopts;
}

void game_opt_label(const Stage *s, int i, char *buf, size_t n)
{
    if (!buf || n == 0) return;
    if (!s || i < 0 || i >= s->nopts) { buf[0] = '\0'; return; }
    if (s->good[i] == -1) snprintf(buf, n, "%d  Consultar Cris", i + 1);
    else snprintf(buf, n, "%d  %s", i + 1, s->opt[i] ? s->opt[i] : "Continuar");
}

/* Caixa da opcao i: altura cresce com o texto, para nada passar da caixa.
   Largura de referencia = caixa nao selecionada (a mais estreita). */
void game_opt_box(int i, int *y, int *h)
{
    *y = RADIO_OPT_Y;
    *h = RADIO_OPT_H;
    if (G.dlg_case < 0) return;
    const CaseRt *c = &G.cases[G.dlg_case];
    const Stage *s = &c->def->st[c->si];
    int yy = RADIO_OPT_Y;
    for (int j = 0; j < game_opt_count(s); j++) {
        char label[256];
        game_opt_label(s, j, label, sizeof label);
        int lines = text_lines(label, RADIO_OPT_W - 60 - 28, 1);
        int hj = lines * 16 + 14;
        if (hj < RADIO_OPT_H - 4) hj = RADIO_OPT_H - 4;
        if (j == i) { *y = yy; *h = hj; return; }
        yy += hj + 8;
    }
}

/* Pensamento do locutor a mostrar agora, ou NULL. */
const char *game_thought(void)
{
    if (G.scene != SC_CABIN) return NULL;
    if (G.interlude_active && G.interlude_case >= 0 && G.interlude_case < N_INTERLUDES &&
        G.interlude_line >= 0 && G.interlude_line < INTERLUDE_LINES)
        return INTERLUDES[G.interlude_case][G.interlude_line];
    if (G.th_show <= 0.0f || game_pending_case() >= 0) return NULL;
    return THOUGHTS[G.th_idx % N_THOUGHTS];
}
