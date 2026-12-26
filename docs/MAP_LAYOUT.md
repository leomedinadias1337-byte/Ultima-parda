# Layout do mapa — Turno na Serra

O percurso jogável está dividido em quatro zonas conectadas:

1. **Cabana do Posto 14** (`z` de aproximadamente -5 a 2): rádio, mesa, armário de fusíveis e cama de campanha.
2. **Trilha** (`z` de aproximadamente 1 a 11): corredor natural entre árvores, com pedras e visibilidade limitada.
3. **Clareira do acampamento** (`x` de -3,35 a 3,35; `z` de 9,55 a 16,55): barraca, fogueira, cadeira, mochila e gerador.
4. **Estação repetidora** (`z` de aproximadamente 15 a 20): mastro e antena de rádio.

A área exterior é cercada por árvores de baixa poligonagem. Os modelos convertidos são desenhados em `forest_assets.c`; estruturas maiores e colisões do mapa são definidas em `world.c` e `game.c`.
