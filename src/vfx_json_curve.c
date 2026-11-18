/* Parser de curvas, faixas de parâmetros e gradientes sRGB. */
#include <math.h>
#include <string.h>
#include "vfx_json_int.h"

/* Ponto de curva (v[0]) ou de gradiente (v[0..3] = rgba) em t. */
typedef struct { double t; double v[4]; } Stop;

/* [t, v], t em (prev_t, 1], v número (curva) ou "#rrggbb[aa]" (gradiente); 0 = ok. */
static int parse_stop(const cJSON *it, int color, double prev_t, Stop *s)
{
    VfxColor c;
    if (!cJSON_IsArray(it) || cJSON_GetArraySize(it) != 2) return 1;
    const cJSON *t = cJSON_GetArrayItem(it, 0), *v = cJSON_GetArrayItem(it, 1);
    if (!cJSON_IsNumber(t) || t->valuedouble < 0 || t->valuedouble > 1 || t->valuedouble <= prev_t) return 1;
    s->t = t->valuedouble;
    if (!color) {
        s->v[0] = v->valuedouble;
        return !cJSON_IsNumber(v) || fabs(v->valuedouble) > VFX_LIMIT;
    }
    if (!cJSON_IsString(v) || hex_color(v->valuestring, &c)) return 1;
    s->v[0] = c.r;
    s->v[1] = c.g;
    s->v[2] = c.b;
    s->v[3] = c.a;
    return 0;
}

/* Devolve o número de pontos, ou 0 se a lista for inválida. */
static int parse_stops(const cJSON *arr, int color, Stop *out)
{
    int n = cJSON_IsArray(arr) ? cJSON_GetArraySize(arr) : 0;
    if (n < 1 || n > VFX_MAX_STOPS) return 0;
    for (int i = 0; i < n; i++)
        if (parse_stop(cJSON_GetArrayItem(arr, i), color, i ? out[i - 1].t : -1, &out[i])) return 0;
    return n;
}

/* Canal k em t: valor fixo fora das pontas, linear entre os pontos. */
static double stops_at(const Stop *s, int n, int k, double t)
{
    if (t <= s[0].t) return s[0].v[k];
    for (int i = 1; i < n; i++) {
        if (t > s[i].t) continue;
        double f = (t - s[i - 1].t) / (s[i].t - s[i - 1].t);
        return s[i - 1].v[k] + (s[i].v[k] - s[i - 1].v[k]) * f;
    }
    return s[n - 1].v[k];
}

int parse_curve(const Where *w, const char *key, const cJSON *arr, VfxParam *p)
{
    Stop st[VFX_MAX_STOPS];
    int n = parse_stops(arr, 0, st);
    if (!n) return bad_field(w, key);
    for (int i = 0; i < VFX_CURVE_SAMPLES; i++)
        p->curve[i] = (float)stops_at(st, n, 0, i / (VFX_CURVE_SAMPLES - 1.0));
    p->has_curve = 1;
    return 0;
}

/* {"min","max","curve"} em `key`; ausente mantém o padrão de *p. lo = menor min aceito. */
int parse_param(const Where *w, const char *key, double lo, VfxParam *p)
{
    const cJSON *o = cJSON_GetObjectItemCaseSensitive(w->obj, key);
    if (!o) return 0;
    if (!cJSON_IsObject(o)) return bad_field(w, key);
    const cJSON *mn = cJSON_GetObjectItemCaseSensitive(o, "min");
    const cJSON *mx = cJSON_GetObjectItemCaseSensitive(o, "max");
    const cJSON *cv = cJSON_GetObjectItemCaseSensitive(o, "curve");
    if (!cJSON_IsNumber(mn) || !cJSON_IsNumber(mx)) return bad_field(w, key);
    if (cv && (strcmp(key, "life") == 0 || strcmp(key, "angle") == 0)) return bad_field(w, key); /* sem sentido ao longo da vida */
    if (mn->valuedouble < lo || mx->valuedouble < mn->valuedouble || mx->valuedouble > VFX_LIMIT)
        return bad_field(w, key);
    p->min = (float)mn->valuedouble;
    p->max = (float)mx->valuedouble;
    return cv ? parse_curve(w, key, cv, p) : 0;
}

/* Paradas de cor `arr` ([t, "#rrggbb[aa]"]) viram VFX_CURVE_SAMPLES amostras em g; `key` nomeia o campo no erro. */
int gradient_from(const Where *w, const char *key, const cJSON *arr, VfxGradient *g)
{
    Stop st[VFX_MAX_STOPS];
    int n = parse_stops(arr, 1, st);
    if (!n) return bad_field(w, key);
    for (int i = 0; i < VFX_CURVE_SAMPLES; i++) {
        double t = i / (VFX_CURVE_SAMPLES - 1.0);
        g->samples[i].r = (unsigned char)(stops_at(st, n, 0, t) + 0.5);
        g->samples[i].g = (unsigned char)(stops_at(st, n, 1, t) + 0.5);
        g->samples[i].b = (unsigned char)(stops_at(st, n, 2, t) + 0.5);
        g->samples[i].a = (unsigned char)(stops_at(st, n, 3, t) + 0.5);
    }
    g->has_gradient = 1;
    return 0;
}

/* "color": {"gradient": [...]} das partículas; ausente = sem gradiente (branco). */
int parse_gradient(const Where *w, VfxGradient *g)
{
    const cJSON *c = cJSON_GetObjectItemCaseSensitive(w->obj, "color");
    if (!c) return 0;
    return gradient_from(w, "color", cJSON_GetObjectItemCaseSensitive(c, "gradient"), g);
}
