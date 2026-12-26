# Portabilidade Xbox 360

O backend `src/platform/platform_xenon.c` e o arquivo `Makefile.xenon` foram preservados e atualizados para o identificador `PONTOCEGO_XENON`.

Requisitos externos:

- devkitXenon/libXenon instalado;
- `DEVKITXENON` apontando para a instalação;
- `xenon-gcc` e `xenon-objcopy` disponíveis no `PATH`.

Build:

```sh
export DEVKITXENON=/caminho/para/devkitxenon
export PATH="$PATH:$DEVKITXENON/bin:$DEVKITXENON/usr/bin"
make xenon
```

Saída prevista: `build/xenon/ponto_cego.elf32`.

**Status:** o projeto foi compilado e testado em Linux/X11. O alvo libXenon não foi compilado nesta execução por ausência da toolchain, e não houve teste em console físico. Se houver queda de desempenho, reduzir `RENDER_SS` ou diminuir o número de árvores distantes antes de alterar a lógica central.
