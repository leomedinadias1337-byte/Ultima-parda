/* ESQUELETO DO XBOX 360 — NÃO COMPILADO COM O DEVKIT, NÃO TESTADO NO CONSOLE.
   Tudo que depende do libXenon está marcado com TODO(libxenon). O resto usa só
   app.h, input.c e audio_out.c, que são verificados no PC (make test).

   Ordem por quadro (60 Hz): ler controle -> app_frame -> apresentar vídeo ->
   enviar áudio -> salvar/carregar se pedido. Tudo numa thread, sem alocação dinâmica. */
#include <stdint.h>
#include "app.h"
#include "audio_out.h"

#define FRAME_SAMPLES (22050 / 60 + 1)   /* 22050 Hz mono por quadro */
#define FRAME_BYTES (4 * (48000 / 60 + 4))

static Input IN;
static uint32_t prev_raw;
static int16_t mono[FRAME_SAMPLES];
static uint8_t stereo[FRAME_BYTES];
static Resampler rs;
static uint8_t save_buf[512];

/* TODO(libxenon): apresentar o framebuffer 320x240 (0x00RRGGBB) na tela.
   Conversão para o formato da superfície e ampliação inteira com bordas pretas
   devem seguir a camada de vídeo que já funciona no projeto de referência. */
static void video_present(const uint32_t* fb) {
    (void)fb;
}

/* TODO(libxenon): ler o controle 0 (raw = botões XINPUT, lx/ly/rx/ry = analógicos). */
static void pad_poll(void) {
    uint32_t raw = 0;
    int lx = 0, ly = 0, rx = 0, ry = 0;
    input_from_pad(&IN, raw, prev_raw, lx, ly, rx, ry);
    prev_raw = raw;
}

/* TODO(libxenon): entregar stereo[0..n) ao driver de som. Já vem em 48 kHz estéreo,
   little endian. A troca de bytes é obrigatória no driver do libXenon. */
static void audio_push(const uint8_t* bytes, int n) {
    (void)bytes; (void)n;
}

/* TODO(libxenon): persistência. Opções: memória (perde ao desligar) ou bloco
   de dados dentro do executável. Não há sistema de arquivos no console. */
static int storage_write(const uint8_t* b, int n) { (void)b; (void)n; return 0; }
static int storage_read(uint8_t* b, int cap) { (void)b; (void)cap; return 0; }

void xenon_init(void) {
    app_init(0x5E1A1u);              /* semente fixa; TODO: usar o relógio */
    resampler_reset(&rs);
}

/* Laço principal: chamado uma vez por quadro vertical (~60 Hz). */
void xenon_frame(float dt) {
    pad_poll();
    app_frame(&IN, dt);
    video_present(app_fb());

    app_audio(mono, FRAME_SAMPLES);
    int nb = resampler_run(&rs, mono, FRAME_SAMPLES, stereo, FRAME_BYTES);
    audio_push(stereo, nb);

    int ns = app_take_save(save_buf, sizeof save_buf);
    if (ns > 0) storage_write(save_buf, ns);
    if (app_wants_load()) {
        int len = storage_read(save_buf, sizeof save_buf);
        app_load(save_buf, len);
    }
}
