#include <math.h>
#include <stddef.h>
#include <string.h>
#include "vfx.h"

typedef struct { const char *path; size_t off; float lo, hi; int is_int; } Slot;

#define POSITION_FIELDS(FIRST, NEXT, T) \
    FIRST((T, x), ("x", 0), (-VFX_LIMIT, VFX_LIMIT), (-320, 320, 1, 0)) \
    NEXT((T, y), ("y", 0), (-VFX_LIMIT, VFX_LIMIT), (-180, 180, 1, 0))
#define PARTICLE_FIELDS(FIRST, NEXT) \
    POSITION_FIELDS(FIRST, NEXT, VfxParticles) \
    NEXT((VfxParticles, life.min), ("life.min", 0), (1, VFX_LIMIT), (1, 240, 1, 1)) \
    NEXT((VfxParticles, life.max), ("life.max", 0), (1, VFX_LIMIT), (1, 240, 1, 1)) \
    NEXT((VfxParticles, speed.min), ("speed.min", 0), (-VFX_LIMIT, VFX_LIMIT), (0, 600, 1, 0)) \
    NEXT((VfxParticles, speed.max), ("speed.max", 0), (-VFX_LIMIT, VFX_LIMIT), (0, 600, 1, 0)) \
    NEXT((VfxParticles, angle.min), ("angle.min", 0), (-VFX_LIMIT, VFX_LIMIT), (0, 360, 1, 0)) \
    NEXT((VfxParticles, angle.max), ("angle.max", 0), (-VFX_LIMIT, VFX_LIMIT), (0, 360, 1, 360)) \
    NEXT((VfxParticles, gravity.min), ("gravity.min", 0), (-VFX_LIMIT, VFX_LIMIT), (-1000, 1000, 10, 0)) \
    NEXT((VfxParticles, gravity.max), ("gravity.max", 0), (-VFX_LIMIT, VFX_LIMIT), (-1000, 1000, 10, 0)) \
    NEXT((VfxParticles, scale.min), ("scale.min", 0), (0, VFX_LIMIT), (0, 5, 0.05, 1)) \
    NEXT((VfxParticles, scale.max), ("scale.max", 0), (0, VFX_LIMIT), (0, 5, 0.05, 1)) \
    NEXT((VfxParticles, rate), ("rate", 0), (0, VFX_MAX_RATE), (0, 200, 1, 0)) \
    NEXT((VfxParticles, burst), ("burst", 1), (0, VFX_MAX_BURST), (0, 200, 1, 0)) \
    NEXT((VfxParticles, max_particles), ("max_particles", 1), (1, VFX_MAX_PARTICLES), (1, 1024, 1, 256))
#define PARTICLES3D_FIELDS(FIRST, NEXT) \
    FIRST((VfxParticles3d, life), ("life", 1), (1, VFX_LIMIT), (1, 240, 1, 30)) \
    NEXT((VfxParticles3d, amount), ("amount", 1), (1, VFX_MAX_PARTICLES), (1, 1024, 1, 8)) \
    NEXT((VfxParticles3d, explosiveness), ("explosiveness", 0), (0, 1), (0, 1, 0.01, 0)) \
    NEXT((VfxParticles3d, randomness), ("randomness", 0), (0, 1), (0, 1, 0.01, 0)) \
    NEXT((VfxParticles3d, life_random), ("life_random", 0), (0, 1), (0, 1, 0.01, 0)) \
    NEXT((VfxParticles3d, spread), ("spread", 0), (0, 180), (0, 180, 1, 45)) \
    NEXT((VfxParticles3d, speed.min), ("speed.min", 0), (0, VFX_LIMIT), (0, 50, 0.5, 0)) \
    NEXT((VfxParticles3d, speed.max), ("speed.max", 0), (0, VFX_LIMIT), (0, 50, 0.5, 0)) \
    NEXT((VfxParticles3d, radial.min), ("radial_accel.min", 0), (-VFX_LIMIT, VFX_LIMIT), (-50, 50, 0.5, 0)) \
    NEXT((VfxParticles3d, radial.max), ("radial_accel.max", 0), (-VFX_LIMIT, VFX_LIMIT), (-50, 50, 0.5, 0)) \
    NEXT((VfxParticles3d, damping.min), ("damping.min", 0), (0, VFX_LIMIT), (0, 100, 0.5, 0)) \
    NEXT((VfxParticles3d, damping.max), ("damping.max", 0), (0, VFX_LIMIT), (0, 100, 0.5, 0)) \
    NEXT((VfxParticles3d, angle.min), ("angle.min", 0), (-VFX_LIMIT, VFX_LIMIT), (-360, 360, 1, 0)) \
    NEXT((VfxParticles3d, angle.max), ("angle.max", 0), (-VFX_LIMIT, VFX_LIMIT), (-360, 360, 1, 0)) \
    NEXT((VfxParticles3d, scale.min), ("scale.min", 0), (0, VFX_LIMIT), (0, 10, 0.05, 1)) \
    NEXT((VfxParticles3d, scale.max), ("scale.max", 0), (0, VFX_LIMIT), (0, 10, 0.05, 1))
#define TRAIL3D_FIELDS(FIRST, NEXT) \
    FIRST((VfxTrail3d, life), ("life", 1), (1, VFX_LIMIT), (1, 240, 1, 60)) \
    NEXT((VfxTrail3d, length), ("length", 1), (1, VFX_TRAIL3D_MAX), (1, 600, 1, 100))
#define FLIPBOOK_FIELDS(FIRST, NEXT) \
    POSITION_FIELDS(FIRST, NEXT, VfxFlipbook) \
    NEXT((VfxFlipbook, fps), ("fps", 0), (0.001, 1000), (1, 60, 1, 30)) \
    NEXT((VfxFlipbook, scale), ("scale", 0), (0.001, VFX_LIMIT), (0.1, 8, 0.1, 1)) \
    NEXT((VfxFlipbook, rotation), ("rotation", 0), (-VFX_LIMIT, VFX_LIMIT), (0, 360, 1, 0))
#define FLASH_FIELDS(FIRST, NEXT) \
    FIRST((VfxFlash, intensity), ("intensity", 0), (0, 10), (0, 10, 0.1, 1))
#define TRAIL_FIELDS(FIRST, NEXT) \
    POSITION_FIELDS(FIRST, NEXT, VfxTrail) \
    NEXT((VfxTrail, width), ("width", 0), (0.001, 1000), (0.5, 64, 0.5, 8)) \
    NEXT((VfxTrail, vx), ("velocity.x", 0), (-VFX_LIMIT, VFX_LIMIT), (-600, 600, 1, 0)) \
    NEXT((VfxTrail, vy), ("velocity.y", 0), (-VFX_LIMIT, VFX_LIMIT), (-600, 600, 1, 0)) \
    NEXT((VfxTrail, gravity), ("gravity", 0), (-VFX_LIMIT, VFX_LIMIT), (-1000, 1000, 10, 0))
#define SCREEN_FIELDS(FIRST, NEXT) \
    FIRST((VfxScreen, amplitude), ("amplitude", 0), (0, 1000), (0, 200, 1, 12)) \
    NEXT((VfxScreen, decay), ("decay", 0), (0, 1), (0, 1, 0.01, 0.3))

#define SLOT_PATH(path, is_int) path
#define SLOT_OFFSET(T, field) offsetof(T, field)
#define SLOT_RANGE(lo, hi) (float)(lo), (float)(hi)
#define SLOT_INT(path, is_int) is_int
#define SLOT_FIRST(type_field, path_int, range, ui) \
    {SLOT_PATH path_int, SLOT_OFFSET type_field, SLOT_RANGE range, SLOT_INT path_int},
#define SLOT_NEXT(type_field, path_int, range, ui) SLOT_FIRST(type_field, path_int, range, ui)
static const Slot particle_slots[] = {PARTICLE_FIELDS(SLOT_FIRST, SLOT_NEXT)};
static const Slot particles3d_slots[] = {PARTICLES3D_FIELDS(SLOT_FIRST, SLOT_NEXT)};
static const Slot trail3d_slots[] = {TRAIL3D_FIELDS(SLOT_FIRST, SLOT_NEXT)};
static const Slot flipbook_slots[] = {FLIPBOOK_FIELDS(SLOT_FIRST, SLOT_NEXT)};
static const Slot flash_slots[] = {FLASH_FIELDS(SLOT_FIRST, SLOT_NEXT)};
static const Slot trail_slots[] = {TRAIL_FIELDS(SLOT_FIRST, SLOT_NEXT)};
static const Slot screen_slots[] = {SCREEN_FIELDS(SLOT_FIRST, SLOT_NEXT)};

#define COUNT(a) ((int)(sizeof a / sizeof a[0]))

static const Slot *find_slot(const VfxLayer *l, const char *path)
{
    const Slot *t = NULL;
    int n = 0;
    if (l->type == VFX_LAYER_PARTICLES) { t = particle_slots; n = COUNT(particle_slots); }
    if (l->type == VFX_LAYER_FLIPBOOK) { t = flipbook_slots; n = COUNT(flipbook_slots); }
    if (l->type == VFX_LAYER_FLASH) { t = flash_slots; n = COUNT(flash_slots); }
    if (l->type == VFX_LAYER_TRAIL) { t = trail_slots; n = COUNT(trail_slots); }
    if (l->type == VFX_LAYER_SCREEN) { t = screen_slots; n = COUNT(screen_slots); }
    if (l->type == VFX_LAYER_PARTICLES3D) { t = particles3d_slots; n = COUNT(particles3d_slots); }
    if (l->type == VFX_LAYER_TRAIL3D) { t = trail3d_slots; n = COUNT(trail3d_slots); }
    for (int i = 0; i < n; i++)
        if (strcmp(t[i].path, path) == 0) return &t[i];
    return NULL;
}

static int ranges_ordered(const VfxParam *const *all)
{
    for (int i = 0; i < 5; i++)
        if (all[i]->min > all[i]->max) return 0;
    return 1;
}

static int min_le_max(const VfxLayer *l)
{
    if (l->type == VFX_LAYER_PARTICLES) {
        const VfxParticles *p = &l->as.particles;
        const VfxParam *all[] = {&p->life, &p->speed, &p->angle, &p->gravity, &p->scale};
        return ranges_ordered(all);
    }
    if (l->type == VFX_LAYER_PARTICLES3D) {
        const VfxParticles3d *p = &l->as.particles3d;
        const VfxParam *all[] = {&p->speed, &p->radial, &p->damping, &p->angle, &p->scale};
        return ranges_ordered(all);
    }
    return 1;
}

const char *vfx_param_apply(VfxLayer *l, const char *path, float v)
{
    const Slot *s = find_slot(l, path);
    VfxLayer tmp = *l;
    if (!s) return "caminho desconhecido";
    if (!(v >= s->lo && v <= s->hi)) return "valor fora de faixa";
    if (s->is_int) *(int *)((char *)&tmp.as + s->off) = (int)lroundf(v);
    else *(float *)((char *)&tmp.as + s->off) = v;
    if (!min_le_max(&tmp)) return "min maior que max";
    *l = tmp;
    return NULL;
}

#define SCHEMA_PATH(path, is_int) "{\"path\":\"" path "\""
#define SCHEMA_UI(min, max, step, def) ",\"min\":" #min ",\"max\":" #max ",\"step\":" #step ",\"def\":" #def
#define SCHEMA_FIRST(type_field, path_int, range, ui) SCHEMA_PATH path_int SCHEMA_UI ui "}"
#define SCHEMA_NEXT(type_field, path_int, range, ui) "," SCHEMA_FIRST(type_field, path_int, range, ui)

static const char SCHEMA[] =
    "{"
    "\"particles\":["
    PARTICLE_FIELDS(SCHEMA_FIRST, SCHEMA_NEXT)
    "],"
    "\"particles3d\":["
    PARTICLES3D_FIELDS(SCHEMA_FIRST, SCHEMA_NEXT)
    "],"
    "\"trail3d\":["
    TRAIL3D_FIELDS(SCHEMA_FIRST, SCHEMA_NEXT)
    "],"
    "\"flipbook\":["
    FLIPBOOK_FIELDS(SCHEMA_FIRST, SCHEMA_NEXT)
    "],"
    "\"flash\":["
    FLASH_FIELDS(SCHEMA_FIRST, SCHEMA_NEXT)
    "],"
    "\"trail\":["
    TRAIL_FIELDS(SCHEMA_FIRST, SCHEMA_NEXT)
    "],"
    "\"screen\":["
    SCREEN_FIELDS(SCHEMA_FIRST, SCHEMA_NEXT)
    "]"
    "}";

const char *vfx_schema_json(void) { return SCHEMA; }
