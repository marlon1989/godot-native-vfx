#ifndef VFX_SCREEN_H
#define VFX_SCREEN_H

#include "vfx.h"

float vfx_screen_amplitude(const VfxScreen *s, int elapsed);
Vector2 vfx_screen_shake(const VfxScreen *s, unsigned int effect_seed, int layer, int elapsed);
typedef struct { RenderTexture2D scene, out; float zoom; } VfxScreenPass;
void vfx_screen_draw(const VfxEffect *e, int frame, VfxScreenPass pass);
void vfx_screen_shutdown(void);
const char *vfx_screen_warning(void);
void vfx_screen_test_force_incomplete(int on);

#endif
