/* Parâmetros editáveis por camada: aplicação validada (vfx_set_param) e esquema dos sliders. */
#include <math.h>
#include <stddef.h>
#include <string.h>
#include "vfx.h"

/* Campo numérico editável: caminho, deslocamento dentro de `as`, faixa aceita e se é int. */
typedef struct { const char *path; size_t off; float lo, hi; int is_int; } Slot;

#define SLOT(T, path, field, lo, hi, is_int) {path, offsetof(T, field), (float)(lo), (float)(hi), is_int}
#define PS(path, field, lo, hi) SLOT(VfxParticles, path, field, lo, hi, 0)
#define PN(path, field, lo, hi) SLOT(VfxParticles, path, field, lo, hi, 1)

static const Slot particle_slots[] = {
    PS("life.min", life.min, 1, VFX_LIMIT), PS("life.max", life.max, 1, VFX_LIMIT),
    PS("speed.min", speed.min, -VFX_LIMIT, VFX_LIMIT), PS("speed.max", speed.max, -VFX_LIMIT, VFX_LIMIT),
    PS("angle.min", angle.min, -VFX_LIMIT, VFX_LIMIT), PS("angle.max", angle.max, -VFX_LIMIT, VFX_LIMIT),
    PS("gravity.min", gravity.min, -VFX_LIMIT, VFX_LIMIT), PS("gravity.max", gravity.max, -VFX_LIMIT, VFX_LIMIT),
    PS("scale.min", scale.min, 0, VFX_LIMIT), PS("scale.max", scale.max, 0, VFX_LIMIT),
    PS("rate", rate, 0, VFX_MAX_RATE),
    PN("burst", burst, 0, VFX_MAX_BURST), PN("max_particles", max_particles, 1, VFX_MAX_PARTICLES),
};

static const Slot flipbook_slots[] = {
    SLOT(VfxFlipbook, "fps", fps, 0.001, 1000, 0),
    SLOT(VfxFlipbook, "scale", scale, 0.001, VFX_LIMIT, 0),
    SLOT(VfxFlipbook, "rotation", rotation, -VFX_LIMIT, VFX_LIMIT, 0),
};

static const Slot flash_slots[] = {SLOT(VfxFlash, "intensity", intensity, 0, 10, 0)};

static const Slot trail_slots[] = {
    SLOT(VfxTrail, "width", width, 0.001, 1000, 0),
    SLOT(VfxTrail, "velocity.x", vx, -VFX_LIMIT, VFX_LIMIT, 0),
    SLOT(VfxTrail, "velocity.y", vy, -VFX_LIMIT, VFX_LIMIT, 0),
    SLOT(VfxTrail, "gravity", gravity, -VFX_LIMIT, VFX_LIMIT, 0),
};

static const Slot screen_slots[] = {
    SLOT(VfxScreen, "amplitude", amplitude, 0, 1000, 0),
    SLOT(VfxScreen, "decay", decay, 0, 1, 0),
};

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
    for (int i = 0; i < n; i++)
        if (strcmp(t[i].path, path) == 0) return &t[i];
    return NULL;
}

static int min_le_max(const VfxParticles *p)
{
    const VfxParam *all[] = {&p->life, &p->speed, &p->angle, &p->gravity, &p->scale};
    for (int i = 0; i < 5; i++)
        if (all[i]->min > all[i]->max) return 0;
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
    if (l->type == VFX_LAYER_PARTICLES && !min_le_max(&tmp.as.particles)) return "min maior que max";
    *l = tmp;
    return NULL;
}

/* Faixas dos sliders (dentro do que vfx_param_apply aceita); def = valor se o JSON omitir o campo. */
static const char SCHEMA[] =
    "{"
    "\"particles\":["
    "{\"path\":\"life.min\",\"min\":1,\"max\":240,\"step\":1,\"def\":1},"
    "{\"path\":\"life.max\",\"min\":1,\"max\":240,\"step\":1,\"def\":1},"
    "{\"path\":\"speed.min\",\"min\":0,\"max\":600,\"step\":1,\"def\":0},"
    "{\"path\":\"speed.max\",\"min\":0,\"max\":600,\"step\":1,\"def\":0},"
    "{\"path\":\"angle.min\",\"min\":0,\"max\":360,\"step\":1,\"def\":0},"
    "{\"path\":\"angle.max\",\"min\":0,\"max\":360,\"step\":1,\"def\":360},"
    "{\"path\":\"gravity.min\",\"min\":-1000,\"max\":1000,\"step\":10,\"def\":0},"
    "{\"path\":\"gravity.max\",\"min\":-1000,\"max\":1000,\"step\":10,\"def\":0},"
    "{\"path\":\"scale.min\",\"min\":0,\"max\":5,\"step\":0.05,\"def\":1},"
    "{\"path\":\"scale.max\",\"min\":0,\"max\":5,\"step\":0.05,\"def\":1},"
    "{\"path\":\"rate\",\"min\":0,\"max\":200,\"step\":1,\"def\":0},"
    "{\"path\":\"burst\",\"min\":0,\"max\":200,\"step\":1,\"def\":0},"
    "{\"path\":\"max_particles\",\"min\":1,\"max\":1024,\"step\":1,\"def\":256}],"
    "\"flipbook\":["
    "{\"path\":\"fps\",\"min\":1,\"max\":60,\"step\":1,\"def\":30},"
    "{\"path\":\"scale\",\"min\":0.1,\"max\":8,\"step\":0.1,\"def\":1},"
    "{\"path\":\"rotation\",\"min\":0,\"max\":360,\"step\":1,\"def\":0}],"
    "\"flash\":[{\"path\":\"intensity\",\"min\":0,\"max\":10,\"step\":0.1,\"def\":1}],"
    "\"trail\":["
    "{\"path\":\"width\",\"min\":0.5,\"max\":64,\"step\":0.5,\"def\":8},"
    "{\"path\":\"velocity.x\",\"min\":-600,\"max\":600,\"step\":1,\"def\":0},"
    "{\"path\":\"velocity.y\",\"min\":-600,\"max\":600,\"step\":1,\"def\":0},"
    "{\"path\":\"gravity\",\"min\":-1000,\"max\":1000,\"step\":10,\"def\":0}],"
    "\"screen\":["
    "{\"path\":\"amplitude\",\"min\":0,\"max\":200,\"step\":1,\"def\":12},"
    "{\"path\":\"decay\",\"min\":0,\"max\":1,\"step\":0.01,\"def\":0.3}]"
    "}";

const char *vfx_schema_json(void) { return SCHEMA; }
