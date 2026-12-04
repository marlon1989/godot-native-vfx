#include "vfx_json_int.h"

static const Faixa SEGUNDOS = {0, 10, 0};

static int parse_trail_length(const Campo *k, VfxTrail3d *t)
{
    float secs = 0;
    t->length = 100;
    if (!cJSON_GetObjectItemCaseSensitive(k->o, "length_seconds")) return int_in(k, "length", (Faixa){1, VFX_TRAIL3D_MAX, 1}, &t->length);
    if (num_in(k, "length_seconds", SEGUNDOS, &secs)) return 1;
    t->length = (int)(secs * VFX_FPS + 0.5f);
    if (t->length < 1) t->length = 1;
    return 0;
}

static int parse_trail_look(const Campo *k, VfxTrail3d *t)
{
    const cJSON *ramp = cJSON_GetObjectItemCaseSensitive(k->o, "color_ramp");
    const cJSON *curva = cJSON_GetObjectItemCaseSensitive(k->o, "curve");
    if (ramp && !cJSON_IsNull(ramp) && trail_ramp(k, ramp, t)) return 1;
    if (curva && !cJSON_IsNull(curva) && parse_curve(k->w, "curve", curva, &t->curve)) return 1;
    return bool_in(k, "use_red_as_alpha", &t->use_red_as_alpha) || bool_in(k, "billboard", &t->billboard);
}

int parse_trail3d(const Where *w, VfxTrail3d *t)
{
    const Campo k = {w, w->obj, NULL};
    if (parse_transform(w, t->transform) || parse_life(w, 0, &t->life)) return 1;
    if (parse_trail_length(&k, t) || parse_texture(&k, t->texture)) return 1;
    if (vec_in(&k, "scroll", 2, t->scroll)) return 1;
    return int_in(&k, "priority", (Faixa){-128, 127, 1}, &t->priority) || parse_trail_look(&k, t);
}
