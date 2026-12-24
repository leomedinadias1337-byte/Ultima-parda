# Status da produção — pacote de fundação

## Feito nesta etapa

- Recuperados e comparados quatro pacotes: código original, revisão de 14 dias, pacote handoff e revisão atualizada.
- Mantida a linha de trabalho C99 com renderer de software, plataforma X11 e backend Xenon.
- Incluído no ZIP o ZIP original como referência, para preservar a procedência da base.
- Build desktop e testes da revisão de 14 dias executados antes das mudanças: PASS.
- Implementado cache de altura de solo por árvore (`Tree.ground_y`) para evitar recalcular seno/cosseno durante o render de árvores visíveis.
- Criado teste que compara a altura cacheada com `world_height` para toda a população de árvores.
- Implementada grade espacial uniforme de 32 unidades para colisão das 8.400 árvores, com teste de desobstrução e contagem de candidatos; caso medido no teste: 276 candidatos vs. 25.200 verificações em varredura completa (98,9% de redução naquele caso, sem inferir FPS).
- Corrigido o baseline de flags do Makefile Xenon: removido `-mtune=cell`, `-ffast-math` e `-funroll-loops` como padrão não medido; `-O2` é baseline e `XENON_OPT=-O3` pode ser comparado.
- Corrigida a mensagem de erro do Makefile quando `DEVKITXENON` não está definido.
- Criadas quatro trilhas autorais e três efeitos sonoros protótipos WAV.
- Criados plano mestre, plano de otimização, design de áudio, pipeline de assets e plano de QA.

## Ainda não feito

- UV/texturas no rasterizador.
- Sistema de chunks/culling espacial visual; ampliar grid de colisão para pedras, cercas e props.
- Correção definitiva de todas as falhas de câmera/interiores.
- Modelos e vegetação finais.
- Rádio e diálogos totalmente interativos.
- Backend de reprodução de áudio em desktop/Xbox.
- Save persistente.
- ELF32 e teste no Xbox 360 real.
- Validação de FPS no hardware.

## Próxima ordem de execução

1. Congelar o estado atual e adicionar perfil de tempo/contadores ao renderer.
2. Corrigir câmera, paredes, portas, colisão e sobreposição do terreno em uma cena vertical slice.
3. Implementar binning de triângulos e culling por chunks; comparar serial/3/6 workers.
4. Completar torre e primeiro setor com assets e materiais autorais.
5. Fazer spike de áudio libXenon antes de ligar as faixas ao jogo.
6. Repetir o pipeline do vertical slice nos outros 13 dias.
