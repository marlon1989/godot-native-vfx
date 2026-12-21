#ifndef VFX_PARTICLES3D_H
#define VFX_PARTICLES3D_H

#include "vfx.h"

typedef struct {
    int slot;
    float pos[3], vel[3];
    float age, life;
    float base;
    float size[3];
    float rgba[4];
    float angle;
    float radial, damp;
    float influence;
    float ex[3], ey[3];
} VfxP3d;

typedef struct {
    VfxP3d p[VFX_MAX_PARTICLES];
    int count;
    unsigned int rng, initial_rng;
} VfxSim3d;

void vfx_p3d_reset(VfxSim3d *s, unsigned int effect_seed, int layer);
void vfx_p3d_step(VfxSim3d *s, const VfxEffect *e, const VfxLayer *l, int frame);
void vfx_p3d_origin(const float *transform, const float *velocity, int frame, float *out);
const float *vfx_layer_velocity(const VfxEffect *e, const VfxLayer *l);
const VfxSim3d *vfx_layer_sim3d(int layer);

#endif
