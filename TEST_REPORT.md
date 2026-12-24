# TEST_REPORT — campanha linear de 14 dias / pacote de fundação

## Validação desta etapa

- Build desktop C99 com `-Wall -Wextra -Wpedantic`: **PASS**.
- `make test`: **PASS**.
- `make sanitize` com AddressSanitizer e UndefinedBehaviorSanitizer: **PASS**.
- Campanha: 14 dias, 40 documentos e distribuição cronológica: **PASS**.
- Áreas: 14 setores obrigatórios, mirante opcional e torre-base: **PASS**.
- Sepulturas opcionais: 10: **PASS**.
- Chegada do carro e progressão diária: **PASS**.
- Bloqueio de documentos futuros, foto e relatório diário: **PASS**.
- Cache de `ground_y` das 8.400 árvores comparado com `world_height` em teste automatizado: **PASS**.
- Grade espacial de colisão: **PASS**; no ponto de teste foram examinados 276 candidatos contra 25.200 verificações do algoritmo de varredura completa em três passes (redução de 98,9% nas verificações candidatas daquele caso).
- Sanitizers sem erro nos testes executados: **PASS**.
- Quatro trilhas originais e três efeitos protótipos gerados como WAV mono 22,05 kHz/16-bit: **PASS (assets gerados)**.

## Xbox 360

- Makefile Xenon revisado para ter `-O2` como baseline e não presumir `-mtune=cell`, `-ffast-math` ou unrolling forçado.
- `DEVKITXENON` e `xenon-gcc` não estão instalados neste ambiente.
- **Não foi gerado ELF32 e não houve teste em Xbox 360 real.**
- Framebuffer Xenos tiled, stride, alias de memória, flush, controle e taxa de quadros ainda precisam de validação no hardware.
- 30 FPS é a primeira meta; 60 FPS somente poderá ser afirmado depois de medição sustentada no console.

## Áudio

- Os WAVs são composições e efeitos originais de pré-produção.
- **O áudio não está integrado ao executável e não toca durante o jogo.**
- A camada de reprodução precisa ser escolhida e comprovada em libXenon antes de integrar as trilhas.

## Escopo ainda pendente

- UV e texturas no rasterizador.
- Binning de triângulos por faixa/tile e medição por fase.
- Culling espacial visual por chunks; ampliar a grade de colisão para pedras, cercas e props.
- Correção visual validada de câmera/interiores em todas as áreas.
- Modelos, terrenos e texturas finais.
- Rádio funcional, diálogos completos e sistema de áudio.
- Salvamento persistente.
- ELF32 e QA em hardware Xbox 360.

Este pacote é uma **base de desenvolvimento com plano de produção e assets iniciais**, não o jogo final.
