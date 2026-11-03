/* Fase 6F: "glow" da raiz do efeito (bloom aditivo no pós-processamento). Fora de vfx_json3d.c, que está no limite. */
#include <math.h>
#include <stdio.h>
#include "vfx_json_int.h"

/* Número de "glow" finito em [0, VFX_LIMIT]; ausente mantém *v (o padrão já escrito). */
static int glow_num(const Where *w, const cJSON *g, const char *key, float *v)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(g, key);
    char campo[VFX_NAME_LEN];
    if (!it) return 0;
    if (cJSON_IsNumber(it) && isfinite(it->valuedouble) && it->valuedouble >= 0 && it->valuedouble <= VFX_LIMIT) {
        *v = (float)it->valuedouble;
        return 0;
    }
    snprintf(campo, sizeof campo, "glow.%s", key);
    return bad_field(w, campo);
}

/* threshold, scale, intensity, levels e blend (só 0, aditivo); ausentes mantêm o padrão. */
static int glow_fields(const Where *w, const cJSON *g, VfxGlow *o)
{
    const cJSON *lv = cJSON_GetObjectItemCaseSensitive(g, "levels");
    const cJSON *bl = cJSON_GetObjectItemCaseSensitive(g, "blend");
    if (glow_num(w, g, "threshold", &o->threshold) || glow_num(w, g, "scale", &o->scale) ||
        glow_num(w, g, "intensity", &o->intensity))
        return 1;
    if (lv && read_nums(lv, 2, o->levels)) return bad_field(w, "glow.levels");
    if (bl && (!cJSON_IsNumber(bl) || bl->valuedouble != 0)) return bad_field(w, "glow.blend");
    return 0;
}

/* "glow" da raiz; ausente ou null = sem glow. "enabled" é false por padrão: sem "enabled": true o passe fica desligado
 * e os parâmetros ficam guardados. */
int parse_glow_root(const Where *w, VfxEffect *e)
{
    const cJSON *g = cJSON_GetObjectItemCaseSensitive(w->obj, "glow");
    const cJSON *en;
    e->glow = (VfxGlow){0.5f, 1.5f, 0.1f, {0.13f, 0.25f}, 0};
    e->has_glow = 0;
    if (!g || cJSON_IsNull(g)) return 0;
    if (!cJSON_IsObject(g)) return bad_field(w, "glow");
    en = cJSON_GetObjectItemCaseSensitive(g, "enabled");
    if (en && !cJSON_IsBool(en)) return bad_field(w, "glow.enabled");
    if (glow_fields(w, g, &e->glow)) return 1;
    e->has_glow = cJSON_IsTrue(en);
    return 0;
}
