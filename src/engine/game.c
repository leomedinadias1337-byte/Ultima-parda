/* Sinal Perdido: logica do jogo (sem desenho). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "engine/engine.h"
#include "engine/audio.h"

static void salvar_progresso(void);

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
    "CARTILHA DE EMERGÊNCIA\n\n"
    "1. Mantenha a pessoa na linha e peça que fale baixo.\n"
    "2. Pergunte onde ela está e o que vê ao redor.\n"
    "3. Não mande ninguém pular ou correr no escuro.\n"
    "4. Chame a polícia (190) quando houver ameaça direta.\n"
    "5. Oriente passos curtos e calmos. Quem gira forte quebra a chave.";

static const char *LETTER_TEXT[2] = {
    "\"Sabe o caminho da Rua Lima? Vire à direita na Av. Central e siga.\"",
    "\"O carro é cinza. A placa começa com J. Ele não vai esperar você.\""
};
static const int LETTER_WHEN[2] = {20, 65};

/* Casos: 1 etapa de ligacao + etapas no local (quando ha) */
static const CaseDef CASES[MAX_CASES] = {
    { "Rua Amora", 10, 8, {
        { "Dona Marta: 'Oi, a central está aí? Estou com medo.'\nVocê: 'Estou aqui, Dona Marta. Pode falar, o que está acontecendo?'\nDona Marta: 'Tem alguém forçando a fechadura do quarto. Meu filho está comigo e eu não consigo sair.'",
          "O que você diz a ela?", 16, 3,
          {"Eu peço que ela tranque o quarto e fique longe da porta", "Eu digo para ela pular pela janela do segundo andar", "Eu peço que ela mantenha a linha aberta e ligue para o 190"},
          {1, 0, 1}, 1 },
        { "A viatura parte da Av. Central. A Rua Amora tem uma só entrada, e a praça fica ao lado da casa.",
          "Qual caminho a viatura deve tomar?", 12, 2,
          {"Eu mando a viatura seguir pela Av. Central e parar na frente da casa", "Eu mando subir pela Praça Sul e entrar pela rua de trás", ""},
          {0, 1, 0}, 0 },
        { "Ela ouve o homem batendo na porta da cozinha e pergunta se pode abrir a janela.",
          "O que você responde?", 0, 2,
          {"Eu digo para ela ficar no quarto com o filho", "Eu digo para ela abrir a janela e gritar", ""},
          {1, 0, 0}, 0 },
        { "Ela diz que o homem parou de bater. Silêncio.",
          "Ela deve verificar a sala?", 14, 2,
          {"Eu peço que ela veja pela fresta da porta", "Eu peço que ela fique parada e espere a viatura", ""},
          {0, 1, 0}, 0 },
        { "A viatura avisa: está a duas quadras. Pelo mapa, a equipe pode entrar pelos fundos.",
          "Por onde a equipe entra?", 12, 2,
          {"Eu mando entrar pelos fundos, pela Praça Sul", "Eu mando entrar pela frente, pela Av. Central", ""},
          {1, 0, 0}, 1 },
        { "Dona Marta: 'Ouvi uma voz perguntando pelo meu filho!'",
          "Como você acalma a situação?", 0, 2,
          {"Eu peço que ela desligue e se esconda", "Eu pergunto o nome da voz e peço que ela fique na linha", ""},
          {0, 1, 0}, 0 },
        { "A equipe chega aos fundos. A fechadura cede pouco.",
          "Como a equipe age?", 10, 2,
          {"Eu mando recuar pela Praça Sul e avisar a central", "Eu mando entrar sem avisar ninguém", ""},
          {1, 0, 0}, 0 },
        { "Reviravolta: a voz era do vizinho, que tinha perdido a chave. O homem está sob a viatura.",
          "Como você encerra a ocorrência?", 0, 2,
          {"Eu mando prender o homem sem verificar", "Eu peço para a equipe confirmar a identidade antes de agir", ""},
          {0, 1, 0}, 0 } } },
    { "Av. Central", 45, 8, {
        { "Taxista: 'Oi, a central está aí? Estou na Av. Central.'\nVocê: 'Estou aqui. Me diga o que está acontecendo.'\nTaxista: 'Um homem me segue desde a Av. Central. Ele parou atrás de mim no semáforo.'",
          "Para onde você orienta o motorista?", 14, 3,
          {"Eu oriento parar no meio da rua e apagar os faróis", "Eu oriento seguir até o Mercado, onde há gente na rua", "Eu oriento virar na Rua Amora, que está deserta"},
          {0, 1, 0}, 1 },
        { "Ele chega ao Mercado. A Ponte Velha fica a uma quadra dali, e a Rua Lima é o caminho mais longo.",
          "O que você orienta agora?", 12, 2,
          {"Eu oriento entrar na loja aberta e pedir ajuda ao caixa", "Eu oriento seguir sozinho pela Ponte Velha, sem avisar a central", ""},
          {1, 0, 0}, 0 },
        { "O homem continua atrás do táxi, mas agora desvia para a Rua Lima.",
          "Você pede para o motorista seguir como?", 0, 2,
          {"Eu peço para entrar na Rua Lima e tirar o homem do caminho", "Eu peço para voltar pela Av. Central, sem entrar na Rua Lima", ""},
          {0, 1, 0}, 0 },
        { "A patrulha informa que está na Rua Lima, a duas quadras.",
          "Qual ponto de encontro você indica?", 14, 2,
          {"Eu indico na frente do Mercado, sob a luz", "Eu indico o estacionamento escuro da Estação", ""},
          {1, 0, 0}, 0 },
        { "O motorista ouve o homem gritando na calçada.",
          "Você orienta o motorista a descer?", 14, 2,
          {"Eu oriento descer para ver de perto", "Eu oriento ficar dentro do carro e trancar as portas", ""},
          {0, 1, 0}, 1 },
        { "A patrulha chega ao Mercado. O homem fugiu para a Rua Lima.",
          "Qual rota a patrulha deve seguir?", 12, 2,
          {"Eu mando descer a Rua Lima até a Av. Central", "Eu mando seguir pela Estação e contornar a Ponte Velha", ""},
          {1, 0, 0}, 0 },
        { "Reviravolta: o homem era um jornalista que seguia o táxi havia dias, por causa de uma reportagem.",
          "Como você trata a informação?", 0, 2,
          {"Eu envio a informação para a imprensa agora", "Eu confirmo com a patrulha antes de acusá-lo", ""},
          {0, 1, 0}, 0 },
        { "Ele deixa um bilhete no para-brisa do táxi, com o nome de quem o demitiu.",
          "O que você faz com o bilhete?", 10, 2,
          {"Eu peço que a central guarde o bilhete e investigue", "Eu digo para jogar fora e seguir viagem", ""},
          {1, 0, 0}, 0 } } },
    { "Rua Lima", 80, 8, {
        { "Garoto: 'Oi, você está na central? Estou com medo.'\nVocê: 'Estou aqui. Fique calmo e me diga onde você está.'\nGaroto: 'Acordei no porta-malas de um carro. Ouço duas vozes lá fora.'",
          "Qual é a primeira orientação?", 16, 3,
          {"Eu peço para ele gritar para chamar atenção", "Eu peço para ele bater devagar no fundo", "Eu peço para ele ficar quieto e sentir a trava"},
          {0, 1, 1}, 1 },
        { "O carro foi visto na Rua Lima, indo para a Av. Central. As duas ruas se encontram na esquina.",
          "Qual rota a viatura deve tomar?", 12, 2,
          {"Eu mando contornar pela Estação", "Eu mando descer a Rua Lima até a Av. Central", ""},
          {0, 1, 0}, 0 },
        { "Ele diz que o carro parou e alguém abriu o porta-malas por um segundo.",
          "Ele deve fazer o quê?", 0, 2,
          {"Eu peço para ele ficar encolhido e não fazer barulho", "Eu peço para ele chutar a tampa para chamar atenção", ""},
          {1, 0, 0}, 0 },
        { "A patrulha vê o carro entrar na Ponte Velha, uma pista estreita.",
          "Qual decisão final?", 12, 2,
          {"Eu mando entrar atrás do carro sem aguardar apoio", "Eu mando fechar a ponte pela Rua Lima e cercar o carro", ""},
          {0, 1, 0}, 0 },
        { "O garoto ouve uma das vozes dizer o nome dele.",
          "Você orienta o garoto como?", 14, 2,
          {"Eu digo para ele não responder e ficar imóvel", "Eu digo para ele responder e perguntar quem é", ""},
          {1, 0, 0}, 1 },
        { "Reviravolta: o garoto não estava sozinho. Há outra pessoa no porta-malas, desacordada.",
          "Você muda o pedido de ajuda?", 10, 2,
          {"Eu mantenho só a patrulha", "Eu peço ambulância junto com a patrulha", ""},
          {0, 1, 0}, 0 },
        { "A patrulha intercepta o carro na ponte. O motorista tenta fugir a pé.",
          "Como a patrulha age?", 0, 2,
          {"Eu mando cercar a saída da ponte e pedir reforço", "Eu mando perseguir sozinho", ""},
          {1, 0, 0}, 0 },
        { "A equipe abre o porta-malas. Há uma carta escrita à mão, com o nome da Rua Lima.",
          "O que você faz com a carta?", 0, 2,
          {"Eu mando deixar a carta com o motorista", "Eu peço que a equipe envie a carta para a central", ""},
          {0, 1, 0}, 0 } } },
    { "Mercado", 115, 8, {
        { "Caixa: 'Oi, a central está aí? Estou no mercado.'\nVocê: 'Estou aqui. O que está acontecendo no mercado?'\nCaixa: 'Tem fumaça na câmara fria e a porta de trás está trancada.'",
          "Qual é a orientação?", 14, 3,
          {"Eu oriento sair pela frente e chamar os bombeiros", "Eu oriento descer até a câmara para ver", "Eu oriento esperar sem sair do balcão"},
          {1, 0, 0}, 1 },
        { "Os bombeiros pedem a rota. A Praça Sul está bloqueada por obras.",
          "Qual rota os bombeiros devem seguir?", 12, 2,
          {"Eu indico a Rua Lima e a Av. Central", "Eu indico a Praça Sul, que é mais curta", ""},
          {1, 0, 0}, 0 },
        { "O caixa diz que o alarme da câmara tocou e parou de repente.",
          "O que ele faz?", 0, 2,
          {"Eu peço que ele abra a câmara para verificar", "Eu peço que ele não entre e afaste os clientes", ""},
          {0, 1, 0}, 0 },
        { "A fumaça aumenta e chega ao corredor de congelados.",
          "Você manda evacuar?", 12, 2,
          {"Eu mando evacuar pela frente, com cuidado", "Eu digo para deixar as pessoas onde estão", ""},
          {1, 0, 0}, 0 },
        { "Um cliente diz que há uma criança no depósito.",
          "Como você orienta?", 14, 2,
          {"Eu digo para ele entrar sozinho para procurar", "Eu peço que avise os bombeiros e peça que entrem pelos fundos", ""},
          {0, 1, 0}, 1 },
        { "Os bombeiros avisam que os fundos estão trancados por fora.",
          "Você orienta como?", 10, 2,
          {"Eu peço a chave ao gerente, que está no estoque", "Eu mando arrombar sem esperar", ""},
          {1, 0, 0}, 0 },
        { "Reviravolta: o gerente é quem trancou a porta, para roubar o estoque.",
          "Como lidar com ele?", 0, 2,
          {"Eu vou até ele sozinho", "Eu mantenho a polícia na linha e não confronto ele", ""},
          {0, 1, 0}, 0 },
        { "A criança é encontrada perto da câmara, com tosse, mas viva.",
          "Qual é a orientação final?", 0, 2,
          {"Eu mando levar a criança para a ambulância, longe da fumaça", "Eu digo para deixar a criança no depósito", ""},
          {1, 0, 0}, 0 } } },
    { "Hospital", 150, 8, {
        { "Enfermeira: 'Oi, a central está aí? Estou no hospital.'\nVocê: 'Estou aqui. O que está acontecendo?'\nEnfermeira: 'Um paciente sumiu do quarto e alguém anda pelo corredor do andar 2.'",
          "O que você diz?", 14, 2,
          {"Eu digo para chamar a segurança pelo ramal 22 e ficar na linha", "Eu digo para ir sozinha procurar", ""},
          {1, 0, 0}, 1 },
        { "A segurança pede a planta do andar. Há uma escada de serviço perto do quarto.",
          "Por onde a segurança sobe?", 12, 2,
          {"Eu mando subir pelo elevador, que é mais rápido", "Eu mando subir pela escada de serviço, sem usar o elevador", ""},
          {0, 1, 0}, 0 },
        { "A enfermeira ouve passos na escada.",
          "Ela fica onde?", 0, 2,
          {"Eu peço que ela fique no posto, trancada com os pacientes", "Eu peço que ela fique no corredor, perto da porta", ""},
          {1, 0, 0}, 0 },
        { "A segurança encontra o paciente de pijama, no subsolo, perto da lavanderia.",
          "Como ele deve ser trazido?", 12, 2,
          {"Eu peço para ele seguir sozinho", "Eu peço para ele ficar parado e esperar a equipe", ""},
          {0, 1, 0}, 0 },
        { "O paciente diz que alguém o mandou sair.",
          "Você pergunta quem?", 14, 2,
          {"Eu peço o nome e checo com a enfermaria", "Eu digo que não importa agora", ""},
          {1, 0, 0}, 1 },
        { "A segurança vê um vulto na lavanderia.",
          "Como a equipe age?", 10, 2,
          {"Eu mando entrar para ver de perto", "Eu mando recuar até a escada e chamar reforço", ""},
          {0, 1, 0}, 0 },
        { "Reviravolta: o vulto é um funcionário que voltou para buscar um celular esquecido.",
          "Como encerrar?", 0, 2,
          {"Eu peço para confirmar a identidade antes de qualquer ação", "Eu mando tirar o funcionário do prédio à força", ""},
          {1, 0, 0}, 0 },
        { "O paciente está seguro. Ele pede para ligar para a filha.",
          "Você autoriza?", 0, 2,
          {"Eu digo que não, a ligação pode atrasar o atendimento", "Eu autorizo, depois que a enfermagem confirmar", ""},
          {0, 1, 0}, 0 } } },
    { "Ponte Velha", 185, 8, {
        { "Motorista: 'Oi, a central está aí? Estou perto da ponte velha.'\nVocê: 'Estou aqui. Onde exatamente você está?'\nMotorista: 'A água subiu até a janela. Estou preso no carro.'",
          "Para onde você manda o resgate?", 14, 3,
          {"Eu mando direto pela ponte, que parece mais curta", "Eu mando pela Rua das Flores, do outro lado da praça", "Eu mando pela Rua Lima, subindo até a Av. Central"},
          {0, 0, 1}, 1 },
        { "A equipe chega à Av. Central. Um caminhão tombado bloqueia a esquina.",
          "Qual desvio a equipe deve tomar?", 12, 2,
          {"Eu mando descer até o Mercado e entrar pelo lado de dentro", "Eu mando atravessar a praça pela frente do caminhão", ""},
          {1, 0, 0}, 0 },
        { "O motorista diz que o carro está afundando pela traseira.",
          "O que ele faz?", 0, 2,
          {"Eu peço que ele espere a água parar", "Eu peço que ele desafivele o cinto e abra a janela", ""},
          {0, 1, 0}, 0 },
        { "A equipe avista o carro, já com a água na altura da porta.",
          "Quem entra primeiro?", 12, 2,
          {"Eu mando um bombeiro com corda entrar pela janela", "Eu mando o resgate entrar direto pela porta", ""},
          {1, 0, 0}, 0 },
        { "Ele pede para a equipe levar o cachorro dele.",
          "O que você diz?", 14, 2,
          {"Eu digo para levar o cachorro também", "Eu digo que a prioridade é o motorista", ""},
          {0, 1, 0}, 1 },
        { "A corda é presa, e o carro se move alguns centímetros.",
          "A equipe puxa agora?", 10, 2,
          {"Eu digo para não puxar e esperar a correnteza diminuir", "Eu digo para puxar já", ""},
          {1, 0, 0}, 0 },
        { "Reviravolta: a ponte está cedendo. Há uma segunda pessoa presa no banco de trás.",
          "O que você orienta?", 0, 2,
          {"Eu mando ignorar a segunda pessoa", "Eu peço para avisar a equipe e puxar as duas pessoas com cuidado", ""},
          {0, 1, 0}, 0 },
        { "O motorista e a outra pessoa saem vivos. A equipe pede que aguardem o socorro.",
          "Você encerra com qual orientação?", 0, 2,
          {"Eu peço que mantenham a calma e aguardem o socorro sentados", "Eu digo para sair do carro e atravessar a ponte", ""},
          {1, 0, 0}, 0 } } },
    { "Rua das Flores", 220, 8, {
        { "Idoso: 'Oi, a central está aí? Estou com dificuldade.'\nVocê: 'Estou aqui. O senhor está seguro? Me diga o que houve.'\nIdoso: 'Caí na escada e não consigo levantar. Sinto cheiro forte de gás vindo do porão.'",
          "Qual é a primeira ordem?", 14, 3,
          {"Eu mando sair de casa, ficar na rua e não acender nada", "Eu mando acender a lanterna para enxergar o porão", "Eu mando voltar ao porão para fechar o registro"},
          {1, 0, 0}, 1 },
        { "Os bombeiros pedem a rota. A Praça Sul está bloqueada por obras.",
          "Qual rota você passa?", 12, 2,
          {"Eu passo pela Praça Sul, que é o caminho habitual", "Eu passo pela Rua das Flores até o Hospital, sem passar pela Praça Sul", ""},
          {0, 1, 0}, 0 },
        { "O idoso diz que ouviu um barulho no porão.",
          "Você orienta?", 0, 2,
          {"Eu oriento a se afastar da escada e não tocar em interruptores", "Eu oriento a descer para verificar", ""},
          {1, 0, 0}, 0 },
        { "Os bombeiros chegam à esquina da rua.",
          "Quem entra primeiro?", 12, 2,
          {"Eu mando a equipe entrar pela janela dos fundos", "Eu mando a equipe com detector de gás entrar pela porta da frente", ""},
          {0, 1, 0}, 0 },
        { "O idoso pergunta se pode pegar os remédios.",
          "Você responde?", 14, 2,
          {"Eu digo que não, para esperar a equipe", "Eu digo que sim, rápido e sem acender luz", ""},
          {1, 0, 0}, 1 },
        { "Há uma fagulha no porão, e a equipe recua.",
          "Como reorganizar?", 10, 2,
          {"Eu peço que esperem sem cortar nada", "Eu mando afastar todos da casa e cortar o fornecimento na rua", ""},
          {0, 1, 0}, 0 },
        { "Reviravolta: o gás vem de uma tubulação do vizinho, não de casa.",
          "Qual é o novo alvo?", 0, 2,
          {"Eu aviso a empresa de gás e os vizinhos", "Eu ignoro, já que a casa dele parece segura", ""},
          {1, 0, 0}, 0 },
        { "O idoso está fora de casa, com a equipe. A rua pode ser liberada.",
          "Você libera a rua?", 0, 2,
          {"Eu digo que não, que aguardem outro dia", "Eu libero, depois da confirmação do detector", ""},
          {0, 1, 0}, 0 } } },
    { "Estação", 255, 8, {
        { "Rapaz: 'Oi, a central está aí? Estou na estação.'\nVocê: 'Estou aqui. Você está seguro? Me conta o que aconteceu.'\nRapaz: 'Perdi o trem e um homem me ofereceu carona no estacionamento.'",
          "Qual é a orientação?", 14, 2,
          {"Eu oriento aceitar a carona para não ficar sozinho", "Eu oriento ir ao guichê e pedir ajuda", ""},
          {0, 1, 0}, 1 },
        { "O guichê está fechado. O homem ainda está no estacionamento.",
          "Para onde o rapaz vai?", 12, 2,
          {"Eu mando ir para a sala de embarque, onde há câmeras", "Eu mando ir para a rua escura, até o ponto de ônibus", ""},
          {1, 0, 0}, 0 },
        { "O homem se aproxima e pergunta o nome dele.",
          "O que ele diz?", 0, 2,
          {"Eu digo para ele dar um nome falso e sair", "Eu digo para ele dizer que a polícia já está a caminho", ""},
          {0, 1, 0}, 0 },
        { "A segurança da estação chega. O homem deixa o local.",
          "Como identificar o homem?", 12, 2,
          {"Eu peço que a câmera mostre a placa do carro", "Eu deixo para depois", ""},
          {1, 0, 0}, 0 },
        { "O rapaz pede para ir até o carro, para pegar o celular.",
          "Você deixa?", 14, 2,
          {"Eu digo que sim, rápido", "Eu digo que não, peça para a segurança buscar", ""},
          {0, 1, 0}, 1 },
        { "A placa do carro é anotada: começa com J.",
          "Qual a próxima ação?", 10, 2,
          {"Eu mando a patrulha pela Rua Lima", "Eu mando a patrulha pela Praça Sul", ""},
          {1, 0, 0}, 0 },
        { "Reviravolta: o homem era um motorista de aplicativo, enganado por outro passageiro.",
          "Como agir?", 0, 2,
          {"Eu acuso o motorista na frente do rapaz", "Eu checo o aplicativo antes de acusar", ""},
          {0, 1, 0}, 0 },
        { "O rapaz vai embora de táxi, com o número da central anotado.",
          "Você encerra com qual orientação?", 0, 2,
          {"Eu digo para ligar sempre que sentir medo", "Eu digo para voltar sozinho a pé", ""},
          {1, 0, 0}, 0 } } },
    { "Praça Sul", 290, 8, {
        { "Criança: 'Oi, a central está aí? Estou na praça.'\nVocê: 'Estou aqui. Você está sozinha? Onde está o adulto?'\nCriança: 'Estou sozinha na praça. O homem da bicicleta foi embora pela Rua Amora.'",
          "Qual é a primeira orientação?", 14, 3,
          {"Eu peço para seguir o homem pela Rua Amora", "Eu peço para ficar parada onde está", "Eu peço que vá até a Rua das Flores e fique perto de um adulto"},
          {0, 0, 1}, 1 },
        { "Ela foi para a Rua das Flores. A rota mais livre passa pela Rua Amora.",
          "Qual rota a patrulha usa?", 12, 2,
          {"Eu mando seguir pela Rua Amora, para cercar o homem", "Eu mando seguir pela Praça Sul até a Rua das Flores, sem passar pela Rua Amora", ""},
          {0, 1, 0}, 0 },
        { "Ela diz que um senhor de camisa azul está sentado no banco.",
          "Você orienta?", 0, 2,
          {"Eu digo para ela ficar onde há pessoas", "Eu digo para ela ir até o senhor", ""},
          {1, 0, 0}, 0 },
        { "O senhor diz que é avô e perdeu o neto de vista.",
          "Como confirmar?", 12, 2,
          {"Eu peço que a criança confie nele", "Eu peço que ele diga o nome da criança", ""},
          {0, 1, 0}, 0 },
        { "A criança diz que o neto tem camisa vermelha.",
          "Você pede para ela esperar?", 14, 2,
          {"Eu peço que ela espere na frente da farmácia", "Eu digo que ela deve ir logo com ele", ""},
          {1, 0, 0}, 1 },
        { "A patrulha chega à Rua das Flores.",
          "Qual é a ordem?", 10, 2,
          {"Eu mando levar só a criança", "Eu mando verificar os dois antes de sair", ""},
          {0, 1, 0}, 0 },
        { "Reviravolta: o senhor não é o avô. A camisa azul era de outra pessoa, que roubou uma bicicleta.",
          "Como reagir?", 0, 2,
          {"Eu peço que a criança saia dali e fique com um adulto", "Eu deixo a criança com o senhor", ""},
          {1, 0, 0}, 0 },
        { "A criança está segura com a patrulha. O ladrão foi detido.",
          "Você fecha a ligação com qual orientação?", 0, 2,
          {"Eu digo para deixar a criança sozinha na praça", "Eu peço que a família leve a criança para casa", ""},
          {0, 1, 0}, 0 } } },
    { "Rua Amora", 340, 8, {
        { "Voz: 'Oi... você está aí?'\nVocê: 'Estou. Quem está falando?'\nVoz: 'Você ainda atende do mesmo jeito. Demorando para decidir.'",
          "O que você responde?", 12, 2,
          {"Eu desligo", "Eu pergunto quem está falando e mantenho a linha", ""},
          {0, 1, 0}, 1 },
        { "A voz diz que há uma mulher trancada numa casa na Rua Amora.",
          "Qual é a primeira ordem?", 12, 2,
          {"Eu mando a patrulha para a Rua Amora agora", "Eu peço para a voz dar o endereço exato", ""},
          {1, 0, 0}, 0 },
        { "A voz dá um número, mas não diz a rua.",
          "Você pergunta?", 0, 2,
          {"Eu aceito e sigo o número", "Eu pergunto a rua e a cor da casa", ""},
          {0, 1, 0}, 0 },
        { "O mapa mostra duas ruas amoras: uma junto à praça, outra perto do hospital.",
          "Qual você manda?", 12, 2,
          {"Eu mando para as duas ao mesmo tempo", "Eu mando só para a da praça", ""},
          {1, 0, 0}, 0 },
        { "A patrulha ouve um grito na casa da praça.",
          "Como entram?", 14, 2,
          {"Eu mando entrar pela frente, batendo forte", "Eu mando entrar pela porta dos fundos, em silêncio", ""},
          {0, 1, 0}, 1 },
        { "Dentro há uma mulher amarrada, e um recado escrito: 'Você demorou'.",
          "O que você orienta?", 10, 2,
          {"Eu peço para a equipe soltar a mulher e chamar ambulância", "Eu peço que levem o recado", ""},
          {1, 0, 0}, 0 },
        { "Reviravolta: a voz pertence a Vitor Lacerda, ex-atendente demitido. Ele deixou o recado de propósito.",
          "Como encerrar a ligação?", 0, 2,
          {"Eu desligo sem dizer nada", "Eu mantenho a linha e peço que ele diga onde está", ""},
          {0, 1, 0}, 0 },
        { "Ele pede para você dizer seu nome. Silêncio, e depois a linha cai.",
          "Você registra a ocorrência?", 0, 2,
          {"Eu registro tudo e aviso a polícia", "Eu deixo o caso para lá", ""},
          {1, 0, 0}, 0 } } },
    { "Escola", 0, 8, {
        { "Professora Helena: 'Oi, a central está aí? Estou no ginásio da escola.'\nVocê: 'Estou aqui, professora. A senhora está segura?'\nProfessora Helena: 'Estou com vinte alunos. Ouvi passos no corredor do segundo andar e uma porta bateu sozinha.'",
          "O que você manda ela fazer?", 14, 3,
          {"Eu mando trancar a porta do ginásio e manter as crianças sentadas no chão", "Eu mando ir até o corredor para ver quem é", "Eu mando acender todas as luzes do segundo andar"},
          {1, 0, 0}, 1 },
        { "Ela trancou a porta. Alguém bate do lado de fora e chama um aluno pelo nome: 'Caio, abre pro seu pai'.",
          "Você pede o quê?", 12, 2,
          {"Eu peço que ela não abra e confirme o nome completo da mãe do Caio", "Eu peço que ela abra, porque pode ser mesmo o pai", ""},
          {1, 0, 0}, 1 },
        { "Helena diz que a voz sabe o horário da aula de educação física. Só quem trabalha na escola sabe.",
          "Você desconfia de quem?", 0, 2,
          {"Eu desconfio de alguém da própria escola, que tem as chaves", "Eu desconfio de um pai nervoso que veio buscar o filho", ""},
          {1, 0, 0}, 0 },
        { "A mãe de Caio está no trabalho, do outro lado da cidade. Ela não tem como ter vindo.",
          "Qual é a ordem agora?", 10, 2,
          {"Eu mando chamar a viatura para a entrada principal e peço que ninguém saia", "Eu espero a voz ir embora sozinha", ""},
          {1, 0, 0}, 0 },
        { "Helena fala com a equipe pela linha: a porta da sala de informática estava fechada, agora está aberta, e a cadeira ainda gira.",
          "Como a equipe entra no segundo andar?", 12, 2,
          {"Eu mando a equipe subir em grupo, pela escada principal, com a professora na linha", "Eu mando um agente sozinho pela escada de serviço, para não chamar atenção", ""},
          {1, 0, 0}, 1 },
        { "A equipe não encontra ninguém. Na cadeira há um celular com a foto de Caio e a frase 'Ele não voltou sozinho'.",
          "Você orienta a equipe a fazer o quê com o celular?", 0, 2,
          {"Eu mando guardar como prova e checar quem tem acesso ao ginásio", "Eu mando ligar para o número salvo e atender no lugar do dono", ""},
          {1, 0, 0}, 0 },
        { "A equipe descobre que a porta do ginásio tinha uma cópia da chave com o zelador, que sumiu há uma semana.",
          "Como você encerra a ocorrência?", 0, 2,
          {"Eu peço que Helena leve as crianças até a viatura e fique com elas", "Eu peço que ela volte à sala para pegar a mochila", ""},
          {1, 0, 0}, 0 },
        { "Caio chega com a mãe, que estava presa no trânsito. Ele diz que um homem o chamou pelo nome na saída.",
          "Qual é a última orientação?", 0, 2,
          {"Eu digo para levar Caio para casa com a mãe e acompanhar a família", "Eu digo para deixar Caio na escola até a manhã seguinte", ""},
          {1, 0, 0}, 0 } } },
    { "Posto de Gasolina", 0, 8, {
        { "Frentista Rosa: 'Oi, a central está aí? Estou no posto de gasolina.'\nVocê: 'Estou aqui, Rosa. Me diga o que aconteceu.'\nFrentista Rosa: 'Um carro bateu na bomba número três. O motorista está preso nas ferragens e o cheiro de gasolina está forte.'",
          "Qual é a primeira ordem?", 14, 3,
          {"Eu mando desligar todas as bombas e afastar as pessoas cinquenta metros", "Eu mando tirar o motorista de dentro na hora, sem desligar nada", "Eu peço que alguém abra a loja e acenda as luzes"},
          {1, 0, 0}, 1 },
        { "Ela desligou as bombas. Um homem de jaqueta cinza saiu correndo do carro, sem ajudar o motorista.",
          "Você manda a patrulha atrás dele?", 12, 2,
          {"Eu mando a patrulha atrás dele e peço a placa do carro para a central", "Eu digo que não, ele pode voltar para ajudar", ""},
          {1, 0, 0}, 0 },
        { "Rosa diz que o motorista está consciente e pede ajuda para respirar. As ferragens prendem a perna dele.",
          "Como os bombeiros devem agir?", 12, 2,
          {"Eu mando cortar as ferragens com cuidado, sem faísca, e manter o motorista acordado", "Eu mando puxar a perna dele até soltar", ""},
          {1, 0, 0}, 1 },
        { "O motorista diz que o carro foi alugado ontem e que alguém o seguia desde a Ponte Velha.",
          "O que você pede à central?", 0, 2,
          {"Eu peço que verifiquem quem circulou pela Ponte Velha nas últimas horas", "Eu peço que anotem o relato e esperem o motorista se recuperar", ""},
          {1, 0, 0}, 0 },
        { "Na loja há um vidro quebrado no fundo, e o caixa diz que alguém pegou o telefone fixo.",
          "Você orienta Rosa a fazer o quê?", 10, 2,
          {"Eu digo para sair da loja pela frente e esperar a patrulha", "Eu digo para ficar na loja para proteger o caixa", ""},
          {1, 0, 0}, 1 },
        { "A patrulha encontra o homem da jaqueta cinza escondido atrás do depósito de óleo.",
          "Como a patrulha age?", 0, 2,
          {"Eu mando prender o homem e revistar o carro com a equipe presente", "Eu deixo o homem ir embora, já que ele não feriu ninguém", ""},
          {1, 0, 0}, 0 },
        { "Ele tinha um rádio igual ao da central e a frequência de um atendimento de ontem na Estação.",
          "Qual é a orientação sobre o rádio?", 0, 2,
          {"Eu peço que recolham o rádio como prova e avisem a central", "Eu devolvo o rádio ao homem", ""},
          {1, 0, 0}, 0 },
        { "O motorista é levado à ambulância. Rosa pergunta se ainda pode abrir a loja amanhã cedo.",
          "Você responde a ela com o quê?", 0, 2,
          {"Eu digo que sim, depois que a polícia liberar o local e o combustível for verificado", "Eu digo que sim, pode abrir agora mesmo", ""},
          {1, 0, 0}, 0 } } },
    { "Igreja", 0, 8, {
        { "Padre Luiz: 'Oi, a central está aí? Estou na igreja.'\nVocê: 'Estou aqui, padre. O senhor está seguro?'\nPadre Luiz: 'A porta lateral foi arrombada. Tem uma senhora sentada no banco da frente, e ela não responde.'",
          "O que você orienta?", 14, 3,
          {"Eu digo para não entrar sozinho e sair pela porta da frente para esperar", "Eu digo para entrar e tirá-la dali", "Eu digo para tocar o sino para acordar a senhora"},
          {1, 0, 0}, 1 },
        { "Ele saiu pela frente. Diz que a senhora é de família, e que uma voz pediu o sino ser tocado às três da manhã.",
          "Você pergunta o quê?", 12, 2,
          {"Eu pergunto quem pediu o sino e de onde vinha a voz", "Eu pergunto se a senhora tem remédio para tomar", ""},
          {1, 0, 0}, 0 },
        { "Luiz diz que a voz veio do campanário, onde só ele tem a chave.",
          "Quem mais pode ter a chave?", 0, 2,
          {"Eu penso em quem trabalhou na reforma do telhado, no ano passado", "Eu penso só no padre anterior, que faleceu", ""},
          {1, 0, 0}, 0 },
        { "A equipe deve subir?", "Você decide.", 12, 2,
          {"Eu mando subir com cuidado e em dupla, pela escada do campanário", "Eu mando esperar lá embaixo, porque pode ser armadilha", ""},
          {1, 0, 0}, 1 },
        { "Lá em cima há um bilhete preso na corda: 'Vinte e sete minutos. Você ainda demora.'",
          "Qual é o próximo passo?", 10, 2,
          {"Eu mando verificar a senhora, que está viva e sedada, e chamar a ambulância", "Eu peço para descer o bilhete e não tocar em mais nada", ""},
          {1, 0, 0}, 1 },
        { "A senhora acorda e diz o nome do filho, que está preso há três anos por um caso antigo.",
          "Você pede o quê à equipe?", 0, 2,
          {"Eu peço que levem a senhora ao hospital e avisem a família", "Eu peço que a deixem na igreja até a missa de amanhã", ""},
          {1, 0, 0}, 0 },
        { "Reviravolta: o filho é Vitor Lacerda, o Remetente. Ele escolheu a igreja porque ela tem uma só saída.",
          "Como encerrar a ligação?", 0, 2,
          {"Eu digo ao padre para manter as portas trancadas e ficar com a senhora", "Eu mando o padre sair para uma casa vizinha", ""},
          {1, 0, 0}, 0 },
        { "Luiz diz que a voz pediu que ele esperasse você atender. Ele pergunta se a ligação pode ficar aberta.",
          "Você responde o quê?", 0, 2,
          {"Eu digo que sim, fique na linha até a viatura chegar", "Eu digo que não, desligue e faça a oração", ""},
          {1, 0, 0}, 0 } } },
};

/* Texto da tela "Como" (ao lado do post-it da parede). */
static const char *COMO_TEXT =
    "Você é o único operador da central de Serra Alta, das 22h às 6h. "
    "Quem liga pelo rádio está em perigo: ouça, pergunte e oriente. "
    "Escolha as opções com as setas e confirme com E; a resposta tem tempo, e a demora custa vidas. "
    "Use o M para ver o mapa das ruas. O interruptor, em cima do rádio, apaga e acende a luz da cabine. "
    "Nada sai da cabine: a sua ajuda é só pelo rádio. E ou Esc fecha esta tela.";

/* Pensamentos do locutor: aparecem na faixa inferior quando nenhuma ligacao esta na linha. */
#define N_THOUGHTS 14
static const char *THOUGHTS[N_THOUGHTS] = {
    "A cabine cheira a café frio e a fio queimado. Sempre cheirou assim.",
    "O rádio chia quando o vento passa pelas antenas do morro.",
    "Ninguém pensa na central de madrugada, até precisar dela.",
    "Toda ligação começa igual: alguém respira fundo antes de falar.",
    "Lá fora a rua parece vazia. Vazia nunca quer dizer segura.",
    "Se eu tremer a voz, a pessoa do outro lado também treme.",
    "O relógio da parede atrasa. Ou talvez seja eu que estou adiantado.",
    "Silêncio no rádio é pior que grito. Grito, pelo menos, tem direção.",
    "Preciso beber um pouco de água. A próxima ligação pode demorar.",
    "Às vezes penso em quantos minutos custaram mais do que uma vida.",
    "Não é hora de pensar no passado. É hora de ouvir com atenção.",
    "Serra Alta dorme cedo. Quem liga de madrugada não dorme.",
    "Se eu desligar agora, quem atende a próxima?",
    "A voz do outro lado precisa de uma coisa só: alguém que fique na linha."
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
/* Em que vista cada item aparece (VIEW_FRENTE, VIEW_ESQ, VIEW_DIR). */
static const int ITEM_VIEW[OB_COUNT] = {0, 0, 0, 0, 0, 0, 0,
                                        1, 1, 1, 1,  2, 2, 2, 2,  3, 3, 3, 3};
/* Texto ao olhar cada item novo das vistas laterais. */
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
    if (G.scene != SC_CABIN && G.scene != SC_RADIO) return;   /* LB/RB viram a cabeca na cabine e no radio */
    /* anel de vistas em ordem de giro para a direita (RB): frente, direita, tras, esquerda */
    static const int ANEL[4] = {VIEW_FRENTE, VIEW_DIR, VIEW_TRAS, VIEW_ESQ};
    int pos = 0;
    for (int k = 0; k < 4; k++) if (ANEL[k] == G.view) pos = k;
    int nv = ANEL[(pos + (dir > 0 ? 1 : 3)) % 4];
    G.view = nv;
    G.target = -1;                        /* o foco volta a ser escolhido na nova vista */
    char msg[64];
    snprintf(msg, sizeof msg, "Vista: %s", VIEW_NAME[nv]);
    say(msg, 1.5f);
}

bool game_obj_visible(int i)
{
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
    if (G.target < 0 || !game_obj_visible(G.target)) return -1;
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
    CaseRt *c = &G.cases[ci];
    const Stage *s = &c->def->st[c->si];
    c->state = c->si == 0 ? CS_RINGING : CS_ACTIVE;
    G.scene = SC_RADIO;
    if (c->si == 0) game_sfx(SFX_ESTATICA);     /* o radio chia ao atender */
    G.dlg_case = ci;
    G.dlg_phase = 0;
    G.typed = 0;
    G.fala_i = 0;
    G.sel = 0;
    G.timer = s->secs;
    G.timer_on = s->secs > 0;   /* escolhas rapidas tem tempo; as outras nao */
    G.timer_sec = -1;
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

static void after_result(void)
{
    int ci = G.dlg_case;
    CaseRt *c = &G.cases[ci];
    if (c->state == CS_DONE) {            /* primeira etapa errada ou sem tempo: a ligacao acaba sem ajuda */
        G.scene = SC_CABIN;
        G.dlg_case = -1;
        say("A ligação caiu. A pessoa não foi ajudada a tempo.", 3);
        return;
    }
    c->si++;
    if (c->si >= c->def->nstages) {
        c->state = CS_DONE;
        G.solved++;
        salvar_progresso();
        G.scene = SC_CABIN;
        G.dlg_case = -1;
        game_sfx(SFX_VINHETA);
        say("Pessoa segura.", 3);
        return;
    }
    start_stage(ci);
}

static void answer(int i)
{
    CaseRt *c = &G.cases[G.dlg_case];
    const Stage *s = &c->def->st[c->si];
    int ok = s->good[i];
    game_sfx(ok ? SFX_ACERTO : SFX_ERRO);
    if (!ok) { c->fails++; if (s->critical) hurt(); }
    if (c->si == 0) {
        if (ok) snprintf(G.result, sizeof G.result, "Boa escolha. Vá até %s pelo mapa.", c->def->at);
        else { c->state = CS_DONE; snprintf(G.result, sizeof G.result, "Escolha errada. Você perdeu uma vida. A pessoa não foi ajudada a tempo."); }
    } else if (ok) {
        snprintf(G.result, sizeof G.result, "Boa escolha.");
    } else if (s->critical) {
        snprintf(G.result, sizeof G.result, "Escolha errada. Você perdeu uma vida.");
    } else {
        snprintf(G.result, sizeof G.result, "Escolha ruim. Não custou vida, mas a situação ficou mais difícil.");
    }
    G.dlg_phase = 2;
}

static void timeout_answer(void)
{
    CaseRt *c = &G.cases[G.dlg_case];
    c->fails++;
    game_sfx(SFX_ERRO);
    if (c->si == 0 || c->def->st[c->si].critical) hurt();
    snprintf(G.result, sizeof G.result, "O tempo acabou e ninguém respondeu.%s",
             (c->si == 0 || c->def->st[c->si].critical) ? " Você perdeu uma vida." : " A situação piorou.");
    if (c->si == 0) { c->state = CS_DONE; }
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
        int n = s->nopts;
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
            salvar_progresso();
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

/* Progresso salvo (navegador): "v1 <resolvidos> <minuto> <13 digitos: 1 = caso resolvido>". */
static void (*save_fn)(const char *);
static const char *(*load_fn)(void);
void game_set_save_fn(void (*f)(const char *)) { save_fn = f; }
void game_set_load_fn(const char *(*f)(void)) { load_fn = f; }

static void salvar_progresso(void)
{
    if (!save_fn) return;
    char buf[96];
    int p = snprintf(buf, sizeof buf, "v1 %d %d ", G.solved, (int)G.min);
    for (int i = 0; i < MAX_CASES && p < (int)sizeof buf - 1; i++)
        buf[p++] = G.cases[i].state == CS_DONE ? '1' : '0';
    buf[p] = 0;
    save_fn(buf);
}

static void restaurar_progresso(const char *s)
{
    int solved = 0, min = 0;
    char marcas[MAX_CASES + 1] = {0};
    if (!s || sscanf(s, "v1 %d %d %13s", &solved, &min, marcas) != 3) return;
    for (int i = 0; i < MAX_CASES && marcas[i]; i++)
        if (marcas[i] == '1') G.cases[i].state = CS_DONE;
    G.solved = solved;
    G.min = (float)min;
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
        if (load_fn) restaurar_progresso(load_fn());   /* retoma o progresso salvo, se houver */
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
    say("Turno das 22h. Você está sozinho na central de Serra Alta. Aguarde a primeira ligação.", 5);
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
    if (G.min >= 30 * 60) {
        G.over = true; G.scene = SC_OVER;
        game_sfx(SFX_VINHETA); game_sfx(SFX_SINO);
        snprintf(G.over_title, sizeof G.over_title, "AMANHECEU");
        snprintf(G.over_sub, sizeof G.over_sub, "Salvas: %d de %d. Enter para jogar de novo.", G.solved, MAX_CASES);
        return;
    }
    /* ligacoes: a proxima entra 20 s depois que a anterior termina */
    int pend = game_pending_case();
    if (G.prev_pend >= 0 && pend < 0) G.gap_t = 20.0f;
    G.prev_pend = pend;
    if (pend < 0 && G.gap_t > 0.0f) {
        G.gap_t -= dt;
    } else if (pend < 0) {
        for (int i = 0; i < MAX_CASES; i++) {
            CaseRt *c = &G.cases[i];
            if (c->state != CS_WAIT) continue;
            c->state = CS_RINGING;
            G.ring_t = 0.0f;                       /* toca ja, e depois a cada 3,5 s */
            char aviso[160];
            snprintf(aviso, sizeof aviso, "Central: chamada de %s. Aperte E no rádio.", c->def->at);
            say(aviso, 4);
            break;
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
    if (G.scene == SC_CABIN) G.min += dt * 0.25f;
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
        for (int i = 0; i < s->nopts; i++) {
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
    if (strncmp(preset, "vista_", 6) == 0) {         /* vista_esq, vista_dir_escuro, vista_tras... */
        const char *v = preset + 6;
        G.view = strncmp(v, "esq", 3) == 0 ? VIEW_ESQ : strncmp(v, "dir", 3) == 0 ? VIEW_DIR : VIEW_TRAS;
        G.luz_apagada = strstr(v, "_escuro") != NULL;
        return;
    }
    if (strcmp(preset, "radio") == 0) {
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

void game_opt_label(const Stage *s, int i, char *buf, size_t n)
{
    snprintf(buf, n, "%d  %s", i + 1, s->opt[i]);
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
    for (int j = 0; j < s->nopts; j++) {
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
    if (G.th_show <= 0.0f || G.scene != SC_CABIN || game_pending_case() >= 0) return NULL;
    return THOUGHTS[G.th_idx];
}
