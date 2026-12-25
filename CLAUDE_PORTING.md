# Instrucoes para continuar ULTIMA PARADA — PLANTAO NOTURNO

- Preservar a estrutura C99 e a separacao `src/engine/` / `src/platform/`.
- Nao colocar chamadas libXenon dentro do nucleo do jogo.
- Manter `make`, `make test` e `make sanitize` passando.
- Evitar alocacoes de memoria por frame.
- O mapa base e a recepcao do Hospital Night Waiting Room; nao substituir por um hospital generico.
- A geometria licenciada esta integrada no modulo `src/engine/world.c`; nao exportar ou redistribuir o GLB/BLEND como arquivo avulso.
- O corredor e a sala de observacao sao extensoes procedurais conectadas ao vao escuro.
- Nao afirmar que roda no Xbox sem compilar com libXenon e testar em hardware ou ambiente apropriado.
- Estado atual: build/teste Linux; libXenon e console real pendentes; audio e save pendentes.
