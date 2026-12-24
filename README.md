# ULTIMA PARADA

Jogo de sorte e blefe com espingarda, em C99, com renderizador 3D por software.
Num vagao do trem da noite, voce joga contra o Bilheteiro (1 jogador) ou contra outra pessoa, com um so controle.

## Modos
- **Embarcar (1 jogador)**: 3 estacoes contra o Bilheteiro. Depois: dobrar ou descer. Descer leva ao final.
- **2 jogadores**: um controle. Quando a vez passa, aparece a tela "PASSE O CONTROLE" (a mesa fica escura).
  Ao apertar A, a camera vira para a primeira pessoa de quem tem a vez: os itens e a espingarda dele ficam do lado de perto.
  Quem perde todas as vidas perde a partida.

## Regras
- 2 a 8 cartuchos; voce ve quantos sao reais e falsos, nao a ordem.
- Atire em si ou no adversario. Falso em si mesmo: voce joga de novo.

## Itens (19)
Os 9 primeiros: MONOCULO, CAFE PRETO, ALAVANCA, POLVORA EXTRA, FREIO, TELEGRAMA, BUSSOLA, LUVA DE VELUDO, MARMITA VELHA.

Os 10 novos:

| Item | Efeito |
|---|---|
| Colete | absorve 1 de dano do proximo golpe |
| Espelho | o proximo tiro contra voce volta a quem atirou |
| Amuleto | embaralha os cartuchos que ainda faltam (mesmo numero de reais) |
| Relogio | o seu proximo tiro nao passa a vez |
| Contador | revela quantos reais restam no tambor |
| Ferradura | +1 de vida maxima e +1 de vida |
| Moeda | o proximo tiro vai para quem a moeda escolher |
| Rum | +2 de vida, mas a mao treme: o seu proximo tiro vai para voce |
| Troca | troca a sua vida pela do adversario, se a sua for menor |
| Grampo | tira um cartucho real da arma |

O Bilheteiro (modo 1 jogador) usa so alguns itens: Cafe, Ferradura, Colete, Monoculo, Telegrama, Alavanca, Freio, Polvora, Luva.

## Controles
| Acao | PC | Xbox 360 |
|---|---|---|
| Escolher / menus | setas / WASD | direcional (itens); analogico esquerdo (menus) |
| Olhar livre | - | analogico esquerdo ou direito |
| Centralizar a visao | R | X |
| Fish eye liga/desliga | F | Y |
| Confirmar | E, Enter, Espaco | A |
| Voltar | Q | B |
| Menu do console | - | botao do meio: A continua, X vai para o inicio do Xbox, Y desliga |

## Som
Efeitos sintetizados em memoria (sem arquivos de audio): tiro, clique, item, dano, vitoria, derrota, passe de controle.
`./build/ultima_parada --audio efeitos.wav` gera um WAV com todos os efeitos, para conferir.
A saida de som ainda nao esta ligada em nenhuma plataforma (ver docs/PORT_XBOX360.md).

## Compilar (PC, Linux)
    make && ./build/ultima_parada
    make test
    make sanitize
    ./build/ultima_parada --snapshot quadro.ppm
    ./build/ultima_parada --bench 300      # tempo por quadro neste PC

## Xbox 360 (libXenon)
Ver `docs/PORT_XBOX360.md`. Ainda nao compilado nem testado no console.

## Estrutura
    src/main.c
    src/engine/    engine.h game.c world.c renderer.c font.c audio.c
    src/platform/  platform.h platform_x11.c platform_xenon.c platform_threads.c threads_posix.c
    tests/  docs/  Makefile  Makefile.xenon

## Ainda nao tem
Saida de som no Xbox e no PC, save, texturas (toda a arte e geometria sao procedurais),
transicao em orbita entre as duas cadeiras (o 2 jogadores troca de visao por corte).
