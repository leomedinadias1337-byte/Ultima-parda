# ULTIMA PARADA

Jogo original de sorte e blefe com espingarda, em C99, com renderizador 3D por software.
Num vagao do trem da noite, voce joga contra o Bilheteiro.

## Regras
- 2 a 8 cartuchos; voce ve quantos sao reais e falsos, nao a ordem.
- Atire em si ou nele. Falso em si mesmo: voce joga de novo.
- 3 estacoes (2, 4 e 5 vidas; 0, 2 e 4 itens por recarga; maximo 8).
- Vencendo: descer com o premio ou dobrar ou nada.

| Item | Efeito |
|---|---|
| Monoculo | mostra o cartucho da vez |
| Cafe Preto | +1 vida |
| Alavanca | ejeta o cartucho |
| Polvora Extra | dano 2 no proximo tiro |
| Freio | adversario perde a vez (nao repete em sequencia) |
| Telegrama | revela um cartucho futuro |
| Bussola | inverte real/falso |
| Luva de Veludo | rouba e usa um item |
| Marmita Velha | 50% +2 vidas, 50% -1 |

## Controles
| Acao | PC | Xbox 360 |
|---|---|---|
| Escolher | setas / WASD | direcional / analogico esquerdo |
| Confirmar | E, Enter, Espaco | A |
| Voltar | Q | B |
| Pausa | Esc | Start |

## Compilar (Linux)
    make && ./build/ultima_parada
    make test
    make sanitize

## Xbox 360 (libXenon)
Ver `docs/PORT_XBOX360.md`. Ainda nao compilado nem testado.

## Estrutura
    src/main.c
    src/engine/    engine.h game.c world.c renderer.c font.c
    src/platform/  platform.h platform_x11.c platform_xenon.c platform_threads.c
    tests/  docs/  Makefile  Makefile.xenon

## Ainda nao tem
Audio, save e texturas. Toda a arte e geometria procedural.
