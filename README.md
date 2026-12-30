# SINAL PERDIDO — revisão v39 (Mara e Cris)

Jogo narrativo de suspense por rádio. A campanha acompanha Mara, apresentadora da Rádio Horizonte 98.7, e Cris, sua operadora, durante uma madrugada em Santa Aurora. Mara permanece na cabine: todo o atendimento acontece por ligações, escolhas e consulta aos recursos já existentes.

A arte/cenário da cabine desta base foi preservada. Esta revisão não substitui o fundo por uma nova cabine de Mara.

## Compilar e testar no PC/Linux

    make
    ./build/sinal_perdido
    make test
    make clean

Dependências desktop: gcc, make e libX11-dev.

## Controles

| Tecla | Ação |
|---|---|
| cima / baixo | escolher item ou alternativa |
| esquerda / direita | alternar a vista da cabine |
| E / Enter | interagir, avançar falas e confirmar escolhas |
| 1 / 2 / 3 | selecionar uma alternativa no rádio |
| M | abrir/fechar o mapa de referência |
| Esc | fechar mapa ou leitura |
| clique | selecionar item ou alternativa |

Durante uma etapa, a terceira alternativa é **Consultar Cris**. Ela oferece uma orientação uma única vez naquela etapa; depois, o jogador precisa escolher uma resposta. Consultar Cris não consome a decisão nem apaga o tempo restante.

Entre os casos, Mara e Cris conversam na cabine. Cada interlúdio tem dez falas, permanece por cerca de 80 segundos se o jogador não avançar manualmente e impede que a chamada seguinte comece no meio da conversa. Pressione E para completar/avançar a fala.

## Campanha incluída

A campanha contém dez ocorrências e uma chamada final, com 3–4 etapas por caso:

1. Arquivo Municipal — Rafael encontra a fita ARQUIVO 04.
2. Terminal Rodoviário — Daniel recebe anúncios falsos.
3. Cinema Municipal — Júlia encontra uma mensagem que não deveria existir.
4. Estufa Municipal — Bela encontra um crachá de manutenção de transmissão.
5. Farol — Artur recebe uma transmissão antiga.
6. Depósito de Gravações — Dora encontra a ligação interrompida de dezessete anos antes.
7. Estacionamento do Mercado — Caio pede uma chave de fenda para forçar um carro; Cris orienta uma saída segura, sem ensinar arrombamento.
8. Planetário — Lucas encontra o registro CENTRAL_04.
9. Pedágio da Rodovia — Sérgio encontra uma van e o sistema de restauração de frequência.
10. Hospital Desativado — Miguel encontra os registros de Helena e Álvaro.
11. Linha Interna — Augusto Neri, o Restaurador, confronta Mara e Cris.

As conversas entre as ocorrências desenvolvem o mistério de ARQUIVO 04 e a ligação de Cris com Helena e Álvaro. O resultado das escolhas determina um dos três finais: **Verdade Restaurada**, **Verdade Incompleta** ou **Sinal Perdido**.

## Recursos existentes usados pela campanha

- Rádio: ligações, diálogos, alternativas, cronômetros e reações individuais.
- Caderno: cartilha ampliada com orientações de emergência, comunicação, segurança e consulta.
- Mapa: referência visual; não há navegação nem exploração pelo jogador.
- Cartas e objetos da cabine: permanecem no sistema já existente.
- Cris: pode ser consultada em cada etapa, usando seus conhecimentos, lembranças e o caderno. Ela pode não saber uma resposta.

Mara não sai da cabine e não controla os personagens que ligam. A campanha não cria minijogos externos, inventário, câmeras ou controles de exploração. Os arquivos JSON antigos em `data/dialogos/` continuam no pacote como material legado, mas não são carregados pela campanha nova.

## Estrutura

    src/engine/game.c       campanha, diálogos, decisões, consultas e interlúdios
    src/engine/engine.h     estruturas da campanha e estado do jogo
    src/engine/renderer.c   interface e alternativas visíveis
    src/engine/assets.c     carregamento de fundos e sprites
    src/engine/anim.c       carregamento de animações
    src/engine/font.c       fonte bitmap e proteções de texto
    src/engine/assets_xenon.c recursos embutidos para Xbox 360
    tests/test_game.c       regressões, campanha, consulta e finais
    docs/TRAMA.md           premissa e revelações
    docs/CASOS.md           lista e estrutura dos atendimentos
    docs/CORRECOES_V39.md   correção da vista traseira e testes

## Recursos de imagem e tamanho

O pacote inclui fundos e animações RGB brutos em `assets/xenon/`. O carregador desktop tenta PPM e usa os RGB como fallback quando os PPMs não estão presentes. Isso evita manter cópias grandes dos mesmos fundos.

## Xbox 360

O `Makefile.xenon` e os recursos embutidos da plataforma Xbox foram preservados. O código não foi compilado como binário Xbox nesta sessão porque o toolchain `xenon-gcc`/`DEVKITXENON` não está disponível no ambiente. A campanha, as correções e os testes foram compilados e testados na versão desktop/X11.
