/* Interno do runtime (Fase 6G): a camada está ativa no quadro? Vale desde o start e, com end, até o quadro end − 1.
 * Depois do end a camada não simula, não desenha, não emite e não conta partículas vivas. */
#ifndef VFX_LAYER_H
#define VFX_LAYER_H

#include "vfx.h"

static inline int vfx_layer_live(const VfxLayer *l, int frame)
{
    return frame >= l->start && (l->end == 0 || frame < l->end);
}

#endif
