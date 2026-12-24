# Relatório de testes

Ambiente: Ubuntu 24.04, gcc 13.3, X11 e Xvfb, CPU Intel Xeon de um núcleo. Sem Xbox 360.

## Compilação

| Comando | Resultado |
|---|---|
| `make` (C99, `-Wall -Wextra -Wpedantic -Wshadow`) | PASS, sem avisos |
| `make test` | PASS |
| `make sanitize` (ASan + UBSan + LeakSanitizer) | PASS, sem erros |
| Execução do binário X11 sob Xvfb por 6 s | PASS, sem travamento (saída por timeout) |
| Execução do binário sem DISPLAY | PASS, mensagem de erro e código 1 |

## Testes automatizados (`tests/test_core.c`)

| Grupo | Resultado | O que cobre |
|---|---|---|
| Fonte | PASS | largura de texto e desenho de glifo |
| Renderização | PASS | z-buffer (mais próximo vence), triângulo atrás da câmera descartado, recorte no plano próximo |
| Colisão e porta | PASS | porta fechada bloqueia, aberta libera o vão, árvore empurra o jogador, centro exato do tronco |
| Mundo determinístico | PASS | mesma semente gera a mesma floresta; limite de 800 árvores |
| Progressão narrativa | PASS | prancheta, gerador, lamparina dependente de energia, rádio, caderno, escada com transição, saída da torre |
| Eventos de terror | PASS | pegadas perto da cabana; porta se abre sozinha só fora do campo de visão; eco de rádio após a torre; silhueta sempre a mais de 16 m da cabana; chamado final só no horário |
| Finais | PASS | final de amanhecer (opção 2); tempo esgotado (06h); descer ao caminhão (opção 1) |
| Determinismo | PASS | mesma entrada e semente geram mesmo estado |
| Áudio | PASS | o motor produz energia e o estado de voz é válido |
| Estabilidade | PASS | 12 000 quadros com entrada aleatória, sem erros de memória ou valores inválidos |

Saída completa em `docs/screenshots/test_output.txt`.

## Execuções de verificação

- `--run 3000`: 3000 quadros com entrada aleatória, sem falhas (`relogio=22:24`).
- Capturas: menu, exterior (1512 triângulos desenhados), cabana (1336), torre (916), mapa.
  Veja `docs/screenshots/`.
- Áudio: 20 s exportados em WAV, pico em 12796/32767, sem clipping, níveis RMS entre 1268 e 2969.

## Desempenho

Medido apenas neste desktop: cerca de 3,4 ms por quadro, incluindo atualização, renderização
e pós-processamento, a 320×200. Não é o desempenho do Xbox 360. Ver `PORTING_NOTES.md`.

## Não testado

- Build para Xbox 360 e execução em console: não realizados. Não há SDK libXenon no ambiente.
- Saída de áudio em tempo real: não há dispositivo de som neste ambiente. O áudio é testado
  como geração de PCM e exportação em WAV, não como reprodução.
- Experiência de jogo com pessoas: não há playtest. As escolhas de ritmo e de susto são
  projeto, não medição.
- Controle de gamepad: não implementado.
