/* Texto JSON -> VfxEffect. Todo erro vira "linha N: ..." em err. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "cJSON.h"
#include "vfx.h"

typedef struct { const char *text; char *err; int errsz; } Ctx;
/* Objeto em análise: a raiz (layer = -1) ou layers[layer]. */
typedef struct { Ctx *c; const cJSON *obj; int line; int layer; } Where;

static int line_at(const char *text, const char *pos)
{
    int line = 1;
    for (const char *p = text; p < pos && *p; p++)
        if (*p == '\n') line++;
    return line;
}

static int fail(Ctx *c, int line, const char *fmt, ...)
{
    int n = snprintf(c->err, c->errsz, "linha %d: ", line);
    va_list ap;
    va_start(ap, fmt);
    if (n < c->errsz) vsnprintf(c->err + n, c->errsz - n, fmt, ap);
    va_end(ap);
    return 1;
}

/* shortcut: a linha da camada i é a da i-ésima chave "type" do texto; erra se outro
 * objeto usar essa chave ou se uma camada não tiver "type". Melhorar ao ter o parser próprio. */
static int layer_line(const Ctx *c, int i)
{
    const char *p = c->text;
    for (int n = 0; n <= i; n++) {
        p = strstr(p, "\"type\"");
        if (!p) return 1;
        p += 6;
    }
    return line_at(c->text, p);
}

static const char *path(const Where *w, const char *key, char *buf)
{
    if (w->layer < 0) return key;
    snprintf(buf, 80, "layers[%d].%s", w->layer, key);
    return buf;
}

static int bad_field(const Where *w, const char *key)
{
    char buf[80];
    return fail(w->c, w->line, "campo \"%s\" ausente ou inválido", path(w, key, buf));
}

static int get_num(const Where *w, const char *key, int required, double *v)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(w->obj, key);
    if (!it && !required) return 0;
    if (!cJSON_IsNumber(it)) return bad_field(w, key);
    *v = it->valuedouble;
    return 0;
}

/* Inteiro obrigatório >= 1 (duration, frames). */
static int get_pos_int(const Where *w, const char *key, int *v)
{
    double d = 0;
    if (get_num(w, key, 1, &d)) return 1;
    if (d < 1 || d > 1e9 || d != (int)d) return bad_field(w, key);
    *v = (int)d;
    return 0;
}

/* Com required = 0, dst traz o valor padrão. */
static int get_str(const Where *w, const char *key, int required, char *dst)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(w->obj, key);
    if (!it && !required) return 0;
    if (!cJSON_IsString(it) || strlen(it->valuestring) >= VFX_NAME_LEN) return bad_field(w, key);
    strcpy(dst, it->valuestring);
    return 0;
}

static int parse_color(const Where *w, const char *key, VfxColor *out)
{
    char s[VFX_NAME_LEN], buf[80];
    unsigned v[4] = {0, 0, 0, 255};
    if (get_str(w, key, 1, s)) return 1;
    size_t n = strlen(s);
    if ((n != 7 && n != 9) || s[0] != '#' || strspn(s + 1, "0123456789abcdefABCDEF") != n - 1)
        return fail(w->c, w->line, "%s \"%s\" inválida", path(w, key, buf), s);
    for (size_t i = 0; i < (n - 1) / 2; i++) sscanf(s + 1 + 2 * i, "%2x", &v[i]);
    *out = (VfxColor){(unsigned char)v[0], (unsigned char)v[1], (unsigned char)v[2], (unsigned char)v[3]};
    return 0;
}

static int parse_flipbook(const Where *w, VfxFlipbook *f)
{
    double fps = 0, scale = 1, rotation = 0;
    char blend[VFX_NAME_LEN] = "alpha", buf[80];
    if (get_str(w, "sheet", 1, f->sheet) || get_pos_int(w, "frames", &f->frames)) return 1;
    if (get_num(w, "fps", 1, &fps) || get_num(w, "scale", 0, &scale)) return 1;
    if (get_num(w, "rotation", 0, &rotation) || get_str(w, "blend", 0, blend)) return 1;
    if (strcmp(blend, "alpha") != 0 && strcmp(blend, "add") != 0)
        return fail(w->c, w->line, "%s \"%s\" inválido", path(w, "blend", buf), blend);
    if (fps <= 0 || fps > 1000) return bad_field(w, "fps");
    if (scale <= 0) return bad_field(w, "scale");
    if (strpbrk(f->sheet, "/\\") || strstr(f->sheet, "..")) return bad_field(w, "sheet");
    f->fps = (float)fps;
    f->scale = (float)scale;
    f->rotation = (float)rotation;
    f->blend = strcmp(blend, "add") == 0 ? VFX_BLEND_ADD : VFX_BLEND_ALPHA;
    return 0;
}

static int parse_flash(const Where *w, VfxFlash *f)
{
    double intensity = 1;
    if (parse_color(w, "color", &f->color) || get_pos_int(w, "frames", &f->frames)) return 1;
    if (get_num(w, "intensity", 0, &intensity)) return 1;
    if (intensity < 0 || intensity > 10) return bad_field(w, "intensity");
    f->intensity = (float)intensity;
    return 0;
}

static int parse_layer(Ctx *c, const cJSON *o, int idx, VfxLayer *l)
{
    Where w = {c, o, layer_line(c, idx), idx};
    char type[VFX_NAME_LEN];
    double start = 0;
    if (get_str(&w, "type", 1, type) || get_num(&w, "start", 0, &start)) return 1;
    if (start < 0 || start > 1e6) return bad_field(&w, "start");
    l->start = (int)start;
    if (strcmp(type, "flipbook") == 0) {
        l->type = VFX_LAYER_FLIPBOOK;
        return parse_flipbook(&w, &l->as.flipbook);
    }
    if (strcmp(type, "flash") == 0) {
        l->type = VFX_LAYER_FLASH;
        return parse_flash(&w, &l->as.flash);
    }
    return fail(c, w.line, "layers[%d].type \"%s\" ainda não suportado", idx, type);
}

static int parse_root(Ctx *c, const cJSON *root, VfxEffect *e)
{
    /* shortcut: erros dos campos da raiz sempre citam a linha 1. */
    Where w = {c, root, 1, -1};
    double seed = 0;
    const cJSON *layers = cJSON_GetObjectItemCaseSensitive(root, "layers");
    if (get_str(&w, "id", 1, e->id) || get_pos_int(&w, "duration", &e->duration)) return 1;
    if (get_num(&w, "seed", 1, &seed)) return 1;
    if (seed < 0 || seed > 4294967295.0) return bad_field(&w, "seed");
    e->seed = (unsigned int)seed;
    if (!cJSON_IsArray(layers)) return bad_field(&w, "layers");
    if (cJSON_GetArraySize(layers) > VFX_MAX_LAYERS)
        return fail(c, 1, "layers tem mais de %d camadas", VFX_MAX_LAYERS);
    for (int i = 0; i < cJSON_GetArraySize(layers); i++) {
        if (parse_layer(c, cJSON_GetArrayItem(layers, i), i, &e->layers[i])) return 1;
        e->layer_count++;
    }
    return 0;
}

int vfx_parse(const char *json, VfxEffect *out, char *err, int errsz)
{
    Ctx c = {json, err, errsz};
    memset(out, 0, sizeof *out);
    cJSON *root = cJSON_Parse(json);
    if (!root) {
        const char *p = cJSON_GetErrorPtr();
        return fail(&c, p ? line_at(json, p) : 1, "JSON inválido");
    }
    int rc = parse_root(&c, root, out);
    cJSON_Delete(root);
    return rc;
}
