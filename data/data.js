// Dados do jogo: cidade, casos, cartas e bloqueios. Tudo em português do Brasil.
const NODES=[
{n:'Rua Amora',c:0,r:0},{n:'Av. Central',c:1,r:0},{n:'Rua Lima',c:2,r:0},
{n:'Praça Sul',c:0,r:1},{n:'Mercado',c:1,r:1},{n:'Ponte Velha',c:2,r:1},
{n:'Rua das Flores',c:0,r:2},{n:'Hospital',c:1,r:2},{n:'Estação',c:2,r:2},
{n:'Cabine',c:1,r:3,cabin:true}];

// opts: [texto, 1 = boa escolha | 0 = ruim]. A etapa 0 é a ligação; as demais acontecem no local.
const CASES=[
{at:'Rua Amora',when:10,clue:'Dona Marta: alguém forçou a fechadura dos fundos.',stages:[
 {text:'Dona Marta: "Tem alguém forçando a fechadura do quarto. Meu filho está comigo e eu não consigo sair."',q:'O que você diz a ela?',secs:16,opts:[['Trancar o quarto e ficar longe da porta',1],['Pular pela janela do segundo andar',0],['Ligar 190 e manter a linha aberta',1]]},
 {text:'Você chega à Rua Amora. A fechadura da porta dos fundos é velha. Você guia pelo rádio.',q:'Primeiro passo na fechadura?',secs:12,opts:[['Encaixar a chave e girar devagar',1],['Forçar com a mão toda',0],['Bater na porta para assustar',0]]},
 {text:'Um pino está duro. Ela sente a resistência.',q:'Como você orienta?',secs:10,opts:[['Pressão leve e gire aos poucos',1],['Puxe a chave para trás',0]]}]},
{at:'Rua Lima',when:40,clue:'Garoto no porta-malas: duas vozes lá fora e uma trava lateral.',stages:[
 {text:'Garoto ao telefone: "Acordei no porta-malas de um carro. Ouço duas vozes lá fora."',q:'Qual é a primeira orientação?',secs:16,opts:[['Peça para ele ficar quieto e sentir a trava',1],['Peça para gritar para chamar atenção',0],['Peça para bater devagar no fundo',1]]},
 {text:'Você chega à Rua Lima. O painel traseiro é preso por parafusos e uma trava lateral.',q:'Qual parafuso soltar primeiro?',secs:12,opts:[['O de cima, do lado direito',1],['O de baixo, sem olhar',0]]},
 {text:'Ele avisa: o primeiro parafuso cedeu, mas a trava lateral ainda segura.',q:'Pedido final?',secs:10,opts:[['Puxe a trava lateral devagar para fora',1],['Empurre o painel com o ombro',0]]}]},
{at:'Praça Sul',when:70,clue:'Garota: um homem seguiu os passos dela desde a estação.',stages:[
 {text:'Garota: "Um homem me segue desde a estação. Ele parou do outro lado da rua."',q:'O que você orienta?',secs:14,opts:[['Entrar na farmácia mais próxima',1],['Voltar pela rua mais escura',0],['Ficar na praça, de frente para a rua',1]]}]},
{at:'Mercado',when:100,clue:'Caixa: fumaça na câmara fria e porta de trás trancada.',stages:[
 {text:'Caixa: "Tem fumaça na câmara fria e a porta de trás está trancada."',q:'Orientação?',secs:14,opts:[['Sair pela frente e chamar os bombeiros',1],['Descer até a câmara para ver',0],['Esperar sem sair do balcão',0]]}]},
{at:'Hospital',when:130,clue:'Enfermeira: paciente sumiu e alguém anda pelo andar 2.',stages:[
 {text:'Enfermeira: "Um paciente sumiu do quarto e alguém anda pelo corredor do andar 2."',q:'O que você diz?',secs:14,opts:[['Chamar a segurança pelo ramal 22 e ficar na linha',1],['Ir sozinha procurar',0]]}]},
{at:'Estação',when:150,clue:'Rapaz: um homem ofereceu carona no estacionamento.',stages:[
 {text:'Rapaz: "Perdi o trem e um homem me ofereceu carona no estacionamento."',q:'Orientação?',secs:14,opts:[['Ir ao guichê e pedir ajuda',1],['Aceitar a carona para não ficar sozinho',0]]}]}
];

const LETTERS=[
 {when:20,text:'"Sabe o caminho da Rua Lima? Vire à direita na Av. Central e siga."',clue:'Carta 1: quem escreveu conhece bem o caminho da Rua Lima.'},
 {when:65,text:'"O carro é cinza. A placa começa com J. Ele não vai esperar você."',clue:'Carta 2: um carro cinza, com placa começando em J.'}
];

const BLOCKS=[{node:'Av. Central',when:60,text:'Av. Central bloqueada por obras de emergência. O mapa recalcula a rota.'}];

const CARTILHA='CARTILHA DE EMERGÊNCIA\n\n1. Mantenha a pessoa na linha e peça que fale baixo.\n2. Pergunte onde ela está e o que vê ao redor.\n3. Não mande ninguém pular ou correr no escuro.\n4. Chame a polícia (190) quando houver ameaça direta.\n5. Oriente passos curtos e calmos. Quem força demais quebra a chave.';
