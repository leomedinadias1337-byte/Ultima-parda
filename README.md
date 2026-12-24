# TURNO DA CINZA

Aventura original de terror psicologico em primeira pessoa, escrita em C99 e preparada sobre o renderizador 3D por software do projeto recebido. A direcao de arte busca uma floresta remota, um posto de observacao, luzes isoladas e composicao cinematografica. A apresentacao evita HUD textual durante a exploracao: texto aparece apenas no menu inicial e no mapa. A historia, os personagens, os locais e os acontecimentos sao originais.

## Experiencia

O jogador chega a Reserva de Pedra Fria para cobrir um turno noturno. Uma caminhonete abandonada, uma cabana de servico, um radio, um gerador e uma torre de observacao conduzem a uma sequencia linear de investigacao. Uma presenca aparece apenas depois que a transmissao da torre e verificada.

### Progressao

1. Inspecionar a caminhonete e encontrar o bilhete de troca de turno.
2. Entrar na cabana e ouvir a transmissao do radio.
3. Ativar o gerador externo.
4. Subir a torre e verificar o radio de observacao.
5. Descer e voltar a caminhonete para deixar a reserva.

## Controles

| Acao | Teclado / mouse | Xbox 360 |
|---|---|---|
| Andar | W A S D | Analogico esquerdo |
| Olhar | Mouse / setas esquerda e direita (J: vertical) | Analogico direito |
| Interagir | E / Enter | A |
| Lanterna | F | X |
| Correr | Shift | LB |
| Abrir / fechar mapa | M | Y |
| Fechar mapa | B | B |
| Pausar / voltar | Esc / Q | Start |
| Recentralizar olhar | R | — |

## Arquitetura

- `src/main.c`: inicializacao, loop principal, limitador de quadros e utilitarios de snapshot/audio.
- `src/engine/engine.h`: tipos e API compartilhada.
- `src/engine/game.c`: movimentacao, estados, interacoes e progressao narrativa.
- `src/engine/world.c`: floresta, estrada, veiculo, cabana, gerador, torre e objetos 3D procedurais.
- `src/engine/renderer.c`: rasterizador por software, profundidade, iluminacao pontual e spot.
- `src/engine/audio.c`: efeitos sintetizados em memoria, incluindo vento, radio e passos.
- `src/platform/platform_x11.c`: entrada/saida desktop X11.
- `src/platform/platform_xenon.c`: entrada e framebuffer Xbox 360 via LibXenon.

## Preparacao de build

Desktop Linux/X11:

```sh
make
./build/turno_cinza
make test
make snapshot
./build/turno_cinza --snapshot-cabin-outside build/cabana_exterior.ppm
./build/turno_cinza --snapshot-cabin build/cabana_interior.ppm
./build/turno_cinza --snapshot-map build/mapa.ppm
```

Xbox 360 com ambiente LibXenon:

```sh
make -f Makefile.xenon
```

O projeto foi preparado para essa compilacao, mas **nao foi compilado nem executado nesta entrega**, conforme solicitado. Os backends X11 e Xbox ainda possuem `platform_audio_write()` como stub: o jogo gera PCM, mas a reproducao de audio nas plataformas nao foi implementada/validada.

## Limites conhecidos

- Geometria e materiais sao procedurais; nao ha modelos/texturas externos.
- O jogo usa colisao simplificada por volumes.
- A saida termina com uma sequencia curta e roteirizada de direcao em primeira pessoa; nao ha simulador de conducao livre.
- Audio ambiente e efeitos sao sintetizados; a saida nativa Xbox continua pendente.
- Nao ha save/load.


## Mapa e HUD

Durante a exploração, interação, pausa e encerramento não são desenhados textos, objetivos, dicas ou legendas. As únicas exceções são o menu inicial e a tela **MAPA**. Use **M** no teclado ou **Y** no controle para abrir o mapa; feche com **M** ou **B** (no controle, **B**). O mapa exibe a estrada, cabana, torre e a posição atual do jogador. O mundo e seus temporizadores ficam congelados enquanto o mapa estiver aberto.
