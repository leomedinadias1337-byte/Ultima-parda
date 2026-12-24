# Changelog

## 0.1.1 — otimização do desenho (desktop)

Sem mudança de conteúdo, texto, finais ou comportamento. Imagens iguais ao 0.1.0, exceto
por diferenças de arredondamento em 76 pixels de bordas da cena externa (até 14 de 255).

### Alterado
- Rasterização por intervalo: cada linha calcula o trecho de x dentro do triângulo, em vez de
  testar todos os pixels da caixa delimitadora.
- Descarte de faces de trás em caixas, quando a câmera está fora do sólido. Em cones, só
  quando a câmera está acima da base e fora do volume.
- Terreno: alturas e cores base em cache (dados fixos, independentes da semente); cada
  vértice da grade é transformado uma única vez por quadro.
- Caixas e cones transformam cada vértice uma vez, e não uma vez por triângulo.
- Cones usam rotação incremental do anel, com menos chamadas de seno e cosseno.
- Pós-processamento: granulado por tabela e vinheta por coluna, sem módulo nem divisão por pixel.

### Medições (desktop de referência, `--run 3000`)
- 0.1.0: cerca de 11,4 s.
- 0.1.1: cerca de 4,8 a 5,5 s, na mesma máquina e com variação entre execuções.
- Ganho de cerca de 2,2× a 2,5×. Não é a medida do Xbox 360.

### Não alterado
- Distância de desenho, número de árvores e resolução. Se o console ainda ficar lento, esses
  são os próximos ajustes (ver `PORTING_NOTES.md`).

## 0.1.0 — primeira versão jogável (desktop)

Projeto criado do zero em C99. O ZIP recebido anteriormente foi descartado por decisão do
autor do pedido; nenhum código dele foi reutilizado.

### Adicionado
- Renderizador por software com recorte no plano próximo, z-buffer e névoa.
- Fonte bitmap 5x7 em maiúsculas.
- Mundo: terreno com ruído, floresta procedural, cabana, torre, caminhão, gerador,
  rochas, pegadas.
- Colisão por caixas e círculos, com checagem vertical para não bloquear o piso da torre.
- Estado centralizado da porta, com geometria atualizada somente por `world_set_door`.
- Motor de áudio sintetizado (vento, drone, pisadas, porta, rangido, rádio, pancada
  distante, subida de tensão).
- Jogo com relógio de turno, flags narrativas, eventos de terror, legendas de rádio e notas.
- Quatro finais e tempo limite.
- Mapa, pausa, menu e tela de controles.
- Backend X11 para desktop.
- Modos `--snapshot`, `--run` e `--demo-audio`.
- Testes automatizados, sanitizers e documentação.

### Corrigido durante o desenvolvimento
- Interação escolhia o objeto errado quando dois estavam no alcance. Agora é o mais próximo.
- Colisão com árvore falhava exatamente no centro do tronco.
- ESC em jogo voltava ao menu e perdia o turno. Agora abre a pausa.
- Lanterna e luzes estavam escuras demais para a cena. Ajustadas após inspeção das capturas.
- Mapa tinha escala pequena e mostrava uma linha falsa entre torre e cabana.

### Não incluído
- Backend Xbox 360 (ver `BUILD_XBOX360.md`).
- Saída de áudio em tempo real.
- Suporte a gamepad.
