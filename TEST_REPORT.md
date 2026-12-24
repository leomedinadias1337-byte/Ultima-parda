# TEST_REPORT — campanha linear de 14 dias

## Validação da revisão

- Build desktop C99 com `-Wall -Wextra -Wpedantic`: **PASS**.
- `make test`: **PASS**.
- `make sanitize` com AddressSanitizer e UndefinedBehaviorSanitizer: **PASS**.
- Campanha: 14 dias, exatamente 40 documentos e distribuição cronológica esperada: **PASS**.
- Áreas: 14 setores obrigatórios, um mirante opcional e torre como base: **PASS**.
- Sepulturas opcionais: 10: **PASS**.
- Carro percorre a chegada e chega inteiro à torre, sem estado de avaria: **PASS**.
- Mapa modal abre e fecha por comando: **PASS**.
- Nome do local só é descoberto por proximidade: **PASS**.
- Documento de dia futuro não pode ser coletado antecipadamente: **PASS**.
- Progresso diário bloqueado até recolher todos os documentos, fotografar a evidência e retornar à torre: **PASS**.
- Foto extra opcional na cabana (a partir do dia 4): **PASS**.
- Foto final inicia perseguição apenas após os quatro documentos do dia 14: **PASS**.
- Rede de trilhas, densidade de árvores e coordenadas do mapa expandido: **PASS**.
- Sanitizers não apontaram acesso inválido, overflow detectável ou vazamento nos testes: **PASS**.

## Capturas

As imagens em `previews/` foram geradas pelo executável desktop do próprio jogo: mapa em tela cheia, floresta junto à torre, interiores da guarita e da cabana, sepultura, visão em primeira pessoa do carro e homem da perseguição final. As imagens foram inspecionadas visualmente e os enquadramentos do mapa, carro e perseguição foram corrigidos antes desta revisão final.

## Performance e Xbox 360

- O culling/LOD de árvores permanece ativo e a colisão de árvores ganhou um filtro de distância antes do cálculo de distância completo.
- A resolução de desempenho é 320×200; RB alterna para 640×400 no backend Xenon.
- A apresentação Xenon espera o intervalo de 1/60 s quando o quadro termina antes desse limite. Isso configura uma meta de até 60 FPS, não comprova 60 quadros constantes.
- **Não foi possível compilar o `.elf32` neste ambiente**: `DEVKITXENON`/`xenon-gcc` não estão instalados.
- **Não foi testado em Xbox 360 real**. Framebuffer, controles e taxa de quadros precisam de validação no console.

## Observações de escopo

- A revisão atual é o jogo C para desktop e a base do port Xbox 360.
- Não é a versão HTML5/mobile.
- Não há áudio gravado nem salvamento persistente nesta revisão.
