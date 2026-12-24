# Inventário do pacote de produção

- `src/`: código C99 do jogo, engine, renderizador, mundo, modelos, campanha e backends X11/Xenon.
- `assets/models/`: modelos OBJ low-poly existentes.
- `assets/audio/music/`: quatro trilhas instrumentais autorais em WAV de pré-produção.
- `assets/audio/sfx/`: três efeitos sonoros autorais em WAV de pré-produção.
- `previews/`: capturas reais geradas pelo executável atual (320×200).
- `tests/`: testes da campanha, geometria estática e grade de colisão.
- `tools/`: gerador e verificador de áudio.
- `docs/`: plano mestre, otimização Xbox 360, áudio, assets, QA, port e estado atual.
- `reference/Source_Original_Xenon.zip`: cópia preservada do ZIP original do port.
- `bin/linux/sete_fragmentos`: executável desktop construído nesta sessão.
- `Makefile.xenon`: receita do port libXenon; requer SDK/toolchain externo e não foi compilada neste ambiente.

## Ordem recomendada de leitura

1. `README_PRODUCAO.md`
2. `docs/STATUS_DA_PRODUCAO.md`
3. `docs/PLANO_MESTRE_DE_PRODUCAO.md`
4. `docs/OTIMIZACAO_PROFUNDA_XBOX360.md`
5. `docs/DESIGN_DE_AUDIO.md`
6. `docs/PIPELINE_DE_ASSETS.md`
7. `docs/PLANO_DE_QA_E_ACEITE.md`
8. `TEST_REPORT.md`

## Estado

Este é um pacote de fundação de produção e desenvolvimento. Não é a versão final do jogo nem uma build Xbox 360 validada. Os bloqueios estão detalhados em `docs/STATUS_DA_PRODUCAO.md` e `TEST_REPORT.md`.
