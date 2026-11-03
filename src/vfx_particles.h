#ifndef VFX_PARTICLES_H
#define VFX_PARTICLES_H

#include "vfx.h"

/* Partícula viva: posição relativa ao centro, em px; idade e vida em frames.
 * vx, vy = velocidade inicial; gv = velocidade vertical acumulada pela gravidade. */
typedef struct { float x, y, vx, vy, gv, age, life, gravity, scale; } VfxParticle;

/* Estado de uma camada de partículas: pool estático, sem malloc. */
typedef struct {
    VfxParticle p[VFX_MAX_PARTICLES];
    int count;
    unsigned int rng;
    float acc; /* partículas de `rate` ainda não emitidas */
} VfxSim;

unsigned int vfx_rng_next(unsigned int *state);                  /* xorshift32 (13, 17, 5) */
int vfx_curve_index(float t);                                      /* amostra da curva para t em [0,1] */
unsigned int vfx_layer_seed(unsigned int effect_seed, int layer); /* nunca 0 */
void vfx_sim_reset(VfxSim *s, unsigned int effect_seed, int layer);
/* Um passo de 1/60 s; elapsed = frame - start da camada (burst quando 0). */
void vfx_sim_step(VfxSim *s, const VfxParticles *cfg, int elapsed);
/* Estado da camada (NULL se não for de partículas); para testes e desenho. */
const VfxSim *vfx_layer_sim(int layer);

#endif
