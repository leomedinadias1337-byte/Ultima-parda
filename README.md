# SINAL PERDIDO — porte em C

Porte do jogo de navegador (HTML + JavaScript + three.js) para C99/gnu99, sem dependências
além da biblioteca C e da libm. Roda no PC agora e está preparado para o Xbox 360 (libXenon),
mas **a camada do Xbox é um esqueleto não compilado com o devkit e não testado no console**.

## Estado

| Parte | Situação |
|---|---|
| Dados dos casos, cartas, bloqueios e cartilha | Gerados de `data/data.js` (arquivo original, sem alterações) |
| Rotas (Dijkstra, bloqueio da Av. Central) | Portadas; testadas |
| Máquina de estados: rádio, casos, viagens, mapa, vidas, fim | Portada; testada em cenários |
| Progresso (salvar/carregar em bytes) | Portado; testado (ida e volta, bytes inválidos) |
| Cabine 3D (colisão, lâmpada, porta, armário, cartilha, mapa, mural) | Portada; renderização por software, vista no PC |
| Mira e contorno branco sobre objeto usável | Implementados |
| Sons (síntese por amostras, 22050 Hz mono) | Portados; testado que o sino produz áudio |
| Conversão de áudio para 48 kHz estéreo little endian | Portada; testada |
| Texto na tela (rádio, mapa, menu, HUD) | **Não desenhado.** Não há fonte no projeto. No PC o texto sai no terminal |
| Vídeo no console (mosaico, ampliação) | **Não feito** (TODO em `platform_xenon.c`) |
| Leitura do controle e armazenamento no console | **Não feito** (TODO em `platform_xenon.c`) |
| `Makefile.xenon`, `build.yml`, `xenon.elf` | **Não feitos** nesta entrega |

## Build e testes no PC

    make test      # 105 verificações da lógica, cabine, rádio, progresso, áudio e fins
    make           # gera sinal_pc
    make run       # sessão de demonstração: grava out/*.ppm, out/sessao.wav, out/save.bin
    make data      # regenera src/data_gen.c/.h a partir de data/data.js (precisa de node e python3)

Os arquivos `src/data_gen.*` são commitados, então o build não depende de node.

## Estrutura

| Arquivo | Papel |
|---|---|
| `src/game.c/.h` | Estado do jogo, regras, rádio, mapa, casos, progresso. Não depende de plataforma |
| `src/cabin.c/.h` | Geometria da cabine, colisão, raio, renderização por software, mira |
| `src/route.c/.h` | Rotas (Dijkstra) e texto de orientação |
| `src/audio.c/.h` | Síntese dos sons do original (22050 Hz mono) |
| `src/audio_out.c/.h` | Conversão para 48 kHz estéreo little endian (formato do driver do Xbox) |
| `src/input.c/.h` | Entrada abstrata; converte bits XINPUT e analógicos |
| `src/app.c/.h` | Camada portável: quadro, framebuffer, áudio, progresso, descrição em texto |
| `src/platform_pc.c` | Runner de PC (sessão de demonstração, PPM e WAV) |
| `src/platform_xenon.c` | **Esqueleto** do Xbox 360, com TODOs marcados |
| `tools/gen_data.py`, `tools/dump_data.js` | Geração dos dados em C |
| `tests/test_logic.c` | Port de `tests/logic.test.js` e testes novos |
| `docs/capturas/` | Quadros do PC (menu, cabine, mirando o rádio, rádio) |

## Controles (Xbox 360)

| Ação | Controle |
|---|---|
| Andar | Analógico esquerdo ou direcional. RB anda devagar |
| Olhar | Analógico direito |
| Interagir com o objeto de borda branca | A |
| Voltar / fechar painel | B |
| Pistas | X |
| Mapa | Y (no mapa: direcional ou analógico move, A viaja, B ou Y fecha) |
| Cartilha | LB |
| Menu | Start |
| Rádio | Direcional ou analógico escolhe a opção; A confirma; A mostra o texto inteiro. RB acelera a digitação |

## Diferenças em relação ao original

- **Cartilha com `\n` literal (bug que já existia).** Em `data.js`, `CARTILHA` usa `\\n` dentro da string, então o texto contém barra e "n" em vez de quebras de linha. O original mostra igual. Foi mantido de propósito, porque o conteúdo é fiel ao original. Corrigir é trocar `\\n` por `\n` no `data.js` e regenerar.
- **Texto de ajuda** reescrito para os controles do Xbox (o original cita teclas).
- **"Aperte E no rádio"** virou **"Aperte A no rádio"**, porque é o botão de confirmar no controle.
- **Nome do local no rádio** não está em maiúsculas. O original usava caixa-alta; a conversão só para ASCII estragaria "Praça".
- **Iluminação** é uma aproximação (luz da lua, lâmpada com atenuação), não é a do three.js r128.
- **Sons** seguem as mesmas formas e envelopes, mas não são iguais bit a bit ao Web Audio.
- **Contorno branco** é desenhado pelas arestas da face do objeto sob a mira. É uma aproximação do `EdgesGeometry`.

## Verificado

- `make test`: 105 verificações, todas passando, sem avisos com `-Wall -Wextra`. Também compila com `-std=c99 -pedantic`.
- Sessão de demonstração no PC: menu, novo jogo, ligação às 22:10, mira no rádio, resposta correta, passagem para a viagem. Os quadros estão em `docs/capturas/`.
- `platform_xenon.c` passa em `gcc -fsyntax-only`. Só isso: não foi compilado com o devkit.
- Tempo por quadro no PC (x86, `-O2`, uma thread): cerca de **26 ms** com renderização e lógica. Isso dá ~38 FPS num desktop comum.

## Não verificado e riscos

1. **Desempenho no Xbox.** A cabine é renderizada por raio por pixel (320×240 × ~40 caixas). No PC já fica abaixo de 60 FPS. No Xbox 360 deve ser pior. Opções: resolução menor (160×120 com ampliação), raster por triângulos com z-buffer, ou caixas de contorno por objeto. **Não afirmo 60 FPS.**
2. **Texto.** Sem fonte, nenhum texto aparece na tela no console. É o maior bloqueio para jogar.
3. **Vídeo, controle e armazenamento** do libXenon: todos em TODO. Os nomes e a ordem dos bits do controle seguem o padrão XINPUT e precisam ser confirmados contra o libXenon.
4. **Som no driver.** O áudio é gerado na thread principal e empurrado ao driver. Ainda não há buffer circular nem sincronização com o driver real.
5. **Funções de matemática.** O código usa `sinf`, `cosf`, `expf`, `logf` e `sqrtf` da libm do devkit. Confirmar que estão disponíveis.
6. **Progresso no console.** Sem persistência escolhida. A plataforma decide (memória ou bloco no executável).
7. **Bug da cartilha** citado acima, mantido.
8. **Nada foi jogado de verdade** nem visto com som. Os testes cobrem a lógica e o render, não a experiência.
