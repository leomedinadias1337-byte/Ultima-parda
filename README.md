# Sinal Perdido — porte em C99

Porte em C99/gnu99 do jogo de navegador para PC e preparação de build para Xbox 360/libXenon. Os dados e textos de `data/data.js` e os dados C gerados foram mantidos sem alteração.

> **Estado real:** a lógica e o renderizador por software são executáveis e testados no PC. `platform_xenon.c` ainda contém stubs/TODOs para vídeo, controle, áudio e persistência. Portanto, o alvo Xbox ainda não é um jogo funcional completo e não há alegação de 60 FPS.

## Build e testes no PC

```sh
make test       # 105 verificações
make            # sinal_pc
make run        # sessão de demonstração em out/
make benchmark  # benchmark por subsistema
make data       # regenera dados (Node.js e Python 3)
```

O benchmark usa `CLOCK_MONOTONIC`, 120 quadros, `-O2`, uma thread e 320×240. Ele mede `game_frame`, `cabin_render`, `app_describe` (proxy do trabalho de texto; não existe renderer de fonte no PC), cópia integral do framebuffer e `audio_render`. Os tempos variam com CPU, compilador e carga do sistema.

## Medição no PC

Medição de referência desta entrega, no ambiente disponível nesta execução:

| Etapa | Antes (ms/quadro) | Depois (ms/quadro) |
|---|---:|---:|
| `game_frame` | 0,004 | 0,004 |
| `cabin_render` | 44,145 | 42,876 |
| texto (`app_describe`) | 0,009 | 0,007 |
| cópia do framebuffer | abaixo de 0,001 | abaixo de 0,001 |
| áudio (`audio_render`) | 0,007 | 0,008 |
| **Total medido** | **44,164** | **42,895** |

Não foi mantida nenhuma otimização de renderização nesta entrega: uma tentativa de pré-calcular os raios e simplificar a interseção foi medida e ficou mais lenta (aprox. 46,95 ms contra 44,15 ms naquela execução comparativa), então foi revertida conforme o critério solicitado. Assim, as colunas “antes” e “depois” são duas execuções da mesma versão final, não uma melhoria de código; a diferença é variação de medição/carga. Os valores são uma linha de base, não uma promessa de desempenho universal. A medição antiga de aproximadamente 26 ms citada no estado anterior não foi reproduzida de forma consistente neste ambiente.

## Xbox 360 / libXenon

- `Makefile.xenon` usa `DEVKITXENON`, `xenon-gcc`, `xenon-objcopy` (disponibilidade validada pelo workflow) e `$(DEVKITXENON)/lib/xenon/app.lds`.
- `.github/workflows/build.yml` compila na imagem `free60/libxenon:latest`, verifica o cabeçalho com `llvm-readelf` (ELF32, big endian, PowerPC) e publica `xenon.elf` no ramo `binario-sinal-perdido-xbox`. O ELF é produzido pelo compilador PowerPC; não é renomeado de outro formato.
- O framebuffer do jogo continua em 320×240. Não foi alterada a resolução nem aplicada ampliação de baixa resolução, pois isso mudaria a aparência e exigiria aprovação.
- O workflow ainda precisa ser executado no GitHub para confirmar a imagem, os caminhos do devkit, o linker script e as ferramentas disponíveis. Não foi possível produzir nem verificar um `xenon.elf` neste ambiente.
- `platform_xenon.c` não implementa ainda a apresentação de vídeo, leitura real do gamepad, envio ao driver de áudio ou persistência. Não há `fopen`, `fprintf(stderr)` nem acesso a arquivos nesse caminho de código.

## Otimizações e aparência

O benchmark separado foi adicionado em `tools/benchmark.c`. Nenhuma mudança visual foi feita. Nenhuma redução de resolução, alteração de iluminação/sombra, geometria, texto, áudio, regra do jogo ou conteúdo de `data.js` foi aplicada. A tentativa de otimização que não melhorou o tempo foi descartada.

## Estrutura

- `src/game.c/.h`: regras, rádio, casos, mapa e progresso.
- `src/cabin.c/.h`: cabine 3D por software, colisão e mira.
- `src/route.c/.h`: rotas Dijkstra.
- `src/audio.c/.h`, `src/audio_out.c/.h`: síntese e reamostragem.
- `src/input.c/.h`: abstração de entrada.
- `src/app.c/.h`: camada portável.
- `src/platform_pc.c`: runner de demonstração para PC.
- `src/platform_xenon.c`: esqueleto de integração libXenon, ainda com stubs.
- `src/data_gen.c/.h`: dados gerados de `data/data.js`.
- `tests/test_logic.c`: testes de lógica e renderização.

## Não verificado no console

1. Compilação real com `xenon-gcc` e compatibilidade de `app.lds` com a imagem do container.
2. Execução do ELF em Xbox 360 real ou emulador.
3. FPS, tempo de quadro, memória e estabilidade a 60 Hz. **60 FPS não foi medido e não é afirmado.**
4. Inicialização e formato da superfície de vídeo, mosaico 32×32 e ampliação final.
5. Leitura do controle, áudio no driver e temporização/sincronização dos buffers.
6. Salvamento: o console não tem sistema de arquivos neste projeto; persistência permanece stub e o progresso não sobrevive ao desligamento.
7. Texto no console: `app_describe()` fornece texto, mas a integração de fonte/painel não está implementada neste porte.

## Riscos e limitações

- O gargalo é `cabin_render`, que custa cerca de 52,6 ms/quadro nesta medição PC. Está muito acima do orçamento de 16,67 ms para 60 FPS, mesmo antes de considerar a diferença de CPU do Xbox 360.
- O renderizador faz interseção de raios com caixas por pixel. Uma aceleração mais agressiva precisa ser validada com comparação de imagem e benchmark; rasterização, iluminação diferente ou renderização em 160×120 podem mudar a aparência.
- A plataforma Xbox permanece incompleta; os arquivos de build adicionados não substituem os TODOs de hardware.

## Controles previstos

| Ação | Controle |
|---|---|
| Andar / olhar | Analógicos esquerdo / direito |
| Interagir | A |
| Voltar / fechar | B |
| Pistas / mapa | X / Y |
| Cartilha / menu | LB / Start |
| Seleção no rádio | Direcional ou analógico; A confirma |
