# Relatório de testes — Etapa Cabana e Mapa

## Ambiente verificado

- Plataforma: desktop Linux / X11, renderização por software.
- Compilador: `cc` com `-std=c99 -Wall -Wextra -Wpedantic`.
- O build do Xbox 360 não foi executado nesta etapa.

## Comandos executados

- `make clean && make -j2`: **PASS**, compilação limpa, sem warnings.
- `make test`: **PASS**.
  - `Testes de progressao narrativa: PASS`
  - `Testes de regras: PASS`
- `make sanitize`: **PASS** com AddressSanitizer e UndefinedBehaviorSanitizer.
- `--snapshot-cabin-outside`: **PASS**, captura 640x400.
- `--snapshot-cabin`: **PASS**, captura 640x400.
- `--snapshot-map`: **PASS**, captura 640x400.

## Cobertura adicionada

- M abre e fecha o mapa.
- Y abre o mapa pelo controle e B fecha.
- Com o mapa aberto, posição do jogador, relógio do jogo e temporizador da ameaça não avançam.
- O fechamento do mapa não ativa a pausa.
- Limites de câmera da cabana testados nos quatro lados do espaço interno.
- Busca estática de chamadas a `renderer_text`: somente textos do menu inicial (incluindo CONTROLES) e do mapa permanecem no fluxo de renderização do jogo. A tela CONTROLES é composta apenas por formas sem rótulos.

## Inspeção visual

- `evidence/stage2/01_cabana_exterior.png`: exterior com tábuas de tons alternados, vigas, telhado inclinado, porta aberta com ferragens e luz da lanterna.
- `evidence/stage2/02_cabana_interior.png`: interior com mesa, cadeira, rádio, lamparina, prateleira e janela; nenhum texto renderizado.
- `evidence/stage2/03_mapa.png`: rota simples com os marcadores e os únicos rótulos permitidos: MAPA, CABANA, TORRE e VOCÊ.

## Limitações / não testado

- Não foi executado build com LibXenon e não foi produzido/validado `xenon.elf` nesta etapa.
- Não houve teste em Xbox 360 via XeLL.
- As capturas são do executável desktop real, não do console.
- A geometria da cabana permanece procedural e low-poly; esta etapa melhora volumes, disposição e leitura, mas não introduz modelos externos ou texturas fotográficas.
