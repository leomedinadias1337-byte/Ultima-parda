# SINAL PERDIDO — atendimentos da campanha

A campanha tem dez ocorrências e uma ligação final. Cada uma possui três ou quatro etapas. Em todas as etapas há duas respostas possíveis e uma opção para consultar Cris; cada alternativa tem uma reação própria. As decisões são definitivas.

| Ordem | Ocorrência | Pessoa | Pista / função na trama |
|---:|---|---|---|
| 1 | Arquivo Municipal | Rafael | Fita ARQUIVO 04 com o nome da Rádio Horizonte. |
| 2 | Terminal Rodoviário | Daniel | Voz antiga reproduz mensagens falsas e sabe seu nome. |
| 3 | Cinema Municipal | Júlia | Projeção exibe “O arquivo nunca foi apagado”. |
| 4 | Estufa Municipal | Bela | Crachá de Manutenção de Transmissão, número 04 e inicial A. |
| 5 | Farol | Artur | Frequência antiga e frase “O quarto número continua faltando”. |
| 6 | Depósito de Gravações | Dora | Fita de emergência de dezessete anos antes, chamada interrompida e referência a Álvaro. |
| 7 | Estacionamento do Mercado | Caio | Pede chave de fenda para forçar um carro; Cris orienta uma alternativa segura e ajuda a acionar apoio. |
| 8 | Planetário | Lucas | Registro CENTRAL_04 e frequência 98.7. |
| 9 | Pedágio da Rodovia | Sérgio | Van sem identificação e documento “Sistema de Restauração de Frequência”. |
| 10 | Hospital Desativado | Miguel | Protocolo 04-17, registros de Helena e Álvaro, voz da mãe de Cris. |
| 11 | Linha Interna | Augusto Neri | O Restaurador explica a ligação interrompida, confessa ter espalhado as pistas e revela a fita final. |

Os JSON antigos em `data/dialogos/` são material legado e não são importados pelo motor da campanha atual.

## Ritmo

- A chamada seguinte não começa imediatamente quando o personagem se despede.
- Cada atendimento termina com uma reação narrativa e uma saída da ligação.
- Em seguida, Mara e Cris têm dez falas de interlúdio (oito segundos por fala, aproximadamente 1 minuto e 20 segundos).
- O jogador pode avançar as falas com E, mas não pode iniciar a próxima chamada antes de terminar o interlúdio.
- Após o interlúdio há uma pausa curta e só então toca a próxima chamada.

## Consulta à Cris

Cada etapa oferece uma opção “Consultar Cris”. Ao escolhê-la, o jogo exibe uma orientação própria daquela etapa. A consulta não altera a etapa nem consome a resposta final. Ao retornar, a opção de consulta desaparece e o cronômetro restante volta a correr. Cris pode lembrar algo, consultar o caderno ou dizer que não sabe.

## Consequências

Uma decisão errada na primeira etapa encerra a ocorrência sem solução. Erros posteriores reduzem a pontuação e, quando a etapa é crítica, custam uma vida. A pontuação acumulada, o número de falhas e as vidas determinam um dos três finais: Verdade Restaurada, Verdade Incompleta ou Sinal Perdido.
