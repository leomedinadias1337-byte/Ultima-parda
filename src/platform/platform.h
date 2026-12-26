#ifndef PONTOCEGO_PLATFORM_H
#define PONTOCEGO_PLATFORM_H
#include "engine/engine.h"
bool platform_init(Platform *p, int width, int height);
void platform_poll(Platform *p, InputState *in);
void platform_present(Platform *p, const uint32_t *pixels, int width, int height);
double platform_time(void);
void platform_shutdown(Platform *p);
#ifndef PONTOCEGO_XENON
void platform_sleep_ms(int ms);
#endif
#ifdef PONTOCEGO_XENON
void platform_reboot(void);
bool platform_has_pad(void);
void platform_idle(void);
void platform_power_off(void);
#endif
#endif
