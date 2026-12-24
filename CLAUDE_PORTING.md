# Notas de portabilidade - Turno da Cinza

Este projeto continua em C99, com engine independente de plataforma e backends separados. A versao Xbox deve usar LibXenon/DevKitXenon, sem SDL, OpenGL, Unity ou Unreal.

- Mantenha `src/engine/` independente de headers do sistema.
- Mantenha `usb_do_poll()` e `get_controller_data()` em `platform_xenon.c`.
- Use `mftb()`/`tb_diff_usec()` para relogio do backend Xenon.
- Mantenha o framebuffer de software e o blit tiled do backend existente.
- Nao adicione alocacoes dinamicas por quadro.
- Verifique limites de triangulos e consumo de memoria ao alterar a cena.
- `platform_audio_write()` continua sem implementacao de hardware; nao declare som funcional no Xbox ate validar o caminho PCM.
- A compilacao deve ser feita posteriormente com `make -f Makefile.xenon` em ambiente DevKitXenon.

Esta entrega nao foi compilada nem testada em console.
