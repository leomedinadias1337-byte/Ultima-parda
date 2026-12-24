# Testes

## PC (Linux, gcc 13, 2 vCPUs a 2,1 GHz)
| Verificacao | Resultado |
|---|---|
| `make` (-Wall -Wextra -Wpedantic) | sem avisos |
| `make test`: 19 itens, 1 jogador (400 partidas), 2 jogadores (200 partidas, camera corta entre jogadores), final, olhar para os lados, tela preta ao atirar em si mesmo, som | PASS |
| `make sanitize` (ASan/UBSan, deteccao de vazamento) | PASS |
| `--self-test` | PASS |
| `--audio`: 9 efeitos, WAV de 12,7 s, 22050 Hz 16 bits mono, picos entre 5825 e 23437 (sem corte) | gerado; nao ouvido |
| `--snapshot`: luminancia media 46,7 (projeto original) para 36,2 na versao anterior (-22%); fish eye e bloom removidos nesta versao | nao reavaliado |
| `--bench 300`, 640x400 internos | cerca de 11 a 19 ms por quadro (50 a 90 quadros por segundo) |
| `--bench 300`, 960x600 internos | cerca de 40 ms por quadro (25 quadros por segundo) |
| Visao do jogador 2, final, itens novos | imagens revisadas na versao anterior |

Os tempos acima sao de um PC virtual, nao do Xbox 360. Ver docs/PORT_XBOX360.md.

## Xbox 360 (libXenon)
| Verificacao | Resultado |
|---|---|
| `make -f Makefile.xenon` (xenon-gcc, DEVKITXENON) | NAO COMPILADO: sem toolchain aqui (docker sem daemon, sem DEVKITXENON) |
| `xenon.elf` / ELF PowerPC | NAO VERIFICADO |
| Controle, botao do meio, menu do console | NAO TESTADO |
| Som | NAO LIGADO (gerado, sem saida) |
| FPS no console | NAO MEDIDO |
