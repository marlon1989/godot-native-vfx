#ifndef VFX_LAYER_H
#define VFX_LAYER_H

#include "vfx.h"

static inline int vfx_layer_live(const VfxLayer *l, int frame)
{
    return frame >= l->start && (l->end == 0 || frame < l->end);
}

Texture2D vfx_sheet_texture(const char *name);
long long vfx_sim_steps(void);

#endif
