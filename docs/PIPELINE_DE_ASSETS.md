# Pipeline de modelos, terreno e texturas

## Objetivo

Padronizar assets para o renderizador C de baixo custo e para o Xbox 360. O visual deve ganhar detalhe sem depender de texturas gigantes, draw calls ou processamento caro em tempo real.

## Fontes e formatos

- Modelos fonte: OBJ triangulado, escala em unidades do jogo, pivô documentado e bounds corretos.
- Materiais: atlas próprios com UV sem sobreposição entre ilhas.
- Texturas fonte: PNG ou TGA apenas no pipeline de criação; o runtime deve receber formato convertido e validado.
- Malhas críticas: terreno e parede devem ter normais/bounds coerentes.
- Assets de áudio: WAV PCM mestre, derivados de runtime após provar o backend.

## Regras de produção

1. Nenhum asset externo sem licença registrada no inventário.
2. Todo modelo tem versão low, mid e high quando aparecer a diferentes distâncias.
3. Toda árvore/rocha/prop repetido usa uma malha compartilhada e transformação de instância.
4. Prop que toca o chão usa `ground snap` e margem de segurança; nenhum objeto deve flutuar.
5. Terreno é gerado por chunks com bordas idênticas, evitando fissuras e triângulos sobrepostos.
6. Trilhas e estradas têm prioridade de leitura; vegetação não atravessa a área de circulação.
7. Paredes internas devem ser opacas e possuir colisão; portas e janelas definem as aberturas reais.
8. Texturas de leitura próxima recebem orçamento maior; itens pequenos usam paleta/atlas reduzido.

## Inventário inicial de modelos

- Torre de vigia (estrutura, escada, corrimão, plataforma, telhado, interiores).
- Veículo do protagonista.
- Cabana/torre interna modular.
- Árvores por espécie e escala.
- Arbustos, samambaias, grama, raízes e troncos caídos.
- Rochas, barris, cercas, portões, placas, postes e cabos.
- Mobiliário (mesa, cadeira, cama, armário, prateleira, fogão, rádio, computador, caixas).
- Props narrativos (documentos, fotografias, ferramentas, lanternas, uniformes e embalagens).
- Esconderijo da perseguição e itens de leitura visual da rota de fuga.

## Atlas inicial

1. Terreno: terra seca, lama, cascalho, folhas, grama e trilha.
2. Floresta: casca de pinheiro, madeira molhada, musgo e folhas.
3. Estruturas: madeira pintada, metal oxidado, chapa galvanizada, concreto.
4. Interiores: madeira velha, tecido gasto, papel, vidro e plástico antigo.
5. Decalques: marcas, números, avisos e sujeira localizada.

## Validação visual

Para cada área: capturas a partir de quatro direções, rotação 360°, vista próxima e distante, interior com portas abertas/fechadas, colisão, interseção de terreno e leitura dos documentos. Comparar sempre com imagem de referência de aprovação do próprio projeto.
