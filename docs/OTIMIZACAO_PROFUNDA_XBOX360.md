# Otimização profunda — Xbox 360 / Xenon

## 1. Hardware e implicações práticas

A arquitetura Xbox 360 usa CPU Xenon PowerPC de três núcleos com dois contextos de hardware por núcleo; GPU Xenos e memória unificada de 512 MB, além de 10 MB de eDRAM local de GPU. A CPU tem caches L1 por núcleo e L2 compartilhado. Esses números orientam o orçamento, mas não significam que todo o espaço de memória esteja livre para este homebrew. Fontes técnicas: Hot Chips sobre o SoC Xbox 360, análise de arquitetura e documentação pública libXenon.

O backend atual do projeto é um rasterizador por software: a CPU transforma e rasteriza triângulos, e o backend Xenon converte o quadro linear para o framebuffer Xenos tiled 32×32. A abordagem é simples e auditável, mas significa que a maior parte do custo gráfico recai sobre a CPU; não se deve confundir saída pelo Xenos com renderização 3D acelerada por GPU. Uma implementação pública de referência documenta a mesma separação entre backbuffer linear, z-buffer, tiled addressing e scanout.

## 2. Alvo de desempenho

- Primeiro alvo: **30 FPS estáveis**, frame budget máximo de 33,3 ms.
- Meta posterior: 60 FPS (16,67 ms) somente se a medição em Xbox real mostrar margem estável na cena mais pesada.
- Resolução de desempenho inicial: 320×200 internos, upscale para saída de vídeo.
- 640×400 deve ser um modo de qualidade experimental, não o padrão, até passar no teste de floresta, interior mais carregado e perseguição.
- O limite do frame não pode mascarar travamentos: registrar tempo de CPU e tempo de apresentação separadamente.

### Orçamento provisório por frame (30 FPS)

| Subsistema | Teto inicial | Observação |
|---|---:|---|
| Mundo/visibilidade/transformações | 6 ms | usar cache e culling por chunk |
| Rasterização + z-buffer + iluminação | 14 ms | principal alvo de otimização |
| Simulação/câmera/IA/colisão | 4 ms | grid espacial e dt fixo |
| Áudio/streaming/eventos | 2 ms | áudio não integrado ainda |
| Apresentação/controle | 3 ms | medir tiled blit separadamente |
| Reserva | 4,3 ms | picos, sincronização e variação |

Estes são limites de engenharia para orientar os primeiros perfis, não medições atuais.

## 3. Auditoria do código atual

- `MAX_TREES` permite até 8.400 árvores determinísticas.
- O renderizador reserva capacidade para até 48.000 triângulos.
- `RENDER_STRIPES` é seis e o backend Xenon possui um worker de rasterização para cada faixa além do thread principal.
- O rasterizador percorre a lista de triângulos em cada worker e cada faixa descarta as linhas que não lhe pertencem. Isso repete a varredura da lista em todos os workers.
- A altura do terreno era recalculada com funções trigonométricas para árvores visíveis; agora fica armazenada durante a geração determinística (`Tree.ground_y`).
- A colisão de árvores deixou de percorrer a população inteira em cada uma das três passagens: a grade espacial limita a consulta à vizinhança do ator. O teste inclui um caso de colisão real, verifica separação de todos os troncos e registra os candidatos examinados.
- A resolução 640×400 aumenta em quatro vezes a quantidade de pixels em relação a 320×200; não é uma melhoria gratuita.
- O backend faz conversão de pixel para framebuffer tiled por CPU e precisa de validação em hardware real.
- O projeto ainda não tem áudio funcional, save persistente ou ELF32 validado.

## 4. Otimizações prioritárias

### Implementado e medido em teste desktop

- `Tree.ground_y`: altura do solo calculada uma vez na geração determinística, não recalculada por árvore a cada render.
- Grade espacial de colisão de árvores: grade uniforme 26×28, células de 32 unidades, listas estáticas e consulta local em três passes. O teste de regressão verifica que o ator fica separado de todos os troncos. No ponto de teste, 276 candidatos foram visitados em vez de 25.200 verificações de uma varredura completa (98,9% menos verificações candidatas naquele cenário).
- O número acima mede trabalho de consulta no teste, não FPS nem ganho de frame time no Xbox 360.

### P0 — antes de adicionar mais geometria

1. **Instrumentação por fase:** medir tempo de `world_render`, submissão, rasterização, iluminação, blit tiled, áudio e atualização do jogo. Contar triângulos submetidos/aceitos/descartados, objetos visíveis, pixels testados e tempo por worker.
2. **Binning de triângulos:** pré-organizar triângulos por faixa de 8/16 linhas ou por tiles. Cada worker percorre apenas as primitivas que cruzam sua faixa, eliminando seis varreduras completas da lista.
3. **Grid espacial:** a colisão de árvores já usa uma grade uniforme de 32 unidades (26×28 células), com listas encadeadas estáticas e consulta apenas das células próximas ao jogador. O teste automatizado confere a resolução de sobreposição e conta os candidatos visitados. Próxima extensão: aplicar a mesma abordagem a pedras, cercas e props; depois adicionar culling visual por chunk.
4. **Cache de terreno:** armazenar altura/normal dos vértices e altura de cada objeto estático durante a construção do mundo. A primeira versão já armazena `Tree.ground_y`.
5. **Precomputar projeção e blit:** tabelas de escala de tela, passos de origem e componentes X/Y do tiled address; validar pixel a pixel com padrão quadriculado e barras RGB.
6. **Budget de triângulos:** detectar e registrar overflow de `MAX_TRIS`; nunca descartar silenciosamente objetos importantes.
7. **Teste de câmera e clip:** limitar a distância do jogador à geometria, validar plano próximo, clipping e z-buffer em cantos e portas.

### P1 — qualidade por custo

1. **LOD hierárquico:** árvores próximas com silhueta completa; médias com menos segmentos; distantes com silhueta simples; reduzir detalhes que ocupam poucos pixels.
2. **Instancing:** desenhar o mesmo mesh com transformações por instância, sem duplicar triângulos ou fazer load do modelo a cada árvore.
3. **Culling em camadas:** primeiro esfera/AABB por setor, depois frustum por chunk, depois por objeto. Não executar `sin`, `cos` ou `sqrt` antes de uma rejeição barata.
4. **Occlusion de interiores:** paredes opacas, abertura de portas/janelas controladas, volumes de sala e portais. Quando a câmera está dentro do cômodo, o exterior atrás da parede deve ser descartado.
5. **Texturas pequenas e atlas:** 64×64/128×128 para props comuns, 256×256 só para superfícies de leitura próxima; mipmaps e paleta/redução de cor quando o benefício de memória superar o custo.
6. **Iluminação barata:** luz baked por vértice/material; luz dinâmica restrita à lanterna, com lookup table ou fator por tile; evitar pós-processamento caro em todos os pixels quando a cena é quase estática.
7. **LOD de vegetação por cobertura:** preservar massa e silhueta, mas não representar cada folha como triângulo independente.

### P2 — otimizações de CPU e memória

- Converter hotspots de borda do rasterizador para fixed-point 16.16 após validar imagem de referência e precisão.
- Interpolar depth/UV incrementalmente por pixel/scanline, evitando recalcular combinações completas.
- Usar fast reject por orientação/área para triângulos degenerados e faces traseiras.
- Remover `sqrtf` em comparações de distância; trabalhar com distâncias ao quadrado.
- Pré-calcular seno/cosseno de objetos estáticos e ângulos em tabelas, não a cada frame.
- Agrupar dados em arrays contíguos (SoA para posições e bounds) quando o profiler provar ganho de cache.
- Alinhar buffers de leitura intensiva em 32/128 bytes conforme restrições verificadas da toolchain; não assumir alinhamento sem validar endereço.
- Usar scratch arenas para objetos temporários por frame e evitar `malloc/free` na atualização.
- Quantizar posições/cores/UV quando possível para reduzir banda de memória.
- Comprimir e carregar assets por setor, com prefetch do próximo setor linear.

## 5. Paralelismo: não presumir que seis workers é sempre melhor

O Xenon oferece seis contextos de hardware distribuídos por três núcleos, mas os contextos compartilham recursos físicos e o jogo pode disputar CPU com polling, áudio e rotinas do sistema. O projeto atual cria cinco workers e executa a sexta faixa no thread principal. Isso deve ser comparado em três modos:

- Modo A: serial (baseline para correção e determinismo).
- Modo B: três workers lógicos (um por núcleo como experimento).
- Modo C: seis faixas/threads (modelo atual).

Medir tempo total, desequilíbrio entre faixas, espera/sincronização e impacto do busy-wait. Seis threads só ficam ativadas por padrão se forem consistentemente mais rápidas nas cenas reais. Um worker que não responde deve gerar telemetria e fallback seguro, sem deixar dados de frame parcialmente escritos.

## 6. Memória e assets

### Regras

- Não carregar todos os modelos de alta qualidade de uma vez se o setor não os usa.
- Geometria estática e mapas de colisão separados de estado de gameplay.
- Modelos repetidos compartilhados; transform por instância.
- Música ambiente em loops curtos/streaming; não manter quatro faixas PCM longas inteiras na RAM.
- Buffers de áudio duplos, limitados e alinhados.
- Texturas com mip e formato final preparado antes da execução.
- Inventário de bytes por pacote e por setor a cada build.

### Memória atual que merece monitoramento

- Framebuffer interno 640×400 RGBA32 + depth float: aproximadamente 2,05 MB alocados quando escala máxima está reservada.
- Lista estática para 48.000 triângulos; tamanho exato deve ser medido com `sizeof(ScreenTri)` no build alvo.
- Até 8.400 árvores; struct foi ampliada com altura do solo cacheada.
- Cinco stacks de workers de 64 KiB, fora as estruturas de thread e bibliotecas.

Os números são estimativas diretas da configuração do código; não representam a memória total do processo em Xbox.

## 7. Compilação e flags

O Makefile Xenon anterior continha `-mtune=cell`, que não deve ser presumido adequado para a CPU Xenon. Também usava `-ffast-math` e `-funroll-loops` por padrão sem benchmark. Esta revisão remove essas escolhas do baseline e usa `-O2` conservador, deixando `XENON_OPT=-O3` como comparação controlada.

Teste as combinações isoladamente:

- `XENON_OPT=-O2` baseline.
- `XENON_OPT=-O3` comparar tempo, tamanho do ELF e I-cache.
- `-ffast-math` apenas em experimento separado, após testes numéricos e visuais.
- `-funroll-loops` somente em loops identificados pelo profiler.

Não usar resultado de PC para escolher flags finais de Xbox. A toolchain real é obrigatória.

## 8. Frame pacing e resolução dinâmica

- Usar timestep fixo de simulação (30 Hz inicial) com acumulação de tempo; interpolar câmera quando possível.
- Se o frame exceder 33,3 ms, registrar queda e causa; não esconder a queda por limitar dt.
- Preferir qualidade 320×200 estável a 640×400 instável.
- Reduzir primeiro detalhe de vegetação, far LOD e frequência de efeitos; não reduzir objetos de pista/objetos interativos.
- Apresentação 480p e tiled framebuffer precisa ser verificada com padrão de teste, pitch/stride e ordem de cor documentados.

## 9. Plano de perfil no hardware

Para cada cena: menu, estrada, clareira da torre, interior cheio, floresta densa, setor com estruturas, noite com lanterna e perseguição.

Registrar 300 frames após aquecimento:

- média, mediana, p95 e p99 do frame time;
- tempo de mundo, rasterização, iluminação e blit;
- número de triângulos submetidos, aceitos e fora da tela;
- objetos e chunks visíveis;
- memória máxima/heap e tamanho dos assets residentes;
- número de workers e espera por worker;
- resolução interna e modo de saída.

Gate inicial: p95 abaixo de 33,3 ms em todas as cenas obrigatórias, sem travamentos e sem glitches. Gate de 60 FPS é separado e só pode ser declarado após p95 abaixo de 16,67 ms com margem.

## 10. Riscos técnicos e ordem de ataque

| Risco | Efeito | Ordem |
|---|---|---|
| Framebuffer/tiling não validado | imagem corrompida ou crash | primeiro teste em Xbox |
| Triângulos percorridos por todos workers | CPU desperdiçada | primeiro hotspot do renderer |
| Colisão O(n) nas árvores | queda ao caminhar | **Mitigado** com grid uniforme; ampliar para outros props |
| Sem UV/texturas | aparência plana | sistema de materiais por etapas |
| Câmera atravessa interiores | quebra visual | clipping/portais antes de decorar |
| Áudio sem backend | música não toca | spike de API antes de integrar trilhas |
| `-mtune=cell` herdado | otimização inadequada/flag inválida | baseline corrigido neste pacote |

## 11. Referências técnicas consultadas

- Hot Chips, bloco CPU/GPU Xbox 360: https://old.hotchips.org/wp-content/uploads/hc_archives/hc22/HC22.23.215-1-Jensen-XBox360.pdf
- Copetti, arquitetura gráfica Xbox 360: https://classic.copetti.org/writings/consoles/xbox-360/ (memória unificada, eDRAM e pipeline de gráficos)
- Ars Technica, CPU Xenon e paralelismo: https://arstechnica.com/features/2005/06/xbox360-2/
- Free60/libXenon, toolchain homebrew: https://github.com/Free60Project/libxenon
- xenon-soft3d, framebuffer linear, depth buffer e tiled 32×32: https://github.com/SaveEditors/xenon-soft3d
- Copetti, caminho de áudio XMA no Xbox 360: https://classic.copetti.org/writings/consoles/xbox-360/ (detalhes do decodificador XMA; não presumir acesso pelo libXenon)

## Limitação explícita

Este plano é uma estratégia de engenharia baseada na arquitetura pública e na inspeção do código. Nenhuma taxa de FPS, funcionamento do áudio ou estabilidade de Xbox foi medida neste ambiente. As otimizações finais devem ser aceitas apenas com dados de console real.
