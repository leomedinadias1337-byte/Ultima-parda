# ULTIMA PARADA — PLANTAO NOTURNO

Jogo original de terror em primeira pessoa, em C99, com renderizador 3D por software. A cena principal utiliza o modelo **Hospital Night Waiting Room** como recepcao hospitalar; a passagem escura foi aberta para conectar um corredor jogavel e uma sala de observacao.

## Experiencia

O jogador inicia um plantao noturno em uma recepcao vazia. O painel continua chamando a senha 08. Ao examinar uma ficha e um prontuario, o jogador encontra uma passagem que leva a uma sala de observacao e a um painel de energia. A progressao culmina no retorno ate a entrada principal.

Elementos implementados:
- Exploracao em primeira pessoa com colisao de mapa.
- Modelo original da recepcao hospitalar integrado ao modulo `src/engine/world.c` (8.671 triangulos).
- Corredor conectado a abertura escura original.
- Sala de observacao com maca, monitor, suporte de soro e painel eletrico.
- Objetivos sequenciais, interacoes, lanterna com bateria e eventos de aparicao.
- HUD discreto, menu, controles e pausa.
- Backend desktop X11 e backend Xbox 360/libXenon preservados na mesma estrutura.

## Controles

| Acao | PC | Xbox 360 |
|---|---|---|
| Andar | WASD | Analogo esquerdo |
| Olhar | Mouse | Analogo direito |
| Interagir | E | A |
| Lanterna | F | X |
| Correr | Shift | RT |
| Pausar | Esc | Start / B |
| Confirmar menu | Enter / Espaco | A |

## Compilar no Linux

```sh
make
make test
make sanitize
```

Executavel: `build/ultima_parada`

Para abrir a janela X11, execute `./build/ultima_parada` em uma sessao grafica com X11 disponivel.

## Capturas offline

```sh
./build/ultima_parada --snapshot build/recepcao.ppm recepcao
./build/ultima_parada --snapshot build/corredor.ppm corredor
./build/ultima_parada --snapshot build/sala.ppm sala
```

As capturas de referencia estao em `docs/previews/`.

## Xbox 360

O backend e o Makefile de libXenon foram preservados. A compilacao nativa requer `DEVKITXENON` e `xenon-gcc`:

```sh
export DEVKITXENON=/caminho/para/devkitxenon
export PATH="$PATH:$DEVKITXENON/bin:$DEVKITXENON/usr/bin"
make xenon
```

A configuracao produz `build/xenon/ultima_parada.elf32`, destinada ao fluxo de carregamento documentado em `docs/PORT_XBOX360.md`. **Esta entrega foi compilada e testada no Linux; a toolchain libXenon nao estava instalada neste ambiente e nao foi possivel validar em console fisico.**

## Estrutura

```text
src/main.c
src/engine/    engine.h game.c world.c renderer.c font.c
src/platform/  platform.h platform_x11.c platform_xenon.c platform_threads.c
tests/         testes de progressao, caminho e renderizacao
docs/          mapa, portabilidade, licenca e previews
Makefile
Makefile.xenon
```

## Limitacoes conhecidas

- O renderizador por software nao possui amostragem UV por pixel; as cores do modelo sao integradas por triangulo para preservar a paleta low-poly.
- O som ambiente, efeitos sonoros e salvamento ainda nao foram implementados.
- A sala de observacao e o corredor sao extensoes procedurais que conectam a abertura original do modelo.
- Nao houve teste em hardware Xbox 360 nesta execucao.

## Credito do modelo

3D props: geneshokai. Termos do recurso em `docs/HOSPITAL_ASSET_LICENSE.txt`.
