# Integracao do modelo Hospital Night Waiting Room

O modelo recebido foi integrado ao modulo `src/engine/world.c` para uso no jogo. O GLB e o arquivo Blender original nao sao distribuidos separadamente neste pacote, respeitando a restricao de redistribuicao de arquivos de recurso avulsos.

A geometria integrada preserva os elementos principais da recepcao e a paleta de materiais/texturas do kit. Foram mantidos 8.671 triangulos; 48 triangulos do painel preto de fundo do vao foram omitidos para permitir que o corredor jogavel continue atras da abertura original. As cores foram amostradas das texturas do GLB por triangulo e integradas ao codigo, pois o rasterizador atual nao possui pipeline de UV por pixel.

O corredor e a sala de observacao sao extensoes procedurais originais do jogo, nao partes do GLB fornecido.

Credito: **3D props: geneshokai**.

Consulte `HOSPITAL_ASSET_LICENSE.txt` para os termos do recurso usado.
