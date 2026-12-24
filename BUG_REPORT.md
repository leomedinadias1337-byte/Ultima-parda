# TURNO DA CINZA — auditoria visual e correções

## Correções aplicadas

1. **HUD intrusivo em primeira pessoa — corrigido.** Foram removidos do gameplay os textos fixos de objetivo, estado da lanterna, instruções de movimento, prompt de interação, mira central e caixas de mensagens narrativas. Menu, tela de pausa e encerramento continuam com texto por serem interfaces próprias, não HUD permanente durante a exploração.
2. **Objetivos sem mapa dedicado — corrigido.** `M` no teclado / `Y` no controle abre o mapa. O mapa mostra o trajeto, os marcos e o destino atual. Enquanto está aberto, o jogador não anda nem interage.
3. **Mapa sem rota e sem destino legível — corrigido.** Foram adicionados segmentos conectando caminhonete, cabana, gerador e torre, além do nome do destino atual.
4. **FOV e iluminação usando projeções diferentes — corrigido.** O FOV foi ampliado moderadamente ao reduzir o fator focal de `0.82` para `0.74`; a reconstrução de raios usada na iluminação foi sincronizada com o mesmo fator. Isso evita distorções e iluminação incoerente após a mudança.
5. **Câmera da torre voltada para a parede — corrigido.** Ao subir, a câmera agora olha para a abertura de observação, em vez de apontar para o fundo fechado.
6. **Entrada da cabana muito próxima da mesa — corrigido.** O ponto inicial foi recuado para dar espaço de leitura ao interior e manter o rádio dentro do alcance de interação.
7. **Cenas excessivamente subexpostas — melhorado.** O ambiente recebeu luz-base maior e os parâmetros da luz lunar/lanterna foram ajustados para melhorar a leitura sem remover a atmosfera noturna.
8. **Cobertura de regressão insuficiente — melhorado.** Foram acrescentados testes para abrir/fechar o mapa, impedir movimento com o mapa aberto e validar a orientação da câmera na torre.

## Capturas de evidência

- `evidence/01_antes_hud_textos_fixos.png`: estado original com objetivo, lanterna, mira, mensagem e controles ocupando a primeira pessoa.
- `evidence/02_primeira_pessoa_exterior_corrigida.png`: render atual no exterior sem HUD fixo.
- `evidence/03_mapa_objetivo.png`: mapa atual com rota e destino atual.
- `evidence/04_cabana_corrigida.png`: interior após recuar o ponto de entrada e ajustar iluminação.
- `evidence/06_antes_camera_torre.png`: orientação antiga, voltada para a parede interna.
- `evidence/05_torre_corrigida.png`: orientação corrigida, voltada para a abertura e a floresta.

As imagens são capturas PPM convertidas para PNG a partir do próprio renderizador do jogo compilado, em modos de snapshot. Não são artes conceituais nem capturas de um Xbox 360 real.

## Verificações executadas

- `make`: **PASS** (compilação desktop X11, sem warnings do compilador nesta execução).
- `make test`: **PASS** (testes de progressão e regras).
- `make sanitize`: **PASS** (AddressSanitizer + UndefinedBehaviorSanitizer nos testes).
- Snapshots de exterior, mapa, cabana e torre: **PASS**.
- Benchmark de renderização desktop (300 quadros):
  - supersampling 2 / 640×400: média 14,94 ms, pior quadro 71,74 ms;
  - supersampling 3 / 960×600: média 29,27 ms, pior quadro 100,94 ms.
  O modo 3x não sustenta 60 FPS neste ambiente; o modo 2x tem média próxima do orçamento de 16,67 ms, mas ainda apresentou picos. É necessário otimizar antes de prometer desempenho estável.

## Pendências conhecidas — não declarar como resolvidas

1. **Build Xbox 360 não validado.** `make -f Makefile.xenon` não chegou à compilação porque `DEVKITXENON` não está configurado neste ambiente (o Makefile tentou incluir `/rules`). É necessário SDK/libXenon instalado para validar o ELF.
2. **Áudio no Xbox 360 ainda não sai pelo hardware.** `platform_xenon.c` mantém `platform_audio_write()` como stub; a síntese dos efeitos existe, mas falta implementar a entrega do buffer usando uma API de áudio verificada do SDK.
3. **Desempenho ainda precisa de otimização.** O benchmark acima mostra picos e média acima do alvo em 3x; não foi feito teste de FPS em console.
4. **Qualidade dos assets.** Os ambientes ainda usam geometria procedural low-poly e materiais simples. As correções desta etapa são de HUD, navegação, câmera e renderização; não equivalem a uma substituição completa dos modelos por assets de alta definição.

## Controles relevantes

- `M` / `Y`: abrir ou fechar mapa.
- `E` / `A`: interagir quando estiver próximo de um objeto.
- `F` / `X`: lanterna.
- `WASD` / analógico esquerdo: movimento.
- Mouse / analógico direito: câmera.
- `Esc` / `Start`: pausar.
