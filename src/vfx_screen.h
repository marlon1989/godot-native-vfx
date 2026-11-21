#ifndef VFX_SCREEN_H
#define VFX_SCREEN_H

#include "vfx.h"

float vfx_screen_amplitude(const VfxScreen *s, int elapsed);
Vector2 vfx_screen_shake(const VfxScreen *s, unsigned int effect_seed, int layer, int elapsed);
void vfx_screen_draw(const VfxEffect *e, int frame, RenderTexture2D scene, RenderTexture2D out);
void vfx_screen_shutdown(void);
const char *vfx_screen_warning(void);
void vfx_screen_test_force_incomplete(int on);

#endif
