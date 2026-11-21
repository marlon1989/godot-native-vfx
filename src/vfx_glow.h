#ifndef VFX_GLOW_H
#define VFX_GLOW_H

#include "vfx.h"

int vfx_glow_apply(const VfxGlow *g, RenderTexture2D scene, RenderTexture2D dst);
void vfx_glow_shutdown(void);
const char *vfx_glow_warning(void);
void vfx_glow_test_force_incomplete(int on);

extern const char *const VFX_GLOW_BLUR_SRC;
extern const char *const VFX_GLOW_UP_SRC;
extern const char *const VFX_GLOW_ADD_SRC;

#endif
