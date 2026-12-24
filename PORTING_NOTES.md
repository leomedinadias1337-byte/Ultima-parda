# Notas de portabilidade

## Decisões

- **Renderização em software.** O Xbox 360 não tem pipeline fixo que se encaixe no
  motor. Um rasterizador próprio, de 320x200, mantém o comportamento idêntico em qualquer
  plataforma e evita dependência de API gráfica.
- **Sem bibliotecas externas.** Não há SDL, OpenGL, Unity nem middleware de áudio.
- **Relógio de simulação independente.** O jogo avança com `dt` recebido do chamador. Assim
  o mesmo código roda em tempo real e em modo determinístico (`--run`, testes).
- **Entrada abstraída.** Os bits de `IN_*` são preenchidos pela plataforma. O jogo não sabe
  de teclado ou gamepad.
- **Determinismo.** Todo sorteio passa por `Rng` do jogo, com semente. Não há `rand()`.

## Pontos de atenção para o console

- **Endianness.** Os buffers são 0xRRGGBB em `uint32_t` nativo. A conversão para o formato
  de scanout deve ser feita só na apresentação, não no núcleo.
- **Alinhamento.** Os vetores `V3` são três `float` consecutivos. Não há SIMD.
- **Ponto flutuante.** O rasterizador usa `float` e `sinf`/`cosf`/`sqrtf`. Em Xenon a
  performance dessas funções precisa ser medida antes de qualquer otimização.
- **Limites de memória.** `render_init` aloca 320×200×(4+4) bytes (cerca de 512 KB). `World`
  tem tamanho fixo: até 220 sólidos e 800 árvores. Ainda não medi o `sizeof(World)` nem o
  consumo real em hardware.
- **Áudio.** `audio_render` produz 22050 Hz mono 16 bits. Qualquer backend de áudio deve
  consumir esse formato, sem alterar o núcleo.
- **Caminhos de arquivo.** O jogo não lê arquivos. O único acesso a disco está em
  `main.c` (captura PPM, WAV), que não faz parte do alvo final.

## Risco aberto

O desempenho real no Xbox 360 é desconhecido. No desktop de referência (um núcleo de Xeon
genérico, sem otimização específica) a média ficou em cerca de 3,4 ms por quadro. A CPU
Xenon é um núcleo PowerPC de ordem simples, sem SIMD como SSE, então esse número não se
transfere. Se a cena ficar lenta, as primeiras medidas úteis são: reduzir o raio de terreno
(`GROUND_CELLS`), reduzir a distância de desenho de árvores (`draw_dist`) e limitar as
árvores desenhadas por quadro.
