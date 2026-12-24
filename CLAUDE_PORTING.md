# Instrucoes para continuar ULTIMA PARADA

- Nao colocar chamadas libXenon em `src/engine/`.
- Manter `make`, `make test` e `make sanitize` passando.
- Sem malloc por frame.
- A IA do Bilheteiro so pode usar o que ele viu (`side[DEALER].known`) e a contagem publica.
- O modo 2 jogadores usa `viewer` (quem segura o controle) e `view_for()` para trocar os lados. Nao criar outra camera.
- Nao afirmar que roda no Xbox sem compilar e testar.
- Proximos passos, em ordem:
  1. compilar com libXenon (DEVKITXENON ou o docker free60/libxenon) e conferir o ELF;
  2. rodar no console: FPS, controle, botao do meio;
  3. ligar a saida de som (`platform_audio_write`);
  4. se nao der 60 FPS, usar 320x200 ou desligar o fish eye por padrao;
  5. threads de hardware no renderizador.
