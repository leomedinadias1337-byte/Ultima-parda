# SINAL PERDIDO (versão C, PC/Linux)

Jogo de terror de rádio. Você é o atendente da central de emergência de Serra Alta,
numa cabine de rádio, de madrugada. Toda a ajuda é feita PELO RÁDIO. A cena da cabine
é 2D (imagem de fundo) e os itens ficam nas posições da imagem.

## Compilar e rodar

    make            # compila build/sinal_perdido (precisa de libX11-dev)
    ./build/sinal_perdido
    make test       # testes de lógica + capturas em build/*.ppm
    make clean

Dependências: gcc, make, libx11-dev.

## Controles

| Tecla | Ação |
|---|---|
| cima / baixo | escolher o item (borda branca) |
| esquerda / direita | girar a cabeça para os lados (não há cidade para andar) |
| E (ou botão A, no ícone da tela) | usar o item selecionado |
| M | abrir o mapa da cidade |
| setas, 1 2 3 4 | escolher opção no rádio |
| Enter / E | confirmar |
| Esc | fechar mapa, rádio ou carta |
| clique | escolher opção no rádio ou ir a um local no mapa |

## Itens usáveis (com borda branca quando a mira está sobre eles)

- Rádio HF: abre a caixa de texto do rádio.
- Mapa da cidade (na parede): abre o mapa.
- Caderno: mostra a cartilha de emergência.
- Carta (no chão, sob a porta): pega a mensagem do Remetente.

Os recursos ficam em `assets/`: `cabine.ppm` (cena), `sprites/*.rgba` (itens, normal e com
borda branca) e `sprites/btn_a.rgba` (ícone do botão A). Gerados por
`tools/make_scene_assets.py` a partir das imagens enviadas. Os itens recebem a luz da cena
(ganho calculado a partir da região do fundo) e uma sombra suave sobre a mesa.
Rode o jogo a partir da raiz do projeto (ele lê `assets/`).

## Estrutura

    src/main.c                 ponto de entrada (janela ou --snapshot)
    src/engine/engine.h        tipos e API do motor
    src/engine/game.c          lógica: casos, rádio, mapa, cartas, vidas
    src/engine/renderer.c      raycasting 3D da cabine, sprites, interface
    src/engine/font.c          fonte bitmap com acentos (Latin-1)
    src/engine/font_data.c     glifos gerados
    src/engine/assets.c        carrega assets/ do disco
    src/platform/platform_x11.c janela X11 e entrada
    tests/test_game.c          testes de lógica
    tools/make_scene_assets.py gera assets/ (cena e sprites)

## Limitações conhecidas

- Sem menu principal (o jogo começa direto na cabine).
- 6 casos (meta do projeto: 40+). Sem trama investigativa e sem finais.
- 10 locais no mapa (meta: 25 a 36).
- Sem som.
- Vistas esquerda, direita e trás existem como PROVISÓRIAS (tools/make_views_placeholder.py gera blocos de cor). Trocar pela arte final em assets/views/ com os mesmos nomes.
- Vista de cima e de baixo e a mesa de perto ainda não foram feitas.
- A carta não cai sob a porta (a porta não aparece nesta imagem); ela aparece sobre a mesa.
- Não há versão Xbox 360 nesta build (o toolchain é outro).
- A janela X11 não foi aberta em teste automatizado; os testes e as capturas usam o motor sem janela.
