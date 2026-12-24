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
- O bloom roda em um unico thread; e o primeiro candidato a otimizar ou desligar.
- Conferir ordem de canais, pitch e flush do framebuffer.
