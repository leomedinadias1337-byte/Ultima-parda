# Build Xbox 360 — estado atual

**Não existe build Xbox 360 nesta entrega.** Nenhum executável para o console foi gerado,
testado ou carregado em hardware.

## O que seria necessário

- Toolchain libXenon (DevKitXenon) com `xenon-gcc` e `xenon-objcopy` no PATH.
- Console com CPU Xenon e acesso a XeLL ou equivalente para carregar o binário.
- Um backend de plataforma novo (`src/platform_xenon.c`) que implemente a interface de
  `src/platform.h`: abrir, poll de entrada, apresentação, tempo e espera.

## Por que não foi feito

Este ambiente de desenvolvimento não tem o SDK libXenon, e eu não consigo conferir nomes
de funções e cabeçalhos sem ele. Escrever um backend Xbox "de memória" produziria código com
chamadas inventadas, que poderia parecer compilável sem sê-lo. Por isso o backend não foi
incluído.

## O que já está preparado

- O núcleo é C99 puro e não depende de X11 nem de outra API de sistema.
- O framebuffer de 320x200 em 0xRRGGBB é o único formato de saída. Uma apresentação
  ampliada no backend Xbox seria a única parte nova de vídeo.
- A memória dinâmica é alocada uma única vez em `render_init` (cerca de 512 KB no total).
  Não há alocação por quadro.

## Quando houver o SDK

1. Escrever `src/platform_xenon.c` implementando `platform.h`.
2. Criar `Makefile.xenon` seguindo as variáveis reais do DevKitXenon instalado.
3. Compilar e registrar o resultado real em `TEST_REPORT.md`, incluindo o formato de saída
   produzido pela toolchain.
