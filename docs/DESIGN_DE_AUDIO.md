# Design de áudio — Sete Fragmentos

## Direção sonora

O som deve criar a sensação de estar sozinho em uma reserva enorme, com sinais de vida fora do campo de visão. Música baixa, com espaço para vento, rádio, madeira, passos, água e silêncio. Não usar trilha contínua alta; a tensão cresce por camadas e por eventos.

## Trilha sonora original já criada neste pacote

As quatro faixas são composições sintéticas procedurais feitas para Sete Fragmentos. Não contêm samples de Fears to Fathom nem de outros jogos. São protótipos de pré-produção, sem voz, em WAV mono 22.050 Hz, PCM 16-bit, pensados para loop.

| Arquivo | Clima | Uso proposto |
|---|---|---|
| `music/01_torre_rotina.wav` | Drone morno, ruído mecânico discreto | Torre e rotina inicial |
| `music/02_floresta_suspeita.wav` | Vento, folhas e dissonância muito sutil | Exploração e dias intermediários |
| `music/03_radio_fragmentado.wav` | Ruído filtrado e portadora instável | Chamadas e falhas do rádio |
| `music/04_perseguicao_final.wav` | Pulso grave, camadas crescentes | Perseguição do Dia 14 |

### Efeitos protótipos

- `sfx/vento_torre_loop.wav` — cama ambiente em loop.
- `sfx/interferencia_radio.wav` — interferência curta, não loopada.
- `sfx/galho_quebrando.wav` — impacto/galho distante.

## Design do áudio por sistema

### Rádio

- Abrir: clique físico curto + ruído de squelch.
- Sintonia: ruído de banda limitada e pequenas falhas.
- Voz: faixa de 250 Hz–3,5 kHz com compressão moderada para inteligibilidade.
- Encerrar: ruído curto e corte seco, não fade musical.
- O rádio deve ter posição aparente na torre, mas não deve depender de áudio 3D complexo na primeira versão.

### Ambiente por setor

- Torre: vento filtrado na estrutura, vibração metálica, madeira trabalhando.
- Floresta: vento em copa, folhas, insetos muito distantes, ocasional galho.
- Água: corrente baixa no riacho, água parada/lenta no lago.
- Vila: madeira, lona e objetos soltos ao vento; quase nenhum animal.
- Instalações: hum elétrico, ventilação, tubos e goteira.
- Antena: vento aberto, metal vibrando e interferência de rádio.

### Voz e diálogo

Primeiro fechar texto e eventos. Depois gravar cada fala em arquivo individual, manter legenda sincronizada e normalizar loudness. Nenhuma fala deve sobrepor a leitura de documento ou uma instrução crítica. Ter uma mix alternativa mono.

## Plano técnico de integração

1. Criar um teste isolado de reprodução PCM no desktop.
2. Criar um teste mínimo no libXenon: tocar PCM curto, interromper, reiniciar, ajustar volume e encerrar sem leak.
3. Se a camada escolhida suportar streaming, usar buffers duplos e ler a próxima janela fora do thread de render.
4. Se não suportar streaming de forma estável, converter as camas ambientes para loops curtos e efeitos para PCM pequeno; não carregar quatro faixas completas em memória.
5. Abstrair eventos do jogo (`AUDIO_RADIO_OPEN`, `AUDIO_RADIO_STATIC`, `AUDIO_AMBIENCE_FOREST`, `AUDIO_CHASE_START`) da API da plataforma.
6. Medir áudio junto com renderização e workers; não assumir que o decoder XMA ou XAudio2 estará disponível em libXenon. XMA é parte do caminho de áudio do Xbox 360, mas a sua integração depende de APIs e toolchain que não estão presentes neste projeto homebrew.

## Mixagem e regras

- Música sempre abaixo de falas, evidências e alertas.
- Fade de 1,5–3 s para troca de trilha; corte rápido só para susto intencional.
- Não tocar mais de uma cama musical simultaneamente.
- Interferência não deve mascarar instruções de rádio.
- Picos de efeitos não devem estourar o master; limitar e conferir com fones e TV.
- Loops precisam ser testados no ponto de emenda e em repetição prolongada.

## Geração e licença

O script `tools/generate_audio.py` recria todas as faixas e efeitos com síntese e ruído determinístico usando NumPy. O material é original deste projeto; os arquivos WAV são protótipos e podem ser substituídos por gravações finais autorais durante a produção.

**Estado:** assets gerados; integração de playback ainda pendente. Nenhum som toca no executável atual.
