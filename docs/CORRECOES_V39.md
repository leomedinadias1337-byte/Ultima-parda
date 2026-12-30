# Correções da base v39

## Correção da vista traseira

A seleção dos objetos da vista traseira podia derrubar o renderizador. O vetor `ROTULO` tinha somente os rótulos dos objetos da frente e das laterais, embora `OB_COUNT` também incluísse quatro objetos traseiros. Ao selecionar quadro, extintor, cadeira ou quadro elétrico, `draw_prompt()` passava um ponteiro nulo às rotinas de texto.

Correções aplicadas:

- adicionados os quatro rótulos que faltavam;
- validação do índice e dos ponteiros em `game_item_rect()`;
- validação de `G.target` em `game_target()`;
- validação de índices e da vista em `game_obj_visible()`;
- recuperação para `VIEW_FRENTE` quando o estado da vista está fora do intervalo;
- proteção das rotinas de texto contra strings nulas ou parâmetros inválidos;
- texto de diagnóstico correto para a vista traseira quando uma imagem opcional não está disponível.

## Carregamento de imagens

O ZIP v39 contém fundos e quadros de animação em RGB bruto dentro de `assets/xenon/`, mas o carregador desktop procurava somente versões PPM que não estavam presentes no pacote. O carregamento desktop agora tenta PPM primeiro e usa os RGB existentes como fallback. As seis vistas laterais/traseira também são carregadas de `assets/xenon/views/`.

Isso evita duplicar os fundos em PPM e permite testar a vista traseira com os próprios recursos já entregues.

## Testes

`make test` executado com sucesso:

- testes de lógica;
- testes de áudio;
- teste de inicialização;
- snapshots da cabine, rádio, mapa e seleções;
- snapshots de seleção dos quatro objetos da vista traseira.

As quatro seleções traseiras também foram executadas com AddressSanitizer e UndefinedBehaviorSanitizer, sem erro de memória ou comportamento indefinido.

## Campanha Mara e Cris

A arte/cenário original da v39 foi preservada, sem inserir uma nova cabine. A campanha foi integrada ao motor atual:

- dez ocorrências e uma chamada final, cada uma com três ou quatro etapas;
- duas respostas definitivas e uma opção de consulta à Cris em cada etapa;
- resposta própria para cada alternativa;
- consulta à Cris uma vez por etapa, sem consumir a decisão e com pausa do cronômetro;
- caderno de conhecimento atualizado;
- dez falas de Mara e Cris entre cada ocorrência, com cerca de 80 segundos de duração e avanço manual por E;
- nova chamada bloqueada até o fim da conversa e uma pausa curta depois dela;
- pontuação, falhas e vidas determinam três finais: Verdade Restaurada, Verdade Incompleta e Sinal Perdido.

O caso do estacionamento inclui Caio pedindo uma chave de fenda para forçar um carro. Cris orienta uma alternativa segura — guarita iluminada, assistência e polícia — em vez de ensinar a forçar a fechadura.

## Xbox 360

O código específico de Xbox foi preservado, mas não foi possível gerar o binário de console neste ambiente porque `xenon-gcc`/`DEVKITXENON` não estão disponíveis. A compilação e os testes locais foram realizados na versão desktop/X11.
