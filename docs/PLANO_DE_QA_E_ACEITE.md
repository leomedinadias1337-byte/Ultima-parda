# Plano de QA e critérios de aceite

## Testes de campanha

- Iniciar novo jogo, completar a viagem e chegar à torre.
- Em cada um dos 14 dias, verificar a ordem dos documentos, o bloqueio de documentos futuros, a foto e o relatório.
- Verificar que só o setor atual é obrigatório e que a campanha não permite saltar dias.
- Confirmar que os dez sepultamentos e o mirante são opcionais e não bloqueiam o final.
- Recomeçar após derrota e confirmar que não há estado residual indevido.
- Verificar todos os textos e mensagens com e sem controle.

## Testes de câmera e geometria

- Girar 360 graus em cada interior.
- Aproximar a câmera de paredes, portas, janelas, móveis e teto.
- Abrir/fechar portas e testar os limites da colisão.
- Verificar o terreno sob árvores, arbustos, cercas, rochas, veículo e estruturas.
- Testar câmera em ladeiras e junções de chunks.
- Inspecionar z-fighting, faces invertidas, buracos, objetos flutuantes e triângulos duplicados.

## Testes da perseguição

- Iniciar perseguição após a foto final, sem iniciar antes.
- Confirmar que o homem encara o protagonista e corre com velocidade consistente.
- Entrar no esconderijo e testar vários tempos de espera.
- Confirmar que o inimigo não vê através de paredes e não atravessa geometria.
- Sair e correr ao carro; validar o reaparecimento atrás do jogador.
- Confirmar que a câmera retorna ao controle e a interação com a porta do carro funciona.
- Testar rota de fuga com frame time máximo.

## Testes de performance em Xbox

- Usar cenas determinísticas e o mesmo percurso.
- Capturar 300 frames por cenário após aquecimento.
- Registrar média, p95, p99, triângulos, pixels, chunks, objetos visíveis, tempo do blit, workers e memória.
- Repetir com 1, 3 e 6 threads e com 320×200 / 640×400.
- Testar O2/O3 no console, não inferir por build desktop.
- Verificar temperatura/estabilidade e sessão prolongada.

## Critérios de release

- Build desktop limpa e testes automáticos aprovados.
- Sanitizers sem erro nos testes suportados.
- Campanha inteira completável.
- Capturas de todos os interiores e setores.
- Áudio toca, interrompe e troca sem vazamento ou estalo.
- ELF32 produzido por toolchain documentada.
- Executado em Xbox 360 compatível e testado com controle real.
- ZIP contém fontes, assets, docs, inventário e SHA-256.

Até que os dois últimos critérios de plataforma sejam concluídos, a entrega será identificada como **base de desenvolvimento/port em andamento**, nunca como jogo Xbox pronto.
