# PONTO CEGO — TURNO NA SERRA

Jogo original de terror psicológico em primeira pessoa, escrito em C99. A experiência acontece no Posto Florestal 14 durante um turno de madrugada: uma transmissão interrompida leva o operador até um acampamento abandonado e a um repetidor de rádio na mata.

O projeto reutiliza a estrutura técnica do ZIP-base enviado (renderizador por software, backend desktop X11, testes e backend experimental libXenon), mas a história, o mapa, os objetivos, a interface e os elementos visuais do jogo foram refeitos. Não reproduz mapas, personagens, cenas ou diálogos de *Fears to Fathom: Ironbark Lookout*.

## O que já está implementado

- Exploração em primeira pessoa, colisão, mouse, teclado e controle Xbox.
- Cabana de guarda, trilha estreita, clareira, barraca, fogueira, gerador e repetidor.
- Lanterna com bateria, objetivos sequenciais e interações contextuais.
- Aparição à distância com susto temporizado e efeitos de tela.
- Menu, tela de controles, pausa, final de turno e snapshots offline.
- Geometria low-poly original mais modelos convertidos dos pacotes AmiPolyGon Forest e camp-it, incorporados em `src/engine/forest_assets.c`.
- Build Linux/X11 e estrutura de backend Xbox 360/libXenon preservada.

## Controles

| Ação | PC | Xbox 360 |
|---|---|---|
| Andar | WASD | Analógico esquerdo |
| Olhar | Mouse | Analógico direito |
| Interagir | E | A |
| Lanterna | F | X |
| Correr | Shift | RT |
| Pausar | Esc / Q | Start / B |
| Confirmar menu | Enter / Espaço | A |

## Compilar e testar no Linux

Dependências: compilador C, `make`, X11 headers/libraries e pthreads.

```sh
make
make test
make sanitize
```

Executável: `build/ponto_cego`

Para abrir a janela, execute `./build/ponto_cego` em uma sessão gráfica X11. Para gerar uma imagem sem abrir a janela:

```sh
./build/ponto_cego --snapshot build/cabana.ppm cabana
./build/ponto_cego --snapshot build/trilha.ppm trilha
./build/ponto_cego --snapshot build/clareira.ppm clareira
```

O programa também aceita `--self-test` e `--help`.

## Estrutura do projeto

```text
src/main.c
src/engine/       engine.h, game.c, world.c, renderer.c, font.c,
                  forest_assets.c, forest_assets.h
src/platform/     backend X11 e backend Xbox 360/libXenon
assets/source/    arquivos originais dos pacotes de modelos enviados
 tests/           testes de progressão e renderização
 docs/            mapa, portabilidade, fontes de assets e previews
Makefile
Makefile.xenon
```

## Xbox 360

O backend libXenon e `Makefile.xenon` foram mantidos. A compilação nativa requer `DEVKITXENON`, `xenon-gcc` e `xenon-objcopy`:

```sh
export DEVKITXENON=/caminho/para/devkitxenon
export PATH="$PATH:$DEVKITXENON/bin:$DEVKITXENON/usr/bin"
make xenon
```

A versão entregue foi compilada e testada no Linux. A toolchain libXenon não está instalada neste ambiente; portanto, a compilação final e a execução em hardware Xbox 360 não foram verificadas.

## Limitações conhecidas

- O renderizador é de software, em baixa resolução interna, com geometria sombreada por triângulo; não é um pipeline PBR com texturas em tempo real.
- Os GLBs selecionados são convertidos para triângulos estáticos em C; as texturas são aproximadas por cores por face.
- O motor-base não possui backend de áudio. Esta versão ainda não toca som ambiente, passos ou efeitos sonoros.
- Não há sistema de salvamento; a campanha é uma sequência curta de objetivos.
- Os modelos de `Stylized Nature MegaKit` não foram incorporados ao executável: a cópia do ZIP enviada apresentou erros CRC em membros de textura. O arquivo de licença CC0 foi preservado em `assets/source/quaternius_stylized_nature/`.
