# Notas de manutenção — Ponto Cego

- O identificador do projeto é `PONTOCEGO_XENON` no alvo libXenon.
- O jogo está organizado em `src/main.c`, `src/engine/` e `src/platform/`.
- `world.c` contém a cena de floresta e o layout jogável; `game.c` contém progressão e interação.
- `forest_assets.c` contém os modelos selecionados convertidos para triângulos estáticos.
- Evite exceder `MAX_TRIS` em `renderer.c`; a cena inteira deve caber no limite do rasterizador.
- Linux/X11 é o alvo validado. O port Xbox 360 depende de uma instalação externa de devkitXenon.
