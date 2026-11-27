#ifndef VFX_3D_H
#define VFX_3D_H

#include "vfx_tex3d.h"
#include "vfx_particles3d.h"
#include "vfx_trail3d.h"

typedef struct {
    const VfxEffect *effect;
    const VfxCamera *camera;
    const VfxSim3d *sims;
    const VfxTrailSim3d *trails;
} Vfx3dView;

void vfx_3d_draw(const Vfx3dView *v, int frame);

#endif
