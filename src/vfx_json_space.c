/* Fase 6H-H1: "color_space" da raiz (srgb ou linear) e a recusa de camadas 2D num efeito linear. Erro vira
 * "linha N: ..." como no resto do parser. */
#include <string.h>
#include "cJSON.h"
#include "vfx_json_int.h"

/* Ausente ou "srgb" = srgb (o padrão); "linear" liga o modo; outro valor (inclusive null ou número) é erro na linha da chave. */
int parse_color_space(const Where *w, VfxEffect *e)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(w->obj, "color_space");
    if (!it || (cJSON_IsString(it) && strcmp(it->valuestring, "srgb") == 0)) return 0;
    if (!cJSON_IsString(it) || strcmp(it->valuestring, "linear") != 0) return bad_field(w, "color_space");
    e->linear = 1;
    w->c->linear = 1;
    return 0;
}

/* Camadas 2D escrevem cor sRGB direto na cena (sprites, retângulos, tints): em linear sairiam mais claras, sem erro.
 * screen, particles3d e trail3d passam (não escrevem cor 2D própria). */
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
