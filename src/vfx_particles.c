/* Simulação de partículas em CPU: passo fixo de 1/60 s, RNG próprio, sem GPU. */
#include <math.h>
#include "vfx_particles.h"

#define VFX_DT (1.0f / 60.0f)

unsigned int vfx_rng_next(unsigned int *state)
{
    unsigned int x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *state = x;
}

unsigned int vfx_layer_seed(unsigned int effect_seed, int layer)
{
    unsigned int s = effect_seed ^ ((unsigned int)(layer + 1) * 0x9E3779B9u);
    return s ? s : 1u;
}

void vfx_sim_reset(VfxSim *s, unsigned int effect_seed, int layer)
{
    s->count = 0;
    s->acc = 0;
    s->rng = vfx_layer_seed(effect_seed, layer);
}

/* Sorteia um valor em [min, max). */
static float draw(VfxSim *s, const VfxParam *p)
{
    float u = (float)(vfx_rng_next(&s->rng) >> 8) / 16777216.0f;
    return p->min + (p->max - p->min) * u;
}

static void spawn(VfxSim *s, const VfxParticles *cfg)
{
    if (s->count >= cfg->max_particles) return;
    VfxParticle *q = &s->p[s->count++];
    float speed, angle;
    q->life = draw(s, &cfg->life);
    speed = draw(s, &cfg->speed);
    angle = draw(s, &cfg->angle) * 3.14159265f / 180.0f;
    q->gravity = draw(s, &cfg->gravity);
    q->scale = draw(s, &cfg->scale);
    q->x = q->y = q->gv = q->age = 0;
    q->vx = speed * cosf(angle);
    q->vy = speed * sinf(angle);
}

int vfx_curve_index(float t)
{
    int k = (int)(t * (VFX_CURVE_SAMPLES - 1) + 0.5f);
    return k < 0 ? 0 : (k >= VFX_CURVE_SAMPLES ? VFX_CURVE_SAMPLES - 1 : k);
}

static float curve_mult(const VfxParam *p, int k)
{
    return p->has_curve ? p->curve[k] : 1.0f;
}

/* Envelhece e move as vivas (curvas de speed e gravity em idade/vida); compacta as mortas. */
static void advance(VfxSim *s, const VfxParticles *cfg)
{
    int n = 0;
    for (int i = 0; i < s->count; i++) {
        VfxParticle q = s->p[i];
        q.age += 1.0f;
        if (q.age >= q.life) continue;
        int k = vfx_curve_index(q.age / q.life);
        float sp = curve_mult(&cfg->speed, k);
        q.gv += q.gravity * curve_mult(&cfg->gravity, k) * VFX_DT;
        q.x += q.vx * sp * VFX_DT;
        q.y += (q.vy * sp + q.gv) * VFX_DT;
        s->p[n++] = q;
    }
    s->count = n;
}

void vfx_sim_step(VfxSim *s, const VfxParticles *cfg, int elapsed)
{
    if (elapsed > 0) advance(s, cfg);
    if (elapsed == 0)
        for (int i = 0; i < cfg->burst; i++) spawn(s, cfg);
    s->acc += cfg->rate * VFX_DT;
    for (; s->acc >= 1.0f; s->acc -= 1.0f) spawn(s, cfg);
}
