# SETE FRAGMENTOS — Plano Mestre de Produção

**Versão:** 1.0 — pacote de fundação de produção  
**Plataforma-alvo:** Xbox 360 homebrew / libXenon  
**Base técnica:** projeto C99 original enviado pelo autor, evoluído para a campanha linear de 14 dias  
**Estado deste pacote:** auditoria e fundação iniciadas; jogo completo ainda não está finalizado.

---

## 1. Visão do jogo

`Sete Fragmentos` será um terror psicológico em primeira pessoa, linear, com campanha de 14 dias. O protagonista aceita um contrato de vigilância em uma reserva florestal isolada. A torre de observação é a base entre as saídas. Em cada dia, o operador do rádio informa uma tarefa, o jogador segue uma rota principal até um setor, examina documentos e evidências, registra uma fotografia e retorna para entregar o relatório.

A referência visual e de ritmo é **Fears to Fathom: Ironbark Lookout**: ambientes cotidianos, torre habitável, floresta densa, luz interior quente contra exterior frio, exploração contida, mensagens e rádio, tensão por detalhes ambientais e aparições pontuais. A referência não autoriza copiar mapa, personagens, diálogos, história, modelos, texturas, sons, código ou arquivos do jogo comercial. A história, os locais, os modelos, as texturas e o áudio de Sete Fragmentos serão próprios.

### Princípios inegociáveis

1. **Linearidade:** uma campanha principal, com ordem de dias e setores definida. Não transformar o projeto em mundo aberto.
2. **Terror gradual:** rotina primeiro; anomalias pequenas; contradições; revelações; ameaça explícita só perto do final.
3. **Lugar crível:** objetos devem parecer usados e colocados por pessoas, não distribuídos como decoração aleatória.
4. **Leitura visual:** a floresta precisa parecer densa sem bloquear a navegação ou esconder pistas obrigatórias.
5. **Performance antes de excesso:** cada detalhe precisa caber no orçamento de CPU, memória e triângulos.
6. **Xbox real como critério:** uma build desktop não comprova compatibilidade, desempenho ou áudio em hardware Xbox 360.

## 2. Loop principal e estrutura linear

### Loop de cada dia

1. Acordar/retomar na torre e receber chamada no rádio.
2. Ouvir a tarefa e, quando relevante, uma história curta do companheiro.
3. Consultar o mapa e seguir a trilha principal do setor liberado.
4. Encontrar os documentos daquele dia, sempre em ordem cronológica.
5. Investigar o cenário e fotografar a evidência quando todos os documentos obrigatórios forem lidos.
6. Retornar à torre pelo caminho de volta ou por uma ligação linear já aberta.
7. Entregar o relatório; ouvir a resposta do rádio; avançar para o próximo dia.

O mapa deve mostrar o que o protagonista conhece, mas não oferecer atalhos que quebrem a ordem da campanha. Os locais opcionais são pequenos desvios em rotas já existentes, nunca uma segunda campanha nem uma área aberta sem propósito.

### Estrutura já presente na base de 14 dias

- 14 setores obrigatórios, um por dia.
- 40 documentos em sequência cronológica.
- Dez sepulturas opcionais e um mirante opcional.
- Torre como base recorrente.
- Foto obrigatória da evidência e relatório diário.
- Fotografia final no Dia 14 que inicia a perseguição.

### Mapa de campanha

| Etapa | Setor | Função dramática | Entrega principal |
|---|---|---|---|
| Prólogo | Estrada e chegada à torre | Apresentar o trabalho, isolamento e instruções | Primeira chamada no rádio |
| Dia 01 | Acampamento dos vigias | Mostrar turnos anteriores e um aviso contraditório | Contrato, manual e recado |
| Dia 02 | Ponte do riacho | Introduzir sons e registros apagados | Bloqueio e fita transcrita |
| Dia 03 | Pedreira velha | Abrir a suspeita de uma instalação escondida | Planta, diário e aviso |
| Dia 04 | Lago escuro | Dar a primeira evidência visual impossível | Medição, carta e fotografia |
| Dia 05 | Posto florestal | Expor a evacuação irregular | Relatórios e chamada de rádio |
| Dia 06 | Área de corte | Conectar a atividade da empresa à reserva | Marcas, uniformes e transporte |
| Dia 07 | Vila dos operários | Humanizar os desaparecidos | Casas abandonadas e lista de moradores |
| Dia 08 | Cemitério da serra | Mostrar manipulação dos registros de morte | Livro, recibo e página arrancada |
| Dia 09 | Capela do vale | Revelar que existe encobrimento humano | Confissão e livro adulterado |
| Dia 10 | Estação de bombas | Ligar água, instalação e descarte | Diagrama, ordem e mensagem de voz |
| Dia 11 | Galpão de arquivos | Ligar o passado ao contrato atual | Índice e folha de ponto |
| Dia 12 | Depósito químico | Apresentar prova material do encobrimento | Fichas e relatório interno |
| Dia 13 | Estufa de pesquisa | Conectar as sepulturas aos experimentos | Caderno e fotografia de grupo |
| Dia 14 | Antena norte | Revelar a finalidade real da vigilância | Transmissão, ordem, diário e carta |
| Final | Esconderijo e carro | Perseguição, espera e fuga | Escape pela estrada |

A sequência acima organiza os elementos existentes. Texto final, nomes, datas e continuidade devem passar por uma revisão narrativa antes da gravação de vozes.

## 3. História, personagem e rádio

### Protagonista

- Primeira pessoa, sem monólogo constante.
- Falas curtas e naturais, geralmente depois de descobrir algo, errar uma interpretação, entrar em local novo ou ouvir ruído incomum.
- A fala não deve repetir literalmente o texto que acabou de aparecer na tela.
- Silêncio é uma ferramenta: não preencher todos os intervalos com comentários.
- A frequência de fala aumenta conforme a segurança emocional diminui, mas com cooldown para evitar repetição.

### Companheiro pelo rádio

Personagem de voz calma, pragmática e familiar. Ele fornece a tarefa do dia, explica procedimentos, conta histórias curtas dos turnos anteriores e tenta manter o protagonista tranquilo. A confiança no companheiro deve oscilar à medida que ele demonstra saber coisas que não deveria saber.

**Plano de cenas do rádio:**

- Prólogo: teste de frequência, instruções e checagem de chegada.
- Dias 1–3: conversas de rotina; pequenas histórias sobre a reserva.
- Dias 4–6: respostas atrasadas, ruído e informações que não batem com os documentos.
- Dias 7–9: o companheiro evita perguntas sobre os antigos funcionários.
- Dias 10–12: tenta redirecionar o protagonista para longe dos arquivos.
- Dia 13: admite que a torre está ligada a algo maior, mas interrompe a transmissão.
- Dia 14: transmissão final, com trechos que ajudam a fuga e trechos contraditórios.

O nome, a identidade e a participação final do companheiro ficam como decisão de roteiro na próxima etapa. Não fixar uma revelação sem fechar a continuidade dos 40 documentos.

### Sistema de diálogos e pensamentos

Usar eventos com identificadores, condições e cooldown, nunca mensagens aleatórias sem controle:

- `ON_ENTER_AREA`: primeira fala ao entrar em cada setor.
- `ON_COLLECT_CLUE`: reação específica após uma pista importante.
- `ON_RADIO_CALL`: resposta do protagonista a uma chamada.
- `ON_RETURN_TO_TOWER`: comentário de retorno.
- `ON_ANOMALY`: reação a porta, ruído, pegada ou luz fora do lugar.
- `ON_LONG_SILENCE`: pensamento curto após um período sem diálogo.

Cada evento terá prioridade, intervalo mínimo, flag de execução única e regra de cancelamento. Rádio, pensamento e legenda nunca devem disputar o mesmo espaço/tempo.

## 4. Perseguição final — coreografia obrigatória

O final será uma sequência linear dirigida, mas o jogador continua controlando a fuga:

1. Na antena norte, o flash da câmera revela o homem do casaco.
2. O homem encara o jogador por uma fração desconfortável e dispara em corrida.
3. O jogador corre pela rota previamente aprendida até um esconderijo visível e legível.
4. O jogador se esconde; o perseguidor procura, aproxima-se e passa sem detectar o personagem.
5. O perseguidor se afasta e o jogador recebe controle para sair do esconderijo.
6. O jogador corre até o carro estacionado na clareira da torre.
7. Perto do carro, o homem reaparece atrás do jogador; uma virada breve e controlada da câmera revela a ameaça.
8. O controle retorna imediatamente. O jogador precisa alcançar a porta e entrar no carro.
9. Fuga pela estrada; o som do rádio e a paisagem encerram a campanha.

Regras de justiça: o esconderijo é ensinável antes do final; o perseguidor não pode atravessar paredes; a câmera não pode girar 180 graus e impedir controle por tempo excessivo; a rota precisa ter leitura visual; falhas devem ser reproduzíveis e testadas.

## 5. Direção visual e construção dos ambientes

### Torre e interiores

A torre deve parecer uma estação de trabalho utilizada por alguém: rádio com cabos, mapas, fichários, anotações, canecas, lanterna de reserva, casaco, relógio, computador antigo, cadeira usada, prateleiras, ferramentas e marcas de umidade. Cada objeto deve ter propósito ou história ambiental.

Interiores precisam de geometria com espessura, batentes, soleiras, rodapés, teto, piso, móveis, colisões e materiais próprios. Paredes opacas devem bloquear a visão externa; portas e janelas são aberturas controladas. A câmera nunca pode atravessar parede, teto, móvel ou divisória.

### Floresta e trilhas

- Relevo em setores com ruído determinístico e formas amplas, não apenas senoides repetidas.
- Trilhas com largura e margem estáveis, sem árvores no leito.
- Grama baixa em bordas e clareiras; arbustos em grupos; árvores em clusters; troncos caídos e pedras como marcos.
- Cercas, postes, placas, cabos, caixas, barris, ferramentas e restos de estruturas nos pontos corretos.
- Clareiras nos locais de documentos e fotografia.
- Sombra, neblina e luz como camadas de composição, sem esconder a rota principal.

### Materiais e texturas

Criar texturas autorais para terra, lama, cascalho, folhas, grama, madeira, metal oxidado, concreto, água, tecido, papel e vidro. A primeira versão usa um atlas pequeno e repetível, com variações de cor/UV controladas. Os materiais devem ter escala consistente e evitar padrões óbvios repetidos.

**Pipeline:** fonte 128×128 ou 256×256; mipmaps simples; paleta reduzida/565 onde fizer sentido; atlas com margem entre ilhas; UV quantizado; conversão em lote; checagem de tamanho e hash; nenhum carregamento de PNG pesado durante a partida.

### Regra anti-monotonia

Cada setor precisa de uma silhueta, cor dominante, som ambiente e conjunto de props próprios. A densidade não é aumentar tudo em 10 vezes: é distribuir mais variedade nas áreas que o jogador realmente vê, com culling, LOD e instanciamento.

## 6. Direção de áudio e música

O áudio deve vender distância, isolamento, madeira, vento, rádio e passos. A música é discreta durante a rotina e aumenta por camadas, não por trilhas altas e constantes.

Este pacote já contém quatro composições instrumentais sintéticas originais em WAV mono 22,05 kHz/16-bit, mais três efeitos protótipos. São rascunhos autorais e assets de pré-produção, não gravações finais nem reprodução já integrada ao jogo. Veja `docs/DESIGN_DE_AUDIO.md`.

## 7. Plano de produção por fases

### Fase 0 — Auditoria e congelamento da base (INICIADA)

- Recuperar o ZIP original e os pacotes evoluídos.
- Comparar arquivos e preservar a arquitetura C99 e o backend Xenon.
- Compilar desktop, executar testes e sanitizers.
- Criar cópia de referência do ZIP original.
- Documentar o que está implementado e o que é apenas meta.

**Saída:** base rastreável e relatório técnico.

### Fase 1 — Vertical slice de qualidade (PRÓXIMA FASE)

Construir uma sequência curta e finalizada: chegada, torre, rádio, primeira saída, um setor, retorno e relatório. Não espalhar conteúdo novo pela campanha antes desta sequência passar nos critérios de câmera, colisão, terreno, áudio, leitura e performance.

Entregas: torre completa, um interior-modelo, terreno sem sobreposição, árvores/vegetação com LOD, um documento, uma conversa do rádio, um evento sobrenatural, mix de áudio inicial e testes de performance.

### Fase 2 — Renderizador e câmera

- Auditar clipping near/far, z-buffer e ordem de renderização.
- Introduzir UV/texture mapping com interpolação de custo medido.
- Corrigir clipping em paredes e interiores usando volumes/portais.
- Adicionar contadores de triângulos, pixels cobertos, objetos visíveis, tempo de render e tempo de apresentação.
- Criar testes de rotação de câmera 360°, câmera junto a paredes, portas e objetos.

### Fase 3 — Mundo, terreno e vegetação

- Malha de terreno por chunks e transições sem costuras.
- Paletas de bioma por setor.
- Sistema espacial para árvore/colisão.
- Instanciamento de árvores e props repetidos.
- LOD por distância e frustum culling por chunk.
- Vegetação baixa e props com densidade controlada.

### Fase 4 — Interiores e pontos de interesse

- Torre, cabana, posto, vila, capela, galpão, estação, depósito, estufa e antena.
- Kits de peças modulares com medidas fixas.
- Colisão e câmeras testadas em todos os cômodos.
- Decoração ambiental orientada por narrativa.

### Fase 5 — Campanha, rádio e diálogos

- Fechar arco de 14 dias e continuidade dos 40 documentos.
- Implementar rádio por estados e eventos, com falhas e interrupções.
- Sistema de fala do protagonista por eventos e cooldown.
- Revisar português, ritmo, pistas e clareza sem explicar demais.
- Garantir que todo objetivo principal é compreensível sem guia externo.

### Fase 6 — Áudio completo

- Integrar backend de áudio comprovado para desktop e libXenon.
- Criar efeitos finais de vento, galho, passos, porta, metal, água, rádio, motor e ambiente interno.
- Mix dinâmico por setor e por estado de tensão.
- Vozes e legendas sincronizadas somente após roteiro fechado.
- Testar volume, loop, transições, interrupções e memória.

### Fase 7 — Otimização profunda e port

- Perfilar 320×200, qualidade 640×400 e saída 480p.
- Comparar 1, 3 e 6 workers no hardware real.
- Implementar binning por faixa, grid espacial, precomputação, LOD e cache.
- Testar O2/O3 e flags individualmente.
- Validar framebuffer tiled, pitch, formato de cor e cache flush.
- Validar controle, frame pacing, áudio e armazenamento no console.

### Fase 8 — QA integral e polimento

- Jogar os 14 dias em ordem, com checkpoints de teste.
- Cobrir todas as entradas, documentos, fotografias, mensagens e finais.
- Conferir clipping, z-fighting, travessia de paredes e travamentos.
- Comparar capturas de cada setor e de cada interior.
- Remover arquivos temporários e gerar relatório final.

### Fase 9 — Empacotamento

- Limpar artefatos temporários e incluir fontes, assets e documentação.
- Gerar ZIP com hash SHA-256 e inventário.
- Incluir build desktop e ELF32 apenas quando compilados e identificados corretamente.
- Não rotular pacote como final de Xbox 360 até existir teste no console real.

## 8. Portões de qualidade

Nenhuma fase é considerada concluída apenas porque compila.

| Área | Critério de aceite |
|---|---|
| Campanha | 14 dias terminam em ordem; documentos futuros bloqueados; relatório diário obrigatório |
| Câmera | 360° em todos os interiores sem enxergar através de paredes |
| Geometria | Sem terreno atravessando props; sem objetos flutuando; sem buracos visíveis nas junções |
| Colisão | Jogador e perseguidor respeitam paredes, cercas, portas e obstáculos |
| Visual | Cada setor tem silhueta, paleta e props próprios; pistas continuam legíveis |
| Áudio | Loop sem clique, transições sem corte e mix inteligível em estéreo/mono |
| Performance | 30 FPS como primeiro alvo; 60 FPS só após medição sustentada e sem quedas relevantes |
| Xbox | ELF32 produzido pelo toolchain correspondente e validado em console compatível |
| Entrega | ZIP íntegro, inventário, hash e testes reproduzíveis |

## 9. O que significa “começar certo”

A primeira grande entrega de produção não é construir as 14 áreas ao mesmo tempo. É fechar um **vertical slice** de qualidade: torre habitável, floresta densa, primeiro setor, rádio funcional, evidência fotográfica, retorno à torre e relatório. A partir daí, os outros 13 dias usam sistemas comprovados, não soluções improvisadas.
