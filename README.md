# SETE FRAGMENTOS — 14 dias de vigilância

**Gênero:** terror psicológico e investigação em primeira pessoa  
**Direção visual:** low-poly 3D com iluminação noturna ajustada  
**Código:** C99, renderizador 3D por software  
**Build local:** Linux/X11  
**Port planejado:** Xbox 360 homebrew via libXenon

> Esta revisão substitui a antiga busca por sete fragmentos por uma campanha linear de investigação. A versão desktop compila e passa pelos testes descritos em `TEST_REPORT.md`. O executável Xbox 360 ainda não foi produzido nem validado neste ambiente: não há `DEVKITXENON`/`xenon-gcc` disponível.

## Campanha

O protagonista é contratado para passar **14 dias** vigiando uma reserva florestal a partir de uma torre. O trabalho é registrar ocorrências, fotografar evidências e enviar um relatório por turno — não caçar cartas.

- A introdução é uma viagem jogável em primeira pessoa. O carro percorre a estrada sinuosa desde longe, chega inteiro à torre e fica estacionado; não há pane nem acidente forçado.
- A torre é a base entre os dias. Cada turno libera somente uma área nova.
- A campanha tem **40 documentos**, em ordem cronológica: três por dia nos dez primeiros dias, dois por dia nos dias 11–13 e quatro no último dia.
- Para concluir um dia, é obrigatório ler todos os documentos daquele setor, fotografar a evidência e voltar à torre para entregar o relatório. Documentos de dias futuros não podem ser coletados antes.
- O mapa tem 14 áreas obrigatórias, a torre e um mirante opcional. Os nomes só aparecem após visitar cada local; os demais permanecem como `?`.
- Os símbolos de documentos aparecem no mapa apenas quando o jogador está próximo do documento ativo. Dez sepulturas opcionais têm epitáfios e trilhas próprias.
- O terror é psicológico: registros contraditórios, rádio, pegadas, objetos deslocados, áreas interditadas e a descoberta gradual de um encobrimento humano. A cabana também esconde uma fotografia macabra opcional, revelada pelo flash. Não há Slenderman.
- No 14º dia, após os quatro documentos e a fotografia da evidência, o flash revela um homem comum de casaco de campo. Ele inicia a perseguição; o jogador precisa alcançar a torre.
- O HUD persistente exibe somente o objetivo atual. Mensagens e pensamentos em primeira pessoa do protagonista aparecem temporariamente.

O terreno cobre aproximadamente **860 × 920 unidades internas** (x de -430 a 430; z de -420 a 500), cerca de três vezes a área da versão anterior. A rede de estradas e trilhas possui trechos curvos e ramificações para os setores e sepulturas. A distribuição de árvores é determinística e mais densa, com clareiras reservadas para os pontos investigáveis. Cada setor revela uma pista ambiental própria quando é visitado.

## Controles — PC

| Tecla | Ação |
|---|---|
| W / S | Andar; a viagem inicial do carro segue a rota automaticamente |
| A / D | Deslocamento lateral a pé; corrigir a direção do carro |
| Mouse / setas | Olhar / girar a câmera |
| E | Examinar, pegar documentos, abrir a torre e enviar relatório |
| R | Fotografar a evidência (somente após ler os documentos do dia) |
| F | Ligar/desligar a lanterna |
| Shift | Correr |
| Ctrl | Agachar |
| M | Abrir/fechar o mapa em tela cheia |
| J | Abrir/fechar o diário |
| Esc | Pausar / fechar telas |

## Controles — Xbox 360 (mapeamento do backend)

| Controle | Ação |
|---|---|
| Analógico esquerdo | Movimento / correção da direção do carro |
| Analógico direito | Câmera |
| A | Interagir / examinar |
| B | Agachar / cancelar |
| X | Lanterna |
| Y | Mapa em tela cheia |
| LB | Fotografar |
| RB | Alternar 320×200 (desempenho) / 640×400 (qualidade) |
| RT | Correr |
| Start | Pausar |
| Back | Diário |

## Build desktop

Dependências: GCC ou Clang, `make`, X11 headers e biblioteca X11.

```sh
make
make test
make sanitize
./build/sete_fragmentos
```

Snapshots sem abrir janela:

```sh
./build/sete_fragmentos --snapshot-menu previews/menu.ppm
./build/sete_fragmentos --snapshot-map previews/map.ppm
./build/sete_fragmentos --snapshot-forest previews/forest.ppm
./build/sete_fragmentos --snapshot-tower previews/tower.ppm
./build/sete_fragmentos --snapshot-cabin-inside previews/cabin-interior.ppm
./build/sete_fragmentos --snapshot-grave previews/grave.ppm
./build/sete_fragmentos --snapshot-drive previews/drive.ppm
./build/sete_fragmentos --snapshot-chase previews/chase.ppm
```

A resolução lógica do jogo é 320×200; o backend desktop amplia a janela preservando o aspecto retrô. Os previews em `previews/` são capturas PPM/PNG geradas pelo próprio renderizador. O projeto não baixa arquivos durante a execução.

## Modelos 3D

O loader aceita OBJ triangulado simples (`v`, `f` e `usemtl`). Os modelos low-poly incluídos têm versões embutidas em `src/engine/models_builtin.c` para funcionar quando o console não puder acessar `assets/models/`. Não há animação esquelética, texturas UV ou materiais PBR. GLB/GLTF e FBX devem ser convertidos no Blender para OBJ triangulado antes de serem usados pelo loader atual.

## Xbox 360 / libXenon

Leia [`docs/PORT_XBOX360.md`](docs/PORT_XBOX360.md) e [`CLAUDE_PORTING.md`](CLAUDE_PORTING.md).

Com devkitXenon/libXenon instalado:

```sh
export DEVKITXENON=/usr/local/xenon
export PATH="$PATH:$DEVKITXENON/bin:$DEVKITXENON/usr/bin"
make xenon
```

O alvo espera gerar `build/xenon/sete_fragmentos.elf32`. O backend Xenon ainda precisa ser compilado com uma instalação concreta de libXenon e testado em framebuffer e controle reais. A meta inicial de produção é **30 FPS estáveis**. 60 FPS é uma meta posterior e só será considerada se p95/p99 de frame time comprovarem margem suficiente em hardware real. Nenhuma taxa de quadros foi medida em Xbox 360 nesta entrega.

## Áudio inicial

O pacote de produção inclui quatro trilhas instrumentais procedurais autorais e três efeitos WAV de pré-produção em `assets/audio/`. Elas ainda não são reproduzidas pelo executável; confira `docs/DESIGN_DE_AUDIO.md`.

## Limitações conhecidas

- Arte 3D low-poly sem texturas realistas; esta é uma revisão jogável do código, não um lançamento comercial final.
- Não há áudio/voz gravados; os diálogos são apresentados como texto temporário.
- Não há salvamento persistente entre sessões nesta revisão.
- O renderer é CPU/software. 60 FPS é uma meta de apresentação, não uma garantia de desempenho.
- A build Xbox 360 ainda não foi compilada ou testada em hardware neste ambiente.
- Esta entrega atualiza o projeto C desktop/Xbox; não é a conversão HTML5 para celular.

## Estrutura

```text
src/main.c
src/engine/       # campanha, mundo, modelos, renderizador e fonte
src/platform/     # X11 e backend Xenon
assets/models/    # malhas OBJ
previews/         # capturas geradas pelo renderizador
 tests/test_game.c
Makefile
Makefile.xenon
README.md
TEST_REPORT.md
```
