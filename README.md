# INTERVALO

Visual novel de mistério em C99, em português do Brasil. Uma investigação de morte numa escola
particular de Serra Alta (MG), durante a semana de provas finais, contada pela rádio do colégio.

Toda a história, personagens, textos e cenários são originais deste projeto.

## Estado atual

- **Pronto:** motor completo (roteiro, pistas, relações, relógio de intervalo, caderno, histórico,
  galeria, pausa), áudio sintetizado, e o **capítulo 1 completo** como fatia de validação.
- **Não feito ainda:** capítulos 2 a 8, os três finais principais, os finais alternativos e os
  diálogos secundários. Ver `BIBLIA.md` (cronograma) e `TEST_REPORT.md` (contagens reais).
- **Xbox 360:** o núcleo é portável, mas **não há build para o console nesta entrega**. Ver
  `BUILD_XBOX360.md`.

## Como jogar (PC)

Requer gcc ou clang, make e cabeçalhos do X11 (`libx11-dev`). O som sai por `aplay` se estiver
instalado; ver "Áudio" abaixo.

```sh
make                 # compila build/intervalo
./build/intervalo    # abre a janela (320x200 ampliado 3x)
make test            # testes, roteiro, partidas automáticas, capturas e áudio
make sanitize        # testes com ASan e UBSan
```

| Ação | Teclado |
|---|---|
| Mover no menu e escolher | W/S ou setas |
| Confirmar, avançar texto | E, Enter ou Espaço |
| Acelerar a digitação | Shift ou Ctrl (segurado) |
| Voltar, pausa | Esc ou Backspace |
| Caderno de pistas | N |
| Histórico de falas | L |
| Galeria de personagens | G |

No caderno, E marca uma pista e E numa segunda pista liga as duas (E de novo desfaz a ligação).

## Como o roteiro funciona

O roteiro fica em `script/*.vn`, em texto simples. `tools/gen_script.py` converte esses arquivos
em `src/script_data.c` (bytes UTF-8 embutidos no binário), então o jogo não lê arquivos em
tempo de execução.

```
:rotulo                                     destino de desvio
nome: fala                                  fala (bento, lia, aline, reginaldo, solange, tonico, gabriel)
> texto                                     narração
@fundo radio                                cenário
@mostrar lia neutra cen                     sprite (expressão e posição)
@pista id | título | texto | fonte | horário | conflito
@rel aline -1                               relação de confiança (0 a 4)
@marca flag   /  @desmarca flag             marcadores
@se rel_aline>=2 rotulo                     desvio condicional
@escolha  /  - texto | rótulo | condição    menu de escolhas
@visitas  /  + texto | rótulo | minutos | condição   menu de visitas (gasta tempo do intervalo)
@som vinheta|sino|clique|estatica|hum_on|hum_off
@fim_capitulo título | corpo
```

Limites verificados pelo analisador: falas com até 4 linhas, textos de opção com até 36
caracteres, títulos de pista com até 30 e somente Latin-1 (a fonte não desenha outros símbolos).

## Estrutura

```
src/gfx.*          primitivas de desenho e UTF-8
src/font_data.c    fonte 6x12 Latin-1 gerada por tools/gen_font.py (Liberation Mono, SIL OFL)
src/text.*         quebra de linha e digitação progressiva
src/chars.*        fichas, expressões e posições
src/scenes.*       cenários e sprites desenhados por código (sem imagens externas)
src/audio.*        síntese de PCM 22050 Hz mono s16 (sino, clique, estática, vinheta, zumbido)
src/script.*       carregador do roteiro e tabelas de execução
src/game.*         estado, relógio, relações, pistas e máquina de telas
src/ui.c           desenho de todas as telas
src/platform.h     interface de plataforma (única parte específica de sistema)
src/platform_x11.c backend X11 e saída de áudio por pipe
src/main.c         janela e modos de verificação
tools/             gen_font.py, gen_script.py, check_script.py
tests/test_core.c  testes do núcleo (sem X11)
script/            capítulos em .vn
```

O núcleo (tudo menos `platform_x11.c` e `main.c`) não usa X11, arquivos, rede nem alocação
dinâmica.

## Áudio

O motor sintetiza os sons em memória. A janela envia o PCM para o comando indicado em
`INTERVALO_AUDIO_CMD` (padrão: `aplay -q -t raw -f S16_LE -r 22050 -c 1`). Para desligar o som,
exporte `INTERVALO_AUDIO_CMD=""`. Para ver o fluxo sem alto-falante, use
`INTERVALO_AUDIO_CMD="cat > pcm.raw"`.

`./build/intervalo --export-audio audio.wav` gera 10 segundos de demonstração.
Neste ambiente de desenvolvimento não há placa de som, então o áudio foi verificado pelo WAV e
pelo fluxo de bytes, não por escuta.

## Verificação sem janela

```sh
./build/intervalo --info                       resumo do roteiro
./build/intervalo --autoplay 7                 joga o capítulo com o autopiloto
./build/intervalo --snapshot tela.ppm escolha  salva uma tela (titulo, historia, escolha,
                                               visitas, caderno, log, galeria)
```

## Licença do texto e dos dados

Código e roteiro: de autoria deste projeto. Fonte de bitmap gerada a partir da Liberation Mono,
distribuída sob SIL Open Font License.
