# Instruções para Claude — continuar e portar SETE FRAGMENTOS

Você está trabalhando em um jogo C existente, não deve recomeçar do zero.

## Objetivo

Levar `SETE FRAGMENTOS` de um protótipo desktop C99/X11 para uma build nativa de Xbox 360 usando libXenon, mantendo uma versão desktop de referência que continue compilando. A campanha atual é linear: viagem em primeira pessoa até a torre, 14 dias de vigilância, 40 documentos cronológicos, 14 áreas obrigatórias, um mirante opcional, dez sepulturas, fotografia de evidências e perseguição final por um homem comum. O terror é psicológico; não existe Slenderman nem acidente de carro. Não substitua isso por uma demo vazia.

## Leia primeiro

1. `README.md`
2. `docs/PORT_XBOX360.md`
3. `src/engine/engine.h`
4. `src/platform/platform_xenon.c`
5. `Makefile.xenon`

## Regras de arquitetura

- Não introduzir dependência de navegador, HTML, WebGL, SDL, GLFW ou OpenGL no core.
- Não colocar chamadas libXenon em `src/engine/`.
- Preservar `Renderer`, `InputState` e a separação `platform.h`.
- O renderer atual é um rasterizador por software de 320×200, com opção de 640×400; o backend Xenon usa alvo de apresentação de 60 FPS, mas não presumir que o console o sustente sem profiling.
- Preservar a sequência obrigatória dos 14 dias: ler todos os documentos da área, fotografar a evidência, voltar à torre e enviar o relatório. Documentos de dias futuros não podem ser coletados antecipadamente.
- Manter `make test` e o build desktop funcionando depois de cada alteração.
- Evitar `malloc`/`free` por frame; reservar buffers na inicialização.
- Evitar alocação grande; o Xbox 360 tem orçamento de memória limitado e compartilhado.
- Não afirmar que o port funciona até produzir ELF/ELF32 e testar no hardware ou em um ambiente de execução que realmente suporte o payload.

## Tarefa de port

1. Instalar ou apontar para a versão libXenon disponível e conferir `<input/input.h>`, `<xenos/xenos.h>`, `<ppc/cache.h>`, `<console/console.h>` e headers USB.
2. Rodar `make xenon` (equivalente a `make -f Makefile.xenon`).
3. Corrigir diferenças de API do fork SDK instalado em `src/platform/platform_xenon.c` e no Makefile, sem fazer o core depender dele.
4. Confirmar como o display-info block funciona na versão selecionada, dimensões, stride, alias do framebuffer e necessidade de flush/barreira.
5. Manter `src/engine/model.c` e `src/engine/models_builtin.c` no link; a primeira tenta ler OBJ de `assets/models/` e a segunda fornece malhas trianguladas embutidas caso o filesystem não esteja montado. Não adicionar API de storage até confirmar a interface disponível no fork libXenon usado.
6. Confirmar o endereço tiled 32×32 e a ordem de canais do framebuffer; comparar com uma imagem de cores-teste antes do jogo.
7. Testar sticks e botões no controle Xbox 360. Calibrar o centro e dead-zone; corrigir a orientação vertical se necessário.
8. Medir o tempo de frame em 320×200 e 640×400; preservar a meta de até 60 FPS, reduzindo LOD/visibilidade ou resolução somente se as medições exigirem.
9. Verificar menu, viagem do carro, chegada sem pane, interior da torre, mapa, coleta das 40 cartas, fotografias por dia, relatórios, sepulturas, perseguição e final no controle.
10. Adicionar áudio e save apenas quando a API/runtime estiver confirmada.
11. Atualizar `docs/PORT_XBOX360.md` com o comando real, versão do toolchain, resultado de compilação e resultado de teste.
12. Registrar as medições em `TEST_REPORT.md`; separar claramente resultado de PC, resultado do compilador Xenon e resultado em hardware.

## Critérios de aceite

- `make` e `make test` continuam passando no desktop.
- `make -f Makefile.xenon` cria `build/xenon/sete_fragmentos.elf32` sem erros.
- Um frame de teste aparece corretamente no framebuffer Xenos, sem cores trocadas, tearing grave ou corrupção.
- Controles analógicos funcionam com dead-zone e gatilhos.
- A campanha pode ser concluída do início ao fim em hardware ou runtime comprovado.
- FPS e memória são medidos, não estimados.

## Não faça

- Não trocar o mundo aberto por um labirinto de salas.
- Não transformar os 40 documentos físicos em marcadores genéricos.
- Não introduzir monstros sobrenaturais ou Slenderman; o antagonista final é um homem comum.
- Não criar chamadas de API Xenon inventadas. Consulte os headers instalados e os exemplos oficiais da versão selecionada.
- Não incluir binários externos sem fonte/licença.
- Não declarar que o Xbox foi testado se só compilou no PC.
