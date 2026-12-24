# TURNO DA CINZA — estado de bugs após Etapa Cabana e Mapa

## Corrigido nesta etapa

1. **Texto indevido durante o jogo:** removidas mensagens de progressão, HUD, estado da lanterna, instruções e prompts textuais das cenas. O fluxo de renderização agora chama `renderer_text` somente no menu inicial e na tela MAPA.
2. **Tela de controles textual:** a opção CONTROLES foi preservada no menu inicial; sua tela agora é apenas gráfica e não contém rótulos ou legendas.
3. **Pausa e encerramento com texto:** as sobreposições dessas telas não desenham texto.
4. **Mapa parcial:** criado mapa dedicado com estrada, cabana, torre e posição atual do jogador. Os rótulos são curtos e em fonte pixel.
5. **Mapa não pausava o mundo completamente:** relógios, temporizador da ameaça, movimento e interação ficam suspensos enquanto o mapa está aberto.
6. **Teclas do mapa:** M alterna abrir/fechar; Y abre pelo controle e B fecha. Fechar o mapa não aciona a pausa.
7. **Cabana simplificada:** adicionados volumes de tábuas de madeira com variação de tom, vigas, cobertura em duas águas, moldura de janela, porta aberta com dobradiças e objetos de interior.
8. **Câmera encostando nas paredes:** movimento dentro da cabana é limitado ao espaço útil, com limites testados nos quatro lados.
9. **Objetos próximos à parede traseira:** prateleira recuada para não atravessar o plano da parede. Cadeira reposicionada ao lado da mesa, sem sobreposição com as pernas da mesa.
10. **Lanterna omnidirecional:** substituída por spot estreito, centrado com a direção da câmera e alcance curto.

## Pendências conhecidas

- **Xbox 360 não validado:** não foi executado build LibXenon nem teste em console via XeLL. Não declarar execução no hardware.
- **Áudio Xbox:** `platform_audio_write()` continua stub até existir uma API de saída verificada no SDK disponível.
- **Qualidade dos assets:** geometria procedural low-poly; a cabana está mais legível e organizada, mas não usa modelos externos nem texturas de madeira fotográficas.
- **Colisão de mobiliário:** limites da câmera impedem atravessar as paredes da cabana, mas esta etapa não implementa colisão individual completa para cada peça de mobília.
