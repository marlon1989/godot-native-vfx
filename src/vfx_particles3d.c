#include "vfx_vec3.h"
#include <stdint.h>
#include "vfx_noise3d.h"
#include "vfx_particles.h"
#include "vfx_particles3d.h"

#define DT (1.0f / 60.0f)
#define DEG (3.14159265f / 180.0f)
#define TAU 6.28318530f

typedef struct {
    float org[3];
    float time;
    float birth_age[VFX_MAX_PARTICLES];
} EmissionFrame;

static float uni(VfxSim3d *s) { return (float)(vfx_rng_next(&s->rng) >> 8) / 16777216.0f; }
static float rnd(VfxSim3d *s, float lo, float hi) { return lo + (hi - lo) * uni(s); }

static void mat3(const float *m, const float *v, float *out)
{
    for (int i = 0; i < 3; i++) out[i] = m[3 * i] * v[0] + m[3 * i + 1] * v[1] + m[3 * i + 2] * v[2];
}

static float phase_random(uint32_t x)
{
    x = ((x >> 16) ^ x) * 0x45d9f3bu;
    x = ((x >> 16) ^ x) * 0x45d9f3bu;
    return (((x >> 16) ^ x) & 0xffffu) / 65536.0f;
}

static float instant(const VfxParticles3d *c, int i, int elapsed)
{
    float slot = (float)i;
    if (c->randomness > 0.0f && c->explosiveness < 1.0f) {
        uint32_t cycle = (uint32_t)(elapsed / c->life);
        if (i * c->life > (elapsed % c->life) * c->amount) cycle--;
        slot += c->randomness * phase_random(cycle * (uint32_t)c->amount + (uint32_t)i);
    }
    return slot * (float)c->life * (1.0f - c->explosiveness) / (float)c->amount;
}

static void sphere_dir(float u1, float u2, float *out)
{
    float z = 2.0f * u1 - 1.0f, r = sqrtf(1.0f - z * z), t = TAU * u2;
    out[0] = r * cosf(t);
    out[1] = r * sinf(t);
    out[2] = z;
}

static void emission(VfxSim3d *s, const VfxParticles3d *c, float *out)
{
    float u[3], r;
    const VfxEmission *e = &c->emission;
    for (int i = 0; i < 3; i++) u[i] = uni(s);
    if (e->shape == VFX_EMIT_POINT) {
        out[0] = out[1] = out[2] = 0.0f;
        return;
    }
    if (e->shape == VFX_EMIT_BOX) {
        for (int i = 0; i < 3; i++) out[i] = (2.0f * u[i] - 1.0f) * e->extents[i] * e->scale[i];
        return;
    }
    sphere_dir(u[0], u[1], out);
    r = e->shape == VFX_EMIT_SPHERE
            ? (e->scale[0] * e->scale[1] * e->scale[2] < 0.99f ? e->radius * powf(u[2], 1.2f) : e->radius * u[2])
            : e->radius;
    for (int i = 0; i < 3; i++) out[i] *= r * e->scale[i];
}

static void cone(VfxSim3d *s, const VfxParticles3d *c, float *out)
{
    float sp = c->spread * DEG, a1 = rnd(s, -sp, sp), a2 = rnd(s, -sp, sp);
    float c2 = cosf(a2), d2 = sqrtf(fabsf(c2)), z2 = c2 / (d2 > 1e-4f ? d2 : 1e-4f);
    float sd[3] = {sinf(a1) * z2, sinf(a2), cosf(a1) * z2};
    float d[3] = {c->direction[0], c->direction[1], c->direction[2]}, up[3] = {0, 1, 0}, b[3], n[3];
    unit3(d);
    cross3(up, d, b);
    if (dot3(b, b) < 1e-8f) {
        b[0] = 0.0f;
        b[2] = 1.0f;
    }
    unit3(b);
    cross3(b, d, n);
    for (int i = 0; i < 3; i++)
        out[i] = b[i] * sd[0] + n[i] * sd[1] + d[i] * sd[2];
    unit3(out);
}

static void spawn_pose(VfxSim3d *s, const VfxParticles3d *c, VfxP3d *q, const float *org)
{
    float local[3], dir[3], v[3], sp;
    q->life = c->life * (1.0f - uni(s) * c->life_random);
    emission(s, c, local);
    cone(s, c, dir);
    sp = rnd(s, c->speed.min, c->speed.max);
    mat3(c->transform, dir, v);
    for (int i = 0; i < 3; i++) q->vel[i] = v[i] * sp;
    mat3(c->transform, local, q->pos);
    for (int i = 0; i < 3; i++) q->pos[i] += org[i];
    q->ex[0] = c->transform[0]; q->ex[1] = c->transform[3]; q->ex[2] = c->transform[6];
    unit3(q->ex);
    q->ey[0] = c->transform[1]; q->ey[1] = c->transform[4]; q->ey[2] = c->transform[7];
    unit3(q->ey);
}

static float mix(float a, float b, float f) { return a + (b - a) * f; }

static float curve_lerp(const VfxParam *p, float x)
{
    int k = (int)x, k1 = k < VFX_CURVE_SAMPLES - 1 ? k + 1 : k;
    return p->has_curve ? mix(p->curve[k], p->curve[k1], x - k) : 1.0f;
}

static void look(VfxP3d *q, const VfxParticles3d *c)
{
    float x = (q->age / q->life * 256.0f - 0.5f) / 255.0f * (VFX_CURVE_SAMPLES - 1);
    x = x < 0 ? 0 : (x > VFX_CURVE_SAMPLES - 1 ? VFX_CURVE_SAMPLES - 1 : x);
    int k = (int)x, k1 = k < VFX_CURVE_SAMPLES - 1 ? k + 1 : k;
    float cx = curve_lerp(&c->scale, x), cy = c->scale_y.has_curve ? curve_lerp(&c->scale_y, x) : cx;
    float cz = c->scale_z.has_curve ? curve_lerp(&c->scale_z, x) : cx;
    float mul[4] = {1, 1, 1, 1};
    if (c->color_ramp.has_gradient) {
        const VfxColor *g = &c->color_ramp.samples[k], *h = &c->color_ramp.samples[k1];
        mul[0] = mix(g->r, h->r, x - k) / 255.0f;
        mul[1] = mix(g->g, h->g, x - k) / 255.0f;
        mul[2] = mix(g->b, h->b, x - k) / 255.0f;
        mul[3] = mix(g->a, h->a, x - k) / 255.0f;
    }
    q->size[0] = q->base * cx;
    q->size[1] = q->base * cy;
    q->size[2] = q->base * cz;
    for (int i = 0; i < 3; i++) q->rgba[i] = c->color[i] * mul[i];
    q->rgba[3] = c->color[3] * mul[3] * curve_lerp(&c->alpha, x);
}

static void spawn_look(VfxSim3d *s, const VfxParticles3d *c, VfxP3d *q)
{
    q->base = rnd(s, c->scale.min, c->scale.max);
    q->angle = rnd(s, c->angle.min, c->angle.max);
    q->radial = rnd(s, c->radial.min, c->radial.max);
    q->damp = rnd(s, c->damping.min, c->damping.max);
    q->influence = rnd(s, c->turbulence.influence_min, c->turbulence.influence_max);
}

static void align_axes(VfxP3d *q, const float *m)
{
    float z[3];
    if (dot3(q->vel, q->vel) > 1e-6f) {
        for (int i = 0; i < 3; i++) q->ey[i] = q->vel[i];
        unit3(q->ey);
    }
    cross3(q->ex, q->ey, z);
    if (dot3(z, z) > 1e-6f) {
        unit3(z);
        cross3(q->ey, z, q->ex);
        unit3(q->ex);
    } else {
        float zb[3] = {m[2], m[5], m[8]};
        unit3(zb);
        cross3(q->ey, zb, q->ex);
        unit3(q->ex);
    }
}

static void spawn(VfxSim3d *s, const VfxParticles3d *c, const EmissionFrame *frame, int slot)
{
    VfxP3d *q;
    if (s->count >= VFX_MAX_PARTICLES) return;
    q = &s->p[s->count++];
    q->slot = slot;
    spawn_pose(s, c, q, frame->org);
    spawn_look(s, c, q);
    if (c->align_y) align_axes(q, c->transform);
    q->age = frame->birth_age[slot];
    if (q->age >= q->life) s->count--;
    else look(q, c);
}

static void accelerate(VfxP3d *q, const VfxParticles3d *c, float x, const float *org)
{
    float d[3], n, a = q->radial * curve_lerp(&c->radial, x), acc[3];
    for (int i = 0; i < 3; i++) d[i] = q->pos[i] - org[i];
    n = sqrtf(dot3(d, d));
    for (int i = 0; i < 3; i++) acc[i] = c->gravity[i] + (n > 0 ? d[i] * a / n : 0.0f);
    for (int i = 0; i < 3; i++) q->vel[i] += acc[i] * DT;
}

static void damp(VfxP3d *q, const VfxParticles3d *c, float x)
{
    float n = sqrtf(dot3(q->vel, q->vel)), drop = q->damp * curve_lerp(&c->damping, x) * DT, keep;
    if (n <= 0) return;
    keep = drop >= n ? 0.0f : (n - drop) / n;
    for (int i = 0; i < 3; i++) q->vel[i] *= keep;
}

static float noise_freq(float scale) { return powf(scale, 0.25f) * 4.0f / powf(10.0f, 0.25f) - 4.0f; }

static void turbulence(VfxP3d *q, const VfxTurbulence *t, float tsec)
{
    float p[4], n[3], f = noise_freq(t->scale), i = q->influence > 1 ? 1 : q->influence;
    float mag = sqrtf(dot3(q->vel, q->vel)) * (1.0f + (1.0f - i) * 0.2f);
    for (int k = 0; k < 3; k++) p[k] = q->pos[k] * f + tsec * t->speed[k];
    p[3] = tsec * t->speed_random;
    vfx_noise_direction(p, t->strength, n);
    unit3(n);
    for (int k = 0; k < 3; k++) q->vel[k] = mix(q->vel[k], n[k] * mag, i);
}

static void collide(VfxP3d *q, const VfxEffect *e, const VfxParticles3d *c)
{
    float keep, b = c->collision.bounce, cb = b + 1.0f, th;
    if (!e->has_floor || !c->collision.on || q->pos[1] >= e->floor_y) return;
    q->pos[1] = e->floor_y;
    if (q->vel[1] >= 0) return;
    cb = cb < 1.0f ? 1.0f : (cb > 2.0f ? 2.0f : cb);
    th = 2.0f / cb;
    q->vel[1] = fabsf(q->vel[1]) >= th ? -q->vel[1] * b : 0.0f;
    keep = 1.0f - c->collision.friction;
    q->vel[0] *= keep;
    q->vel[2] *= keep;
    q->base *= 0.70f;
}

static void carry(VfxP3d *q, const VfxEffect *e)
{
    for (int i = 0; i < 3; i++) q->pos[i] += e->velocity[i] * DT;
}

static void step_one(VfxP3d *q, const VfxEffect *e, const VfxLayer *l, const EmissionFrame *frame)
{
    const VfxParticles3d *c = &l->as.particles3d;
    float x = (q->age / q->life) * (float)(VFX_CURVE_SAMPLES - 1);
    x = x < 0 ? 0 : (x > VFX_CURVE_SAMPLES - 1 ? VFX_CURVE_SAMPLES - 1 : x);
    accelerate(q, c, x, frame->org);
    damp(q, c, x);
    if (c->turbulence.on) turbulence(q, &c->turbulence, frame->time);
    for (int i = 0; i < 3; i++) q->pos[i] += q->vel[i] * DT;
    if (c->local_coords && l->follow) carry(q, e);
    collide(q, e, c);
    if (c->align_y) align_axes(q, c->transform);
    look(q, c);
}

static void advance(VfxSim3d *s, const VfxEffect *e, const VfxLayer *l, const EmissionFrame *frame)
{
    int n = 0;
    for (int i = 0; i < s->count; i++) {
        VfxP3d q = s->p[i];
        q.age += 1.0f;
        if (q.age >= q.life || frame->birth_age[q.slot] >= 0.0f) continue;
        step_one(&q, e, l, frame);
        s->p[n++] = q;
    }
    s->count = n;
}

static float birth_age(const VfxParticles3d *c, int i, int elapsed)
{
    float t = instant(c, i, elapsed);
    int b = (int)ceilf(t);
    if (elapsed < b || (elapsed - b) % c->life != 0) return -1.0f;
    if (c->one_shot && (elapsed != b || (t > 0.0f && t >= (float)c->life - 1.0f))) return -1.0f;
    return (float)b - t;
}

void vfx_p3d_reset(VfxSim3d *s, unsigned int effect_seed, int layer)
{
    s->count = 0;
    s->initial_rng = s->rng = vfx_layer_seed(effect_seed, layer);
}

void vfx_p3d_origin(const float *transform, const float *velocity, int frame, float *out)
{
    for (int i = 0; i < 3; i++) out[i] = transform[9 + i] + velocity[i] * (float)frame / VFX_FPS;
}

const float *vfx_layer_velocity(const VfxEffect *e, const VfxLayer *l)
{
    static const float PARADO[3] = {0, 0, 0};
    return l->follow ? e->velocity : PARADO;
}

static int periodic_emission(const VfxEffect *e, const VfxLayer *l)
{
    const VfxParticles3d *c = &l->as.particles3d;
    const float *v = vfx_layer_velocity(e, l);
    return !l->start && !l->end && !c->one_shot && !c->turbulence.on &&
           c->prewarm == c->life && e->duration % c->life == 0 &&
           v[0] == 0 && v[1] == 0 && v[2] == 0;
}

static void simulate_frame(VfxSim3d *s, const VfxEffect *e, const VfxLayer *l, int frame)
{
    const VfxParticles3d *c = &l->as.particles3d;
    int elapsed = frame - l->start + c->prewarm;
    int phase = periodic_emission(e, l) ? elapsed % e->duration : elapsed;
    if (phase == 0) s->rng = s->initial_rng;
    EmissionFrame emission_frame;
    emission_frame.time = (float)frame * DT;
    vfx_p3d_origin(c->transform, vfx_layer_velocity(e, l), frame, emission_frame.org);
    for (int i = 0; i < c->amount; i++) emission_frame.birth_age[i] = birth_age(c, i, phase);
    if (elapsed > 0) advance(s, e, l, &emission_frame);
    for (int i = 0; i < c->amount; i++)
        if (emission_frame.birth_age[i] >= 0.0f) spawn(s, c, &emission_frame, i);
}

void vfx_p3d_step(VfxSim3d *s, const VfxEffect *e, const VfxLayer *l, int frame)
{
    int first = frame == l->start ? frame - l->as.particles3d.prewarm : frame;
    for (int f = first; f <= frame; f++) simulate_frame(s, e, l, f);
}
