# Relatório de testes

Ambiente: Ubuntu 24.04, gcc 13.3, GNU Make 4.3, servidor X virtual (Xvfb). Sem placa de som.
Sem SDK do Xbox 360 e sem console.

Saídas completas: `docs/test_output.txt` e `docs/sanitize_output.txt`.

## Compilação

| Comando | Resultado |
|---|---|
| `make` (C99, `-Wall -Wextra -Wpedantic -Wshadow`) | PASS, sem avisos |
| `make test` | PASS (código de saída 0) |
| `make sanitize` (ASan + UBSan + LeakSanitizer) | PASS, 40/40 |

## Testes do núcleo (`tests/test_core.c`)

40 verificações, todas passando. Cobrem: UTF-8 (acentos), quebra de linha, fonte (glifos,
espaço, ç), áudio (silêncio, sino, zumbido, som na abertura do capítulo), erros do roteiro com
número da linha, condições de relação e de marcador, roteiro real carregado, 40 sementes
chegando ao fim do capítulo, determinismo da partida, renderização de todas as telas, e
visita sem tempo recusada.

## Verificador do roteiro (`tools/check_script.py`)

Capítulo 1 (`cap1_intervalo.vn`):

- Falas e narrações (contagem real): **81** (Aline 11, Bento 10, Lívia 9, Reginaldo 9,
  Solange 7, Tonico 7, Gabriel 3).
- Falas repetidas palavra por palavra: nenhuma. Falas quase iguais (similaridade ≥ 0,9): nenhuma.
- Rótulos usados e definidos: todos.
- Pistas: 8, todas com conflito apontando para uma pista existente.
- Caminhos por interrogatório: 5, 4, 4 e 4. Cada caminho termina em pista ou mudança de relação.
- Alcance: todos os rótulos, pistas e o fim do capítulo são alcançáveis a partir de `inicio`.
- Caracteres fora do Latin-1: nenhum.

Verificação negativa: uma cópia do roteiro com rótulo inexistente e fala duplicada foi reprovada
pelo verificador (código de saída 1), com as causas listadas.

## Partidas automáticas

- `--autoplay` com sementes 1 a 8: todas chegam ao fim do capítulo, com 410 a 526 quadros cada e
  de 43 a 49 falas lidas.
- Mesma semente, mesma partida (verificado no teste de determinismo).

## Janela e áudio (X virtual)

- A janela abre, roda por 4 s e encerra limpa pelo tempo limite. Código 124, esperado.
- O áudio chegou ao comando de saída: 174.692 bytes em cerca de 4 s, no formato
  22050 Hz, mono, 16 bits. A tela de título não toca nada, então o pico zero nesse trecho é
  esperado.
- Sem `DISPLAY`: mensagem clara e código 1, sem travar.
- `--export-audio`: WAV de 10 s, 22050 Hz, 16 bits, mono, pico 17.103 de 32.767.

## Capturas

Seis telas em `docs/screenshots/`: título, história (com sprite e caixa de texto), menu de
visitas, caderno de pistas, galeria e histórico de falas.

## Contagens frente ao briefing

| Item do briefing | Meta | Feito nesta entrega |
|---|---|---|
| Linhas de diálogo no total | 3.000 | 81 (capítulo 1) |
| Linhas por capítulo | 350 a 450 | 81 (capítulo 1) |
| Linhas por personagem principal | 120 | 3 a 11 (só no capítulo 1) |
| Diálogos secundários de corredor, cantina e ônibus | 600 | 0 separados (há 3 falas de Gabriel no corredor) |
| Capítulos | 8 | 1 |
| Caminhos por interrogatório | 4 ou mais | 4 a 5 (capítulo 1) |
| Pistas com conflito | todas | 8 de 8 |
| Relação em 5 níveis | sim | sim (0 a 4) |
| Relógio de intervalo de 15 min | sim | sim |
| Caderno, histórico, galeria, menu | sim | sim |
| Três finais principais e alternativos | sim | não |
| Finais alcançáveis | todos | não aplicável ainda (sem finais) |
| Som | sim | sim, sintetizado (sino, clique, estática, vinheta, zumbido) |

O briefing pede capítulos um de cada vez e a validação do tom no capítulo 1, antes dos demais.
Esta entrega cumpre essa etapa. Os números acima são os reais, não estimativas.

## Não testado

- **Som pelo alto-falante.** Não há placa de som neste ambiente. O som foi verificado por
  geração, WAV e fluxo de bytes.
- **Xbox 360.** Nenhum build, nenhuma execução em hardware. Ver `BUILD_XBOX360.md`.
- **Experiência com pessoas.** Não houve playtest. O ritmo e a tensão são projeto, não medição.
- **Capítulos 2 a 8, finais e diálogos secundários.** Não feitos.
