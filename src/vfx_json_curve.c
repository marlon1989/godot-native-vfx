#include <math.h>
#include <string.h>
#include "vfx_json_int.h"

typedef struct { double t; double v[4]; } Stop;

typedef enum { SCALAR_STOP, COLOR_STOP, HDR_STOP } StopKind;

static int hdr_channels(const cJSON *rgba, Stop *s)
{
    if (!cJSON_IsArray(rgba) || cJSON_GetArraySize(rgba) != 4) return 1;
    for (int c = 0; c < 4; c++) {
        const cJSON *v = cJSON_GetArrayItem(rgba, c);
        if (!cJSON_IsNumber(v) || !(v->valuedouble >= 0 && v->valuedouble <= (c == 3 ? 1 : VFX_LIMIT))) return 1;
        s->v[c] = (float)v->valuedouble;
    }
    return 0;
}

static int parse_stop(const cJSON *it, StopKind kind, double prev_t, Stop *s)
{
    VfxColor c;
    if (!cJSON_IsArray(it) || cJSON_GetArraySize(it) != 2) return 1;
    const cJSON *t = cJSON_GetArrayItem(it, 0), *v = cJSON_GetArrayItem(it, 1);
    if (!cJSON_IsNumber(t) || t->valuedouble < 0 || t->valuedouble > 1 || t->valuedouble <= prev_t) return 1;
    s->t = t->valuedouble;
    if (kind == HDR_STOP) return hdr_channels(v, s);
    if (kind == SCALAR_STOP) {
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

static int parse_stops(const cJSON *arr, StopKind kind, Stop *out)
{
    int n = cJSON_IsArray(arr) ? cJSON_GetArraySize(arr) : 0;
    if (n < 1 || n > VFX_MAX_STOPS) return 0;
    for (int i = 0; i < n; i++)
        if (parse_stop(cJSON_GetArrayItem(arr, i), kind, i ? out[i - 1].t : -1, &out[i])) return 0;
    return n;
}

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
    int n = parse_stops(arr, SCALAR_STOP, st);
    if (!n) return bad_field(w, key);
    for (int i = 0; i < VFX_CURVE_SAMPLES; i++)
        p->curve[i] = (float)stops_at(st, n, 0, i / (VFX_CURVE_SAMPLES - 1.0));
    p->has_curve = 1;
    return 0;
}

int parse_param(const Where *w, const char *key, double lo, VfxParam *p)
{
    const cJSON *o = cJSON_GetObjectItemCaseSensitive(w->obj, key);
    if (!o) return 0;
    if (!cJSON_IsObject(o)) return bad_field(w, key);
    const cJSON *mn = cJSON_GetObjectItemCaseSensitive(o, "min");
    const cJSON *mx = cJSON_GetObjectItemCaseSensitive(o, "max");
    const cJSON *cv = cJSON_GetObjectItemCaseSensitive(o, "curve");
    if (!cJSON_IsNumber(mn) || !cJSON_IsNumber(mx)) return bad_field(w, key);
    if (cv && (strcmp(key, "life") == 0 || strcmp(key, "angle") == 0)) return bad_field(w, key);
    if (mn->valuedouble < lo || mx->valuedouble < mn->valuedouble || mx->valuedouble > VFX_LIMIT)
        return bad_field(w, key);
    p->min = (float)mn->valuedouble;
    p->max = (float)mx->valuedouble;
    return cv ? parse_curve(w, key, cv, p) : 0;
}

int gradient_from(const Where *w, const char *key, const cJSON *arr, VfxGradient *g)
{
    Stop st[VFX_MAX_STOPS];
    int n = parse_stops(arr, COLOR_STOP, st);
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

int parse_gradient(const Where *w, VfxGradient *g)
{
    const cJSON *c = cJSON_GetObjectItemCaseSensitive(w->obj, "color");
    if (!c) return 0;
    return gradient_from(w, "color", cJSON_GetObjectItemCaseSensitive(c, "gradient"), g);
}

static void sample_hdr(const Stop *st, int n, VfxTrail3d *t)
{
    float samples[VFX_CURVE_SAMPLES][4];
    for (int i = 0, hi = 0; i < VFX_CURVE_SAMPLES; i++) {
        double u = i / (VFX_CURVE_SAMPLES - 1.0);
        while (hi < n - 1 && st[hi].t < u) hi++;
        int lo = hi && u < st[hi].t ? hi - 1 : hi;
        double f = lo == hi ? 0 : (u - st[lo].t) / (st[hi].t - st[lo].t);
        for (int c = 0; c < 4; c++) {
            samples[i][c] = (float)((1 - f) * st[lo].v[c] + f * st[hi].v[c]);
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

int trail_ramp(const Campo *k, const cJSON *ramp, VfxTrail3d *t)
{
    Stop st[VFX_MAX_STOPS];
    if (!cJSON_IsArray(cJSON_GetArrayItem(cJSON_GetArrayItem(ramp, 0), 1)))
        return gradient_from(k->w, "color_ramp", ramp, &t->color_ramp);
    int n = parse_stops(ramp, HDR_STOP, st);
    if (!n) return bad_field(k->w, "color_ramp");
    sample_hdr(st, n, t);
    return 0;
}
