# Changelog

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
