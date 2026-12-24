# Port para Xbox 360

O nucleo (`src/engine/`) gera um framebuffer 0x00RRGGBB e recebe `InputState`;
`platform_xenon.c` cuida de video tiled 32x32 e controle, com 6 threads de hardware.

    export DEVKITXENON=/usr/local/xenon
    export PATH="$PATH:$DEVKITXENON/bin:$DEVKITXENON/usr/bin"
    make xenon

## Estado
Codigo do port (platform_xenon.c, platform_threads.c, Makefile.xenon) presente, mas nao compilado com libXenon
nem testado em console. O build PC (make, make test, self-test) passa.

## Build automatico
O workflow .github/workflows/build.yml grava o xenon.elf no ramo `binario-ultima`
(separado de outros projetos para nao sobrescrever o binario de outro jogo).

## Pontos de atencao
- O renderizador novo faz iluminacao por pixel e bloom: e mais pesado que o anterior.
  Medir FPS; RB alterna entre 640x400 e 320x200.
- Bloom em 6 threads; loop limitado a 60 FPS; resolucao dinamica (640x400 / 320x200) ate apertar RB.
- A imagem e ampliada para o modo de video do console; nao ha renderizacao interna em 1080p.
- Conferir ordem de canais, pitch e flush do framebuffer.
