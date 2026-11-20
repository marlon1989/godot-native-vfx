#include <string.h>
#include "cJSON.h"
#include "vfx_json_int.h"

int parse_color_space(const Where *w, VfxEffect *e)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(w->obj, "color_space");
    if (!it || (cJSON_IsString(it) && strcmp(it->valuestring, "srgb") == 0)) return 0;
    if (!cJSON_IsString(it) || strcmp(it->valuestring, "linear") != 0) return bad_field(w, "color_space");
    e->linear = 1;
    w->c->linear = 1;
    return 0;
}

int linear_rejects_layer(const Where *w, const char *type)
{
    static const char *const RECUSADAS[] = {"flipbook", "flash", "particles", "trail", "shader", NULL};
    if (!w->c->linear) return 0;
    for (int i = 0; RECUSADAS[i]; i++) {
        if (strcmp(RECUSADAS[i], type) == 0)
            return fail(w->c, w->line, "layers[%d].type \"%s\" não é aceito com color_space \"linear\"", w->layer, type);
    }
    return 0;
}
