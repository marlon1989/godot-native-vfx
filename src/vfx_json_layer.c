/* Campos compartilhados entre camadas: posição e blend em 2D, end e follow na linha do tempo. */
#include <math.h>
#include <string.h>
#include "cJSON.h"
#include "vfx.h"
#include "vfx_json_int.h"

static int is_3d(const char *type) { return strcmp(type, "particles3d") == 0 || strcmp(type, "trail3d") == 0; }

static int parse_offset(const Where *w, const char *key, float *out)
{
    double value = 0;
    if (get_num(w, key, 0, &value)) return 1;
    if (!(fabs(value) <= VFX_LIMIT)) return bad_field(w, key);
    *out = (float)value;
    return 0;
}

int parse_position_2d(const Where *w, float *x, float *y)
{
    return parse_offset(w, "x", x) || parse_offset(w, "y", y);
}

int parse_blend_2d(const Where *w, VfxBlend *blend)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(w->obj, "blend");
    const char *name = it ? cJSON_GetStringValue(it) : "alpha";
    if (!name || strlen(name) >= VFX_NAME_LEN) return bad_field(w, "blend");
    if (strcmp(name, "alpha") == 0) *blend = VFX_BLEND_ALPHA;
    else if (strcmp(name, "add") == 0) *blend = VFX_BLEND_ADD;
    else return fail(w->c, w->line, "layers[%d].blend \"%s\" inválido", w->layer, name);
    return 0;
}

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

/* Validação de limites temporais: start + life <= VFX_LIMIT. */
int check_layer_timing(const Where *w, const VfxLayer *l)
{
    if (l->end > 0) return 0;
    if (l->type == VFX_LAYER_PARTICLES && (double)l->start + l->as.particles.life.max > VFX_LIMIT) {
        return bad_field(w, "life");
    }
    if (l->type == VFX_LAYER_PARTICLES3D && (double)l->start + l->as.particles3d.life > VFX_LIMIT) {
        return bad_field(w, "life");
    }
    if (l->type == VFX_LAYER_TRAIL3D && l->as.trail3d.life > 0 &&
        (double)l->start + l->as.trail3d.life > VFX_LIMIT) {
        return bad_field(w, "life");
    }
    return 0;
}
