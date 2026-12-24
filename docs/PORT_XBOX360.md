# Port para Xbox 360

O nucleo (`src/engine/`) gera um framebuffer 0x00RRGGBB, recebe `InputState` e gera o som (`audio_pull`).
`platform_xenon.c` cuida do video (tiles 32x32), do controle e do envio de som. Nenhuma chamada de libXenon esta em `src/engine/`.

    export DEVKITXENON=/usr/local/xenon
    export PATH="$PATH:$DEVKITXENON/bin:$DEVKITXENON/usr/bin"
    make -f Makefile.xenon

## Estado (honesto)
- O codigo do port existe, mas NAO foi compilado com libXenon nem rodado em console.
- O build de PC passa (make, make test, make sanitize).
- Nao ha como provar aqui que o xenon.elf roda: sem toolchain, sem console.

## Botao do meio
Em `main.c`, o botao do meio (campo `pad_guide`, que vem de `logo` no libXenon) abre o menu do console:
- A: continuar
- X: ir para o inicio do Xbox. Implementado como `platform_reboot()` (reinicia o console).
  Nao existe, em homebrew, uma chamada que abra o dashboard. Depende de como o seu RGH/JTAG
  e o XeLL estao configurados: pode voltar ao dashboard ou parar no XeLL. Nao foi testado.
- Y: desligar.
Os nomes dos campos do controle (`logo`, `s1_x`, `lt`, ...) vieram do codigo de port existente e precisam ser conferidos no cabecalho da libXenon que voce usar.

## Som
`audio_pull` gera 22050 Hz, 16 bits, mono. Por quadro de 60 FPS, sao 367 amostras.
`platform_xenon.c` tem `platform_audio_write` vazio. Falta ligar essas amostras a uma saida de audio do console.
A API de audio do libXenon nao foi verificada aqui. Nao invente uma: confira no codigo da libXenon.

## Desempenho
- Medido no PC virtual: 640x400 internos, 11 a 19 ms por quadro. 960x600: cerca de 40 ms.
- O Xenon tem um nucleo PowerPC por thread mais lento que este PC. Sem medir no console, nao ha como afirmar 60 FPS.
- A resolucao muda sozinha (640x400 e 320x200) quando o quadro passa de 16 ms. RB troca a resolucao na mao.
- O fish eye adiciona uma passagem de copia por pixel. Se o console nao der 60 FPS, o primeiro corte e desligar o fish eye (Y) ou ir para 320x200.
- Threads de hardware: `renderer_parallel` ainda e serial no Xenon. E o primeiro candidato a ganho depois que o build existir.

## Pontos de atencao
- Conferir ordem de canais, pitch e flush do framebuffer no video real.
- Os itens novos tem modelos 3D simples, desenhados so com caixas, cilindros e esferas.
