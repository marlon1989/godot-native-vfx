#ifndef VFX_3D_H
#define VFX_3D_H

#include "vfx_tex3d.h"
#include "vfx_particles3d.h"
#include "vfx_trail3d.h"

void vfx_3d_draw(const VfxEffect *e, const VfxSim3d *sims, const VfxTrailSim3d *trails, int frame);

#endif
