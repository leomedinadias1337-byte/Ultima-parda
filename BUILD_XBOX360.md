# Build Xbox 360: estado atual

**Não existe build Xbox 360 nesta entrega.** Nenhum executável para o console foi gerado,
carregado ou testado em hardware.

## Por que não foi feito

O ambiente de desenvolvimento não tem o SDK do console (libXenon/DevKitXenon) nem o
hardware. Escrever o backend de plataforma "de memória" geraria chamadas de API que não foram
conferidas contra um SDK real. Por isso o backend não foi incluído, a mesma decisão do projeto
POSTO CORVO.

## O que já está pronto para o porte

- **Núcleo sem sistema operacional.** `gfx`, `text`, `chars`, `scenes`, `audio`, `script`,
  `game` e `ui` não usam X11, arquivos, rede nem alocação dinâmica (verificado por grep). Compilam
  em C99 puro.
- **Roteiro embutido.** Os capítulos viram bytes em `script_data.c`. O console não precisa de
  sistema de arquivos para ler o roteiro.
- **Fonte embutida.** A fonte 6x12 é um array em `font_data.c`.
- **Memória estática conhecida.** `Script` ocupa cerca de 338 KB, `Game` cerca de 4 KB, o
  framebuffer 320x200 32 bits ocupa 256 KB. Total de cerca de 0,6 MB de dados estáticos. O console
  tem folga de sobra.
- **Interface de plataforma única.** Só `src/platform.h` define a fronteira. Um porte troca
  `platform_x11.c` por `platform_xenon.c` e não toca no núcleo.
- **Entrada abstraída.** O núcleo recebe bits (`IN_OK`, `IN_BACK`, etc.), não teclas.

## O que o backend Xbox precisa implementar

1. `platform_open/close`: criar a janela de vídeo. O framebuffer 320x200 em `0xRRGGBB` é
   ampliado para a resolução do console.
2. `platform_present`: converter `0xRRGGBB` para o formato de scanout do console.
3. `platform_poll`: preencher `Input` a partir do controle. Mapeamento proposto:

| Controle | Bit | Função |
|---|---|---|
| D-pad / analógico esquerdo | `IN_UP/DOWN/LEFT/RIGHT` | mover no menu e escolher |
| A | `IN_OK` | confirmar, avançar texto |
| B | `IN_BACK` | voltar, pausa |
| X | `IN_NOTE` | caderno de pistas |
| Y | `IN_LOG` | histórico de falas |
| LB | `IN_GALLERY` | galeria |
| RB | `IN_SKIP` | acelerar digitação |

4. `platform_audio_open/write/close`: consumir PCM 22050 Hz, mono, 16 bits (o mesmo formato de
   `audio_render`). A mixagem já é feita pelo núcleo.
5. `platform_now/sleep`: tempo monotônico e espera.

Na prática, o Xbox não tem `popen`, então a saída de áudio do X11 não serve de base. O backend
de áudio precisa de um caminho próprio.

## Quando houver o SDK

1. Escrever `src/platform_xenon.c` implementando `platform.h`.
2. Criar `Makefile.xenon` com as variáveis reais da toolchain instalada.
3. Compilar, rodar e registrar o resultado real em `TEST_REPORT.md`, incluindo o formato de
   saída produzido pela toolchain.
