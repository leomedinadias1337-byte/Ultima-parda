# POSTO CORVO

Jogo de terror psicológico em primeira pessoa, escrito em C99 do zero, com renderização
por software. Um turno noturno de vigilância numa torre de observação isolada na Serra do Corvo.

Toda a história, personagens, textos, cenário e eventos são originais deste projeto.

## Premissa

Você substitui Helena Varga, responsável pelo posto, que se afastou sem explicação. O turno
vai das 21h às 06h. Você tem um caminhão, uma cabana com gerador e rádio, e uma torre de
observação do outro lado da floresta. A base não responde perguntas sobre o posto.

Nada acontece de forma gratuita. Pegadas aparecem, uma porta se abre sozinha, um eco no rádio
repete sua posição, uma silhueta surge entre as árvores, e o caderno de registro muda ao longo
da noite.

## Controles

| Ação | Teclado |
|---|---|
| Andar | W A S D |
| Olhar | Setas |
| Correr | Shift (segurado) |
| Interagir | E ou Espaço |
| Lanterna | F |
| Mapa | M (fecha com M ou ESC) |
| Pausa | ESC |
| Escolher opção no rádio da torre | 1, 2, 3 |
| Fechar nota | ENTER, E ou ESC |

Ainda não há suporte a controle Xbox 360. Veja `PORTING_NOTES.md`.

## Progressão

1. Ler a prancheta do caminhão.
2. Ligar o gerador (a energia não é automática).
3. Acender a lamparina e ouvir o rádio da cabana.
4. Ler o caderno de registro. Ele muda depois que você sobe a torre.
5. Subir a torre pela escada (E na base) e voltar pela saída da plataforma.
6. Quando a base confirmar o chamado final (depois de duas silhuetas e perto de 02h30), o
   rádio da torre oferece três escolhas.

## Finais

- **Descer e entregar o posto.** Escolha 1, depois volte ao caminhão e interaja com ele.
- **Amanhecer na torre.** Escolha 2.
- **O chamado.** Escolha 3. Siga a voz até o ponto onde a silhueta apareceu por último.
- **Turno encerrado.** Se você não decidir nada, o turno acaba às 06h.

## Estrutura do projeto

```
src/vec.h         vetores, ruído determinístico, gerador pseudoaleatório
src/render.*      rasterizador por software: recorte no plano próximo, z-buffer, névoa
src/font.*        fonte bitmap 5x7 (somente maiúsculas e pontuação básica)
src/world.*       terreno, floresta procedural, cabana, torre, caminhão, colisão, desenho
src/audio.*       síntese de áudio em memória (vento, drone, pisadas, porta, rádio)
src/game.*        estado, jogador, interações, eventos de terror, textos, finais
src/platform.h    interface de plataforma (janela, entrada, apresentação, tempo)
src/platform_x11.c  backend X11 (desktop)
src/main.c        ponto de entrada, modos de captura, execução sem janela, exportação WAV
tests/test_core.c  testes automatizados
docs/             capturas de tela e saída dos testes
```

O núcleo (`render`, `world`, `audio`, `game`) não depende de plataforma. Só `platform_x11.c`
usa X11.

## Como compilar e rodar

Requer gcc ou clang, cabeçalhos do X11 (`libx11-dev`) e make.

```sh
make                # compila build/posto_corvo
./build/posto_corvo # abre a janela (320x200 ampliado 3x)
make test           # testes automatizados e capturas de cena
make sanitize       # testes com AddressSanitizer e UBSan
```

Modos de verificação, sem janela:

```sh
./build/posto_corvo --snapshot quadro.ppm cabin   # cenas: menu, outside, cabin, tower, map
./build/posto_corvo --run 3000                     # 3000 quadros com entrada aleatória
./build/posto_corvo --demo-audio audio.wav         # 20 s do motor de áudio em WAV
```

## O que está implementado

- Exploração em primeira pessoa com colisão contra paredes, móveis, troncos e pedras.
- Floresta procedural com 800 árvores (dois tipos, variação de escala), terreno ondulado e
  estrada de terra.
- Cabana com porta de estado centralizado, mobília, lamparina, rádio e caderno.
- Torre de observação com escada (teleporte com transição), sala interna e rádio.
- Caminhão com prancheta, gerador, lanterna portátil com feixe direcional.
- Relógio de turno (21h–06h), com 1 minuto de jogo a cada 0,6 s reais.
- Eventos de terror condicionados a flags, horário, posição e cooldown entre sustos:
  pegadas, porta que se abre sozinha, eco no rádio, silhueta distante, chamado final.
- Radio e diálogos como legendas diegéticas. Não há HUD de objetivos.
- Mapa com estrada, cabana, torre e posição do jogador.
- Pausa, menu e tela de controles.
- Quatro finais e tempo limite.

## Limitações conhecidas

- **Sem som em tempo real.** O motor de áudio sintetiza PCM e o jogo dispara os efeitos, mas
  este ambiente não tem ALSA, PulseAudio nem outro dispositivo de saída, então nada é tocado
  ao vivo. `--demo-audio` exporta um trecho em WAV para inspeção.
- **Gráficos procedurais e simples.** Não há modelos nem texturas externos. Tudo é formado por
  caixas, cones e quadrados, com sombreamento por face.
- **Sem Xbox 360.** Nenhum build para o console foi feito. Ver `BUILD_XBOX360.md`.
- **Sem save.** O turno inteiro dura cerca de 5 minutos e meio de jogo real, então
  não foi necessário.
- **Sem controle de gamepad** nesta versão.
- **Iluminação por triângulo.** Cada triângulo recebe uma cor fixa, e não há sombras
  projetadas. A lanterna e as lâmpadas são luzes pontuais simplificadas.
- **Conteúdo curto.** Cerca de 30 minutos para completar o turno. Há quatro finais, mas nenhum
  deles foi revisado em playtest humano.
