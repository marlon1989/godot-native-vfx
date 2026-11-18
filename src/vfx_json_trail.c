/* Parser de trail3d: comprimento, textura, rolagem, rampa HDR/sRGB, curva e bandeiras. */
#include <string.h>
#include "vfx_json_int.h"

typedef struct { double t; float rgba[4]; } HdrStop;

static const Faixa SEGUNDOS = {0, 10, 0}; /* length_seconds do rastro */

/* "length_seconds" (de 0 a 10 s: round(s · 60) segmentos, no mínimo 1) ou, sem ele, "length" (inteiro de 1 a 600).
 * Sem nenhum dos dois, 100 segmentos, o padrão do GPUTrail. */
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

/* "texture": caminho .png em sprites/; ausente ou null = sem textura. */
static int parse_trail_texture(const Campo *k, VfxTrail3d *t)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(k->o, "texture");
    if (!it || cJSON_IsNull(it)) return 0;
    if (!cJSON_IsString(it) || strlen(it->valuestring) >= VFX_NAME_LEN || !caminho_ok(it->valuestring, ".png"))
        return erro_campo(k, "texture");
    strcpy(t->texture, it->valuestring);
    return 0;
}

static int hdr_stop(const cJSON *pair, double prev, HdrStop *s)
{
    const cJSON *pos = cJSON_GetArrayItem(pair, 0), *rgba = cJSON_GetArrayItem(pair, 1);
    if (!cJSON_IsArray(pair) || cJSON_GetArraySize(pair) != 2 || !cJSON_IsNumber(pos)) return 1;
    s->t = pos->valuedouble;
    if (!(s->t >= 0 && s->t <= 1 && s->t > prev) || !cJSON_IsArray(rgba) || cJSON_GetArraySize(rgba) != 4) return 1;
    for (int c = 0; c < 4; c++) {
        const cJSON *v = cJSON_GetArrayItem(rgba, c);
        if (!cJSON_IsNumber(v) || !(v->valuedouble >= 0 && v->valuedouble <= (c == 3 ? 1 : VFX_LIMIT))) return 1;
        s->rgba[c] = (float)v->valuedouble;
    }
    return 0;
}

static void sample_hdr(const HdrStop *st, int n, VfxTrail3d *t)
{
    float samples[VFX_CURVE_SAMPLES][4];
    for (int i = 0, hi = 0; i < VFX_CURVE_SAMPLES; i++) {
        double u = i / (VFX_CURVE_SAMPLES - 1.0);
        while (hi < n - 1 && st[hi].t < u) hi++;
        int lo = hi && u < st[hi].t ? hi - 1 : hi;
        double f = lo == hi ? 0 : (u - st[lo].t) / (st[hi].t - st[lo].t);
        for (int c = 0; c < 4; c++) {
            samples[i][c] = (float)((1 - f) * st[lo].rgba[c] + f * st[hi].rgba[c]);
            if (c < 3 && samples[i][c] > t->hdr_scale[c]) t->hdr_scale[c] = samples[i][c];
        }
    }
    for (int c = 0; c < 3; c++) if (t->hdr_scale[c] == 0) t->hdr_scale[c] = 1;
    for (int i = 0; i < VFX_CURVE_SAMPLES; i++) {
        unsigned char rgba[4];
        for (int c = 0; c < 4; c++)
            rgba[c] = (unsigned char)(255.0 * samples[i][c] / (c == 3 ? 1 : t->hdr_scale[c]) + 0.5);
        t->color_ramp.samples[i] = (VfxColor){rgba[0], rgba[1], rgba[2], rgba[3]};
    }
    t->is_hdr = 1;
    t->color_ramp.has_gradient = 1;
}

static int trail_ramp(const Campo *k, const cJSON *ramp, VfxTrail3d *t)
{
    HdrStop st[VFX_MAX_STOPS];
    if (!cJSON_IsArray(cJSON_GetArrayItem(cJSON_GetArrayItem(ramp, 0), 1)))
        return gradient_from(k->w, "color_ramp", ramp, &t->color_ramp);
    int n = cJSON_GetArraySize(ramp);
    if (!cJSON_IsArray(ramp) || n < 1 || n > VFX_MAX_STOPS) return bad_field(k->w, "color_ramp");
    for (int i = 0; i < n; i++)
        if (hdr_stop(cJSON_GetArrayItem(ramp, i), i ? st[i - 1].t : -1, &st[i])) return bad_field(k->w, "color_ramp");
    sample_hdr(st, n, t);
    return 0;
}

/* "color_ramp" (gradiente), "curve" (largura; sem ela, 1) e as bandeiras use_red_as_alpha e billboard. */
static int parse_trail_look(const Campo *k, VfxTrail3d *t)
{
    const cJSON *ramp = cJSON_GetObjectItemCaseSensitive(k->o, "color_ramp");
    const cJSON *curva = cJSON_GetObjectItemCaseSensitive(k->o, "curve");
    if (ramp && !cJSON_IsNull(ramp) && trail_ramp(k, ramp, t)) return 1;
    if (curva && !cJSON_IsNull(curva) && parse_curve(k->w, "curve", curva, &t->curve)) return 1;
    return bool_in(k, "use_red_as_alpha", &t->use_red_as_alpha) || bool_in(k, "billboard", &t->billboard);
}

/* trail3d: transform, life, comprimento, textura, rolagem e aparência. */
int parse_trail3d(const Where *w, VfxTrail3d *t)
{
    const Campo k = {w, w->obj, NULL};
    if (parse_transform(w, t->transform) || parse_life(w, &t->life)) return 1;
    if (parse_trail_length(&k, t) || parse_trail_texture(&k, t)) return 1;
    if (vec_in(&k, "scroll", 2, t->scroll)) return 1;
    return int_in(&k, "priority", (Faixa){-128, 127, 1}, &t->priority) || parse_trail_look(&k, t);
}
