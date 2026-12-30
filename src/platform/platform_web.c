/* Sinal Perdido no navegador (Emscripten / WebAssembly).
   Video: canvas 960x540 (escalado pelo CSS da pagina).
   Audio: WebAudio, 22050 Hz mono (formato nativo do motor).
   Teclado: setas/WASD, Enter, Esc, M (mapa), E (usar), Q/R (virar a sala = LB/RB).
   Progresso: salvo no localStorage do navegador (chave "sinal_perdido_save"). */
#include <emscripten.h>
#include <emscripten/html5.h>
#include <stdint.h>
#include <string.h>
#include "engine/engine.h"
#include "engine/audio.h"
#include "platform/platform.h"

static uint32_t fb[SCREEN_W * SCREEN_H];
static uint32_t rgba[SCREEN_W * SCREEN_H];
static Audio audio;
static double last;
static char lbuf[128];

/* ---------- JavaScript ---------- */
EM_JS(void, js_iniciar, (void), {
    const c = document.getElementById('canvas');
    Module.ctx2d = c.getContext('2d');
    Module.img = Module.ctx2d.createImageData(960, 540);
});

EM_JS(void, js_pixels, (const uint32_t *px), {
    const img = Module.img;
    const src = new Uint32Array(HEAPU32.buffer, px, 960 * 540);
    new Uint32Array(img.data.buffer).set(src);   /* ja vem em RGBA (little endian) */
    Module.ctx2d.putImageData(img, 0, 0);
});

EM_JS(void, js_audio, (const int16_t *pcm, int n), {
    const a = Module.actx;
    if (!a) return;                                 /* so toca depois de um clique/tecla */
    const buf = a.createBuffer(1, n, 22050);
    const f = buf.getChannelData(0);
    const base = pcm >> 1;
    for (let i = 0; i < n; i++) f[i] = HEAP16[base + i] / 32768;
    const src = a.createBufferSource();
    src.buffer = buf;
    src.connect(a.destination);
    const agora = a.currentTime;
    if (!Module.anext || Module.anext < agora) Module.anext = agora + 0.05;
    if (Module.anext - agora > 0.25) return;        /* atraso demais: descarta, nao acumula */
    src.start(Module.anext);
    Module.anext += n / 22050;
});

EM_JS(void, js_salvar, (const char *s), {
    try { localStorage.setItem('sinal_perdido_save', UTF8ToString(s)); } catch (e) {}
});

EM_JS(int, js_ler, (char *buf, int n), {
    let s = null;
    try { s = localStorage.getItem('sinal_perdido_save'); } catch (e) {}
    if (!s) return 0;
    stringToUTF8(s, buf, n);
    return 1;
});

EM_JS(void, js_liberar_audio, (void), {
    if (!Module.actx) {
        const Ctx = window.AudioContext || window.webkitAudioContext;
        if (Ctx) Module.actx = new Ctx();
    }
    if (Module.actx && Module.actx.state === 'suspended') Module.actx.resume();
});

/* ---------- salvamento ---------- */
static void salvar(const char *s) { js_salvar(s); }

static const char *carregar(void)
{
    if (!js_ler(lbuf, sizeof lbuf)) return NULL;
    return lbuf;
}

/* ---------- teclado ---------- */
static Key tecla_do_codigo(const char *c)
{
    if (!strcmp(c, "ArrowUp")) return K_UP;
    if (!strcmp(c, "ArrowDown")) return K_DOWN;
    if (!strcmp(c, "ArrowLeft")) return K_LEFT;
    if (!strcmp(c, "ArrowRight")) return K_RIGHT;
    if (!strcmp(c, "KeyW")) return K_W;
    if (!strcmp(c, "KeyS")) return K_S;
    if (!strcmp(c, "Enter") || !strcmp(c, "NumpadEnter")) return K_ENTER;
    if (!strcmp(c, "Escape") || !strcmp(c, "Backspace")) return K_ESC;
    if (!strcmp(c, "KeyM")) return K_M;
    if (!strcmp(c, "KeyE")) return K_E;
    if (!strcmp(c, "KeyQ")) return K_Q;   /* LB: virar a sala para a esquerda */
    if (!strcmp(c, "KeyR")) return K_R;   /* RB: virar a sala para a direita */
    return K_COUNT;
}

static EM_BOOL on_key(int type, const EmscriptenKeyboardEvent *e, void *u)
{
    (void)u;
    js_liberar_audio();
    Key k = tecla_do_codigo(e->code);
    if (k == K_COUNT) return EM_FALSE;
    game_key(k, type == EMSCRIPTEN_EVENT_KEYDOWN);
    return EM_TRUE;   /* impede a rolagem da pagina com as setas */
}

/* ---------- quadro ---------- */
static void quadro(void)
{
    double t = emscripten_get_now() / 1000.0;
    float dt = (float)(t - last);
    last = t;
    if (dt > 0.05f) dt = 0.05f;
    game_frame(dt);
    renderer_frame(fb);
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
        uint32_t c = fb[i] & 0x00FFFFFFu;
        rgba[i] = ((c >> 16) & 0xFFu) | (c & 0xFF00u) | ((c & 0xFFu) << 16) | 0xFF000000u;
    }
    js_pixels(rgba);

    int id;
    while ((id = game_sfx_next()) >= 0) audio_play(&audio, id);
    int16_t pcm[AUDIO_RATE / 60 + 8];
    audio_render(&audio, pcm, AUDIO_RATE / 60);
    js_audio(pcm, AUDIO_RATE / 60);
}

int main(void)
{
    js_iniciar();
    if (!renderer_init("assets")) {
        emscripten_log(EM_LOG_ERROR, "Sinal Perdido: recursos nao carregaram");
        return 1;
    }
    game_set_save_fn(salvar);
    game_set_load_fn(carregar);
    game_init();
    audio_init(&audio, 2463534242u);
    emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, 1, on_key);
    emscripten_set_keyup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, 1, on_key);
    last = emscripten_get_now() / 1000.0;
    emscripten_set_main_loop(quadro, 60, 1);
    return 0;
}
