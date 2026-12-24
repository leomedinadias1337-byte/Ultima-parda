# Port Xbox 360 - Turno da Cinza

## Alvo

Xbox 360 desbloqueado (RGH/JTAG), LibXenon/DevKitXenon. A engine e o jogo permanecem em C e usam o renderizador por software ja presente. O backend Xenon mantem o framebuffer Xenos tiled, leitura de gamepad por USB e temporizacao com time base.

## Compilacao futura

No ambiente com `DEVKITXENON` e `xenon-gcc`:

```sh
make -f Makefile.xenon
```

O artefato intermediario esperado e `build/xenon/turno_cinza.elf32`. O workflow do repositorio foi atualizado para esse nome, mas nenhum build foi executado nesta entrega.

## Controles

- Analogico esquerdo: movimentacao.
- Analogico direito: camera.
- A: interagir/confirmar.
- X: lanterna.
- LB: correr.
- Start/B: pausa/retorno.
- Botao Guia: menu de sistema do backend existente.

## Limites e pendencias

- A saida de audio nativa ainda nao esta ligada. `platform_audio_write()` permanece stub no backend Xbox; o backend X11 tambem nao reproduz PCM atualmente.
- O renderizador e 3D por software. A cena usa malhas procedurais e deve permanecer dentro do limite de triangulos.
- Nenhuma dependencia grafica externa foi adicionada.
- Nao houve compilacao, validacao de ELF nem teste em console nesta entrega.
