# Informações desta entrega

- Pacote: Sete Fragmentos — Production Foundation v1
- Data de empacotamento: 24/12/2026
- Base: código C99 derivado do projeto original enviado, com backend X11 e backend libXenon preservados; ZIP original incluído em `reference/`.
- Campanha: 14 dias lineares, 40 documentos, 14 setores obrigatórios, torre-base, dez sepulturas opcionais e mirante opcional.
- Build validada: executável desktop Linux x86-64 com X11.
- Testes executados: `make test`, `make sanitize` e verificação dos sete WAVs.
- Otimizações já aplicadas: cache de altura de terreno por árvore e grade espacial para colisão das 8.400 árvores.
- Música: quatro trilhas instrumentais autorais prototipadas; três efeitos sonoros prototipados.

## Não confundir com release de Xbox

A compilação Xenon foi tentada, mas interrompida corretamente porque `DEVKITXENON` não está definido neste ambiente. Não há ELF32 nesta entrega. Não foram medidos FPS, framebuffer tiled, áudio ou estabilidade em hardware Xbox 360. O jogo ainda precisa de UV/texturas, culling visual por chunks, integração de áudio, revisão visual de interiores/terreno, rádio/dialogue completos e QA integral.
