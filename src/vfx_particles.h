#ifndef VFX_PARTICLES_H
#define VFX_PARTICLES_H

#include "vfx.h"

typedef struct { float x, y, vx, vy, gv, age, life, gravity, scale; } VfxParticle;

typedef struct {
    VfxParticle p[VFX_MAX_PARTICLES];
    int count;
    unsigned int rng;
    float acc;
} VfxSim;

unsigned int vfx_rng_next(unsigned int *state);
int vfx_curve_index(float t);
unsigned int vfx_layer_seed(unsigned int effect_seed, int layer);
void vfx_sim_reset(VfxSim *s, unsigned int effect_seed, int layer);
void vfx_sim_step(VfxSim *s, const VfxParticles *cfg, int elapsed);
const VfxSim *vfx_layer_sim(int layer);

#endif
