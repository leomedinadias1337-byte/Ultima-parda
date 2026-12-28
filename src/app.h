#ifndef APP_H_INCLUDED
#define APP_H_INCLUDED
#include <stdint.h>
#include "input.h"

/* Camada portável entre o jogo e a plataforma (PC ou Xbox 360).
   A plataforma: 1) chama app_frame a cada quadro; 2) mostra app_fb();
   3) envia app_audio() ao driver de som; 4) salva/carrega o progresso quando pedido. */

#define APP_W 320
#define APP_H 240

void app_init(uint32_t seed);
void app_frame(const Input* in, float dt);
const uint32_t* app_fb(void);                  /* APP_W*APP_H, 0x00RRGGBB */
void app_audio(int16_t* out, int n);           /* 22050 Hz mono */

int  app_take_save(uint8_t* buf, int cap);     /* >0 bytes a gravar; 0 nada a fazer */
int  app_wants_load(void);                     /* 1 = plataforma deve chamar app_load */
void app_load(const uint8_t* buf, int len);    /* len 0 = nada gravado */
int  app_wants_quit(void);

/* Texto de tudo que está na tela, para teste no PC. Retorna bytes escritos. */
int  app_describe(char* out, int cap);

#endif
