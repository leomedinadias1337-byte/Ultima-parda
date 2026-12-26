# Relatório de testes — Ponto Cego

Executado no ambiente Linux desta entrega:

- `make`: PASS — executável desktop criado.
- `make test`: PASS — progressão, interações, caminho de jogo e renderização.
- `make sanitize`: PASS — AddressSanitizer e UndefinedBehaviorSanitizer sem erros reportados.
- `--snapshot cabana/trilha/clareira`: PASS — imagens PPM geradas.

Não executado: compilação com libXenon e teste em console Xbox 360 físico, pois a toolchain não está instalada neste ambiente.
