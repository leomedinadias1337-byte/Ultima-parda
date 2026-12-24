# Testes (PC)
| Verificacao | Resultado |
|---|---|
| `make` (-Wall -Wextra -Wpedantic) | sem avisos |
| `make test`: itens, turnos, premio, 400 partidas automaticas | PASS |
| `make sanitize` (ASan/UBSan) | PASS |
| Imagens geradas (mesa, menu, disparo) | revisadas |
| Janela X11 com teclado | NAO TESTADO |
| `make xenon` / console | NAO TESTADO |
