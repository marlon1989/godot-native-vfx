/* Fase 6G: os campos de tempo de uma camada, "end" (quadro em que ela para) e "follow" (camadas 3D: anda com
 * motion.velocity). Ausente: end = 0 (nunca para) e follow = 1. */
#include <math.h>
#include <string.h>
#include "cJSON.h"
#include "vfx.h"
#include "vfx_json_int.h"

static int is_3d(const char *type) { return strcmp(type, "particles3d") == 0 || strcmp(type, "trail3d") == 0; }

/* end: inteiro finito em (start, 1e6]. end = 0 não é válido: é o "nunca" da ausência. */
static int parse_end(const Where *w, double start, VfxLayer *l)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(w->obj, "end");
    if (!it) return 0;
    if (!cJSON_IsNumber(it) || !isfinite(it->valuedouble) || it->valuedouble != floor(it->valuedouble)) {
        return bad_field(w, "end");
    }
    if (it->valuedouble <= start || it->valuedouble > 1e6) return bad_field(w, "end");
    l->end = (int)it->valuedouble;
    return 0;
}

/* follow: booleano, só em camada 3D (em 2D é erro). */
static int parse_follow(const Where *w, const char *type, VfxLayer *l)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(w->obj, "follow");
    if (!it) return 0;
    if (!is_3d(type)) return fail(w->c, w->line, "campo \"layers[%d].follow\" só vale em camadas 3D", w->layer);
    if (!cJSON_IsBool(it)) return bad_field(w, "follow");
    l->follow = cJSON_IsTrue(it);
    return 0;
}

int parse_end_follow(const Where *w, const char *type, double start, VfxLayer *l)
{
    l->end = 0;
    l->follow = 1;
    return parse_end(w, start, l) || parse_follow(w, type, l);
}
