#ifndef VFX_PARTICLES3D_H
#define VFX_PARTICLES3D_H

#include "vfx.h"

/* Partícula 3D viva (Fase 6C): posição e velocidade no mundo; idade e vida em frames. Os campos de aparência
 * (size, rgba, angle) são recalculados a cada passo, na idade atual. */
typedef struct {
    int slot;                   /* índice de emissão no ciclo; o próximo nascimento neste índice substitui o anterior */
    float pos[3], vel[3];
    float age, life;
    float base;                 /* escala sorteada, antes da curva */
    float size[3];              /* base × curva de x, de y e de z, na idade (z só serve à malha) */
    float rgba[4];              /* cor HDR (sem limite) e alfa, na idade */
    float angle;                /* graus */
    float radial, damp;         /* aceleração radial e damping sorteados */
    float influence, speed_mul; /* turbulência sorteada e fator de velocidade do ruído */
    float ex[3], ey[3];         /* eixos locais x e y da quad (Godot TRANSFORM[0..1]) */
} VfxP3d;

/* Estado de uma camada particles3d: pool estático, sem malloc. */
typedef struct {
    VfxP3d p[VFX_MAX_PARTICLES];
    int count;
    unsigned int rng;
} VfxSim3d;

/* Zera a camada e põe o RNG da seed do efeito e do índice da camada (como as 2D). */
void vfx_p3d_reset(VfxSim3d *s, unsigned int effect_seed, int layer);
/* Um passo de 1/60 s da camada `l` no quadro `frame` (nascimentos quando frame - start = 0). Usa o chão de `e`; a
 * velocidade do emissor só entra se a camada segue (follow, Fase 6G). Não é chamada depois do end da camada. */
void vfx_p3d_step(VfxSim3d *s, const VfxEffect *e, const VfxLayer *l, int frame);
/* Origem do emissor no quadro `frame`: a origem do transform mais velocity · frame/60 (3 floats em `out`). */
void vfx_p3d_origin(const float *transform, const float *velocity, int frame, float *out);
/* Velocidade que a camada usa: a do efeito se segue o emissor (follow), senão zero (Fase 6G). */
const float *vfx_layer_velocity(const VfxEffect *e, const VfxLayer *l);
/* Estado da camada (NULL se não for particles3d); para testes e desenho. */
const VfxSim3d *vfx_layer_sim3d(int layer);

#endif
