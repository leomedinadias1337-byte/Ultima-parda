# Portabilidade para Xbox 360 — libXenon

O nucleo (`src/engine/`) e independente da plataforma: recebe `InputState`, atualiza o jogo e desenha no framebuffer de software `0x00RRGGBB`. `platform_xenon.c` trata a entrada do controle, framebuffer tiled Xenos e apresentacao. O Makefile nativo permanece em `Makefile.xenon`.

## Compilacao

Requer uma instalacao funcional do devkitXenon/libXenon e `xenon-gcc` no PATH:

```sh
export DEVKITXENON=/usr/local/xenon
export PATH="$PATH:$DEVKITXENON/bin:$DEVKITXENON/usr/bin"
make xenon
```

O alvo gera `build/xenon/ultima_parada.elf32` via `xenon-objcopy`. O arquivo ELF32 **nao e um XEX**. Use o fluxo de carregamento ELF compativel com a configuracao homebrew do console (por exemplo, XeLL Reloaded), conforme a toolchain instalada.

## Controles

- Analogo esquerdo: andar.
- Analogo direito: olhar.
- A: interagir / confirmar.
- X: lanterna.
- RT: correr.
- Start ou B: pausar/retornar.
- RB: alternar escala interna, conforme o backend original.

## Cuidados de desempenho

- O modelo integrado tem 8.671 triangulos ativos (48 triangulos do fundo preto original foram retirados para abrir a passagem do corredor).
- O limite estatico do rasterizador e `MAX_TRIS=24000`; monitorar esse limite ao adicionar objetos.
- O renderizador usa iluminacao por pixel, bloom e seis faixas de rasterizacao; medir o tempo de quadro no console.
- Em caso de queda de desempenho, reduzir `RENDER_SS`, simplificar objetos procedurais distantes e considerar desligar bloom antes de remover a geometria central do hospital.
- Nao introduzir bibliotecas de audio, graficos ou sistema sem verificar sua disponibilidade real na toolchain.

## Estado desta entrega

- Compilacao Linux: concluida.
- Testes automatizados de logica, caminho e renderizacao: concluidos.
- Capturas offline da recepcao, corredor e sala: geradas.
- Compilacao libXenon: nao executada neste ambiente (`DEVKITXENON` ausente e `xenon-gcc` indisponivel).
- Teste em Xbox 360 fisico: nao realizado.
