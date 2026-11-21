#ifndef VFX_TRAIL3D_H
#define VFX_TRAIL3D_H

#include "vfx.h"

typedef struct { float c[3], h[3]; } VfxSeg;

typedef struct { VfxSeg seg[VFX_TRAIL3D_MAX]; int count; } VfxTrailSim3d;

typedef struct { Vector3 p; float uv[2]; float scale; unsigned char rgba[4]; } VfxTrailVtx;

typedef struct { const VfxTrail3d *t; const VfxTrailSim3d *s; Vector3 cam; int frame; } VfxTrailView;

void vfx_trail3d_reset(VfxTrailSim3d *s);
void vfx_trail3d_step(VfxTrailSim3d *s, const VfxEffect *e, const VfxLayer *l, int frame);
int vfx_trail3d_strip(const VfxTrailView *v, VfxTrailVtx *out);
void vfx_trail3d_draw(const VfxTrailView *v, int linear);
const VfxTrailSim3d *vfx_layer_trail3d(int layer);

#endif
