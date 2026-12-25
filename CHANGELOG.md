# Changelog — conversao hospitalar

## Versao Plantao Noturno

- Preservada a estrutura original `src/engine`, `src/platform`, `tests`, `docs`, `Makefile` e `Makefile.xenon`.
- Substituida a logica do jogo de cartas no vagao por exploracao de terror em primeira pessoa.
- Integrada a geometria da recepcao hospitalar recebida em `src/engine/world.c`; o modelo original nao fica exposto como GLB solto.
- Removidos 48 triangulos do painel preto que fechava o vao, para transformar a abertura em passagem real.
- Criados corredor e sala de observacao conectados ao mapa original.
- Implementadas colisao, movimentacao, camera, lanterna, interacoes, objetivos sequenciais, aparicao no corredor e finalizacao.
- Atualizada a colorizacao do renderizador para manter a paleta verde-azulada do hospital.
- Atualizados README, instrucoes de portabilidade, mapa, licenca e relatorio de testes.
- Adicionados testes automatizados de progressao e percurso completo por teclado/controle.

## Limitacoes ainda abertas

- Audio ambiente, efeitos sonoros e salvamento nao implementados.
- O renderizador utiliza cores integradas por triangulo, nao amostragem UV por pixel.
- A compilacao libXenon e o teste em Xbox 360 fisico ainda precisam ser feitos em ambiente com a toolchain e o console disponiveis.
