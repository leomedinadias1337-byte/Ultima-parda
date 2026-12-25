# Organizacao do mapa — Plantao Noturno

## Area 1: recepcao original

O nucleo do mapa e `Hospital Night Waiting Room`: recepcao com balcão, janela de atendimento, painel fixo CALL 08, pedestal de senha, 14 assentos, relogio, vending machine, quadro de avisos, luminarias, entrada e abertura escura. A escala do recurso original e mantida em metros.

O jogador inicia proximo a entrada principal, olhando para o balcao. A circulacao principal passa pelo centro da sala; os bancos, o balcao e os moveis laterais sao tratados como obstaculos para a movimentacao.

## Area 2: corredor

A abertura escura original e mantida como passagem, mas o painel de fundo que fechava visualmente o vao foi removido da geometria integrada. A extensao procedural continua o corredor em largura e altura coerentes, com paredes, teto, luminarias, frisos e porta no fundo.

## Area 3: sala de observacao

Uma porta lateral conecta o corredor a uma sala procedural de observacao. Ela contem maca, cabeceira, mesa/armario, monitor, suporte de soro e painel de energia. Os obstaculos do leito e do armario estao incluidos na colisao.

## Progressao

1. Examinar o painel/pedestal de senha.
2. Examinar a ficha/prontuario proximo ao balcao.
3. Avancar pelo corredor; evento de aparicao no fundo.
4. Investigar a sala de observacao.
5. Restaurar a energia no painel do corredor.
6. Retornar ate a entrada principal e sair.

A progressao e sequencial; os textos do HUD indicam o objetivo atual. A lanterna pode ser ligada/desligada e consome bateria.
