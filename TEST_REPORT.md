# Relatorio de testes — Plantao Noturno

| Verificacao | Resultado | Observacao |
|---|---|---|
| `make` Linux, C99 com `-Wall -Wextra -Wpedantic` | PASS | Compilacao concluida sem avisos nesta execucao. |
| `make test` | PASS | Progressao, caminho de movimento, interacoes e renderizacao. |
| `--self-test` | PASS | Fluxo de objetivos e finalizacao. |
| `--snapshot` recepcao | PASS | Captura PPM gerada. |
| `--snapshot` corredor | PASS | Captura PPM gerada, aparicao visivel. |
| `--snapshot` sala | PASS | Captura PPM gerada, maca e sala visiveis. |
| `make sanitize` | PASS | ASan/UBSan executado sem erros. |
| Janela X11 interativa | NAO TESTADO | Compilacao e capturas offline foram testadas; nao houve sessao grafica interativa validada. |
| `make xenon` | NAO EXECUTADO | `DEVKITXENON`/`xenon-gcc` nao estao instalados neste ambiente. |
| Xbox 360 fisico | NAO TESTADO | Nao foi disponibilizado console para teste. |

As capturas estao em `docs/previews/`.
