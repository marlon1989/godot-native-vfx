/* Texto JSON -> VfxEffect. Todo erro vira "linha N: ..." em err. */
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "cJSON.h"
#include "vfx.h"
#include "vfx_json_int.h"
#include "vfx_shader.h"

#define VFX_MAX_STOPS 16

static int line_at(const char *text, const char *pos)
{
    int line = 1;
    for (const char *p = text; p < pos && *p; p++)
        if (*p == '\n') line++;
    return line;
}

int fail(Ctx *c, int line, const char *fmt, ...)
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

/* Fim de uma string que começa na aspa p: o caractere após a aspa de fechamento, ou NULL se não fecha. */
static const char *skip_str(const char *p)
{
    for (p++; *p && *p != '"'; p++)
        if (*p == '\\' && p[1]) p++;
    return *p ? p + 1 : NULL;
}

/* A string entre q (aspa de abertura) e end é a chave seg[0..n) seguida de ':'. */
static int is_key(const char *q, const char *end, const char *seg, size_t n)
{
    const char *a = end + strspn(end, " \t\r\n");
    return (size_t)(end - q - 2) == n && strncmp(q + 1, seg, n) == 0 && *a == ':';
}

/* Varre o texto por profundidade: só conta chave de nível 1 (dentro do '{' da raiz), nunca dentro de string. */
int root_line(const Ctx *c, const char *key)
{
    size_t n = strcspn(key, ".");
    const char *p = c->text;
    int depth = 0;
    while (*p) {
        if (*p == '"') {
            const char *end = skip_str(p);
            if (!end) break;
            if (depth == 1 && is_key(p, end, key, n)) return line_at(c->text, p);
            p = end;
            continue;
        }
        if (*p == '{' || *p == '[') depth++;
        if (*p == '}' || *p == ']') depth--;
        p++;
    }
    return line_at(c->text, c->text + strspn(c->text, " \t\r\n"));
}

int bad_field(const Where *w, const char *key)
{
    char buf[80];
    int line = w->layer < 0 ? root_line(w->c, key) : w->line;
    return fail(w->c, line, "campo \"%s\" ausente ou inválido", path(w, key, buf));
}

int get_num(const Where *w, const char *key, int required, double *v)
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

/* Nome de sprite sem barras nem "..": fica dentro de sprites/. */
static int nome_seguro(const char *s)
{
    return !strpbrk(s, "/\\") && !strstr(s, "..");
}

/* "#rrggbb" ou "#rrggbbaa"; 0 = ok. */
static int hex_color(const char *s, VfxColor *out)
{
    unsigned v[4] = {0, 0, 0, 255};
    size_t n = strlen(s);
    if ((n != 7 && n != 9) || s[0] != '#' || strspn(s + 1, "0123456789abcdefABCDEF") != n - 1) return 1;
    for (size_t i = 0; i < (n - 1) / 2; i++) sscanf(s + 1 + 2 * i, "%2x", &v[i]);
    *out = (VfxColor){(unsigned char)v[0], (unsigned char)v[1], (unsigned char)v[2], (unsigned char)v[3]};
    return 0;
}

static int parse_color(const Where *w, const char *key, VfxColor *out)
{
    char s[VFX_NAME_LEN], buf[80];
    if (get_str(w, key, 1, s)) return 1;
    if (hex_color(s, out)) return fail(w->c, w->line, "%s \"%s\" inválida", path(w, key, buf), s);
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
    if (!nome_seguro(f->sheet)) return bad_field(w, "sheet");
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

/* Número ou lista de 1 a 4 números, em v[0..count-1]. */
static int parse_uniform_value(const cJSON *it, VfxUniform *u)
{
    int n = cJSON_IsArray(it) ? cJSON_GetArraySize(it) : 1;
    if (n < 1 || n > 4) return 1;
    for (int i = 0; i < n; i++) {
        const cJSON *c = cJSON_IsArray(it) ? cJSON_GetArrayItem(it, i) : it;
        if (!cJSON_IsNumber(c) || fabs(c->valuedouble) > VFX_LIMIT) return 1;
        u->value[i] = (float)c->valuedouble;
    }
    u->count = n;
    return 0;
}

/* "uniforms": {nome: número | [números]}, no máximo VFX_MAX_UNIFORMS; ausente = nenhum. */
static int parse_uniforms(const Where *w, VfxShader *s)
{
    char key[VFX_NAME_LEN + 16];
    const cJSON *o = cJSON_GetObjectItemCaseSensitive(w->obj, "uniforms"), *it;
    if (!o) return 0;
    if (!cJSON_IsObject(o) || cJSON_GetArraySize(o) > VFX_MAX_UNIFORMS) return bad_field(w, "uniforms");
    cJSON_ArrayForEach(it, o) {
        VfxUniform *u = &s->uniforms[s->uniform_count];
        snprintf(key, sizeof key, "uniforms.%.63s", it->string);
        if (!vfx_is_ident(it->string) || parse_uniform_value(it, u)) return bad_field(w, key);
        strcpy(u->name, it->string);
        s->uniform_count++;
    }
    return 0;
}

static int parse_shader(const Where *w, VfxShader *s)
{
    if (get_str(w, "shader", 1, s->shader)) return 1;
    if (!vfx_is_ident(s->shader)) return bad_field(w, "shader");
    return parse_uniforms(w, s);
}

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
static int parse_gradient(const Where *w, VfxGradient *g)
{
    const cJSON *c = cJSON_GetObjectItemCaseSensitive(w->obj, "color");
    if (!c) return 0;
    return gradient_from(w, "color", cJSON_GetObjectItemCaseSensitive(c, "gradient"), g);
}

/* Limites de um inteiro opcional, inclusive. */
typedef struct { double lo, hi; } Intervalo;

/* Inteiro opcional em [lo, hi]; *v traz o padrão. */
static int get_int_range(const Where *w, const char *key, Intervalo r, int *v)
{
    double d = *v;
    if (get_num(w, key, 0, &d)) return 1;
    if (d < r.lo || d > r.hi || d != (int)d) return bad_field(w, key);
    *v = (int)d;
    return 0;
}

static int parse_motion(const Where *w, VfxParticles *p)
{
    if (!cJSON_GetObjectItemCaseSensitive(w->obj, "life")) return bad_field(w, "life");
    if (parse_param(w, "life", 1, &p->life) || parse_param(w, "speed", -VFX_LIMIT, &p->speed)) return 1;
    if (parse_param(w, "angle", -VFX_LIMIT, &p->angle)) return 1;
    return parse_param(w, "gravity", -VFX_LIMIT, &p->gravity) || parse_param(w, "scale", 0, &p->scale);
}

static int parse_particles(const Where *w, VfxParticles *p)
{
    double rate = 0;
    p->max_particles = 256;
    p->angle.max = 360;
    p->scale.min = p->scale.max = 1;
    if (parse_motion(w, p)) return 1;
    if (get_int_range(w, "max_particles", (Intervalo){1, VFX_MAX_PARTICLES}, &p->max_particles)) return 1;
    if (get_int_range(w, "burst", (Intervalo){0, VFX_MAX_BURST}, &p->burst) || get_num(w, "rate", 0, &rate)) return 1;
    if (rate < 0 || rate > VFX_MAX_RATE) return bad_field(w, "rate");
    p->rate = (float)rate;
    return parse_gradient(w, &p->color);
}

/* Eixo opcional de "velocity" (padrão 0): número com |valor| <= VFX_LIMIT. */
static int get_axis(const Where *w, const cJSON *obj, const char *key, float *dst)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!it) return 0;
    if (!cJSON_IsNumber(it) || fabs(it->valuedouble) > VFX_LIMIT)
        return fail(w->c, w->line, "campo \"layers[%d].velocity.%s\" ausente ou inválido", w->layer, key);
    *dst = (float)it->valuedouble;
    return 0;
}

/* "velocity": {"x": n, "y": n} em px/s; ausente = (0, 0). */
static int parse_velocity(const Where *w, VfxTrail *t)
{
    const cJSON *v = cJSON_GetObjectItemCaseSensitive(w->obj, "velocity");
    if (!v) return 0;
    if (!cJSON_IsObject(v)) return bad_field(w, "velocity");
    return get_axis(w, v, "x", &t->vx) || get_axis(w, v, "y", &t->vy);
}

/* Obrigatórios do rastro: width em (0, 1000] e duration inteiro em [1, 600]. */
static int parse_trail_size(const Where *w, VfxTrail *t)
{
    double width = 0, duration = 0;
    if (get_num(w, "width", 1, &width) || get_num(w, "duration", 1, &duration)) return 1;
    if (!(width > 0 && width <= 1000)) return bad_field(w, "width");
    if (duration < 1 || duration > 600 || duration != (int)duration) return bad_field(w, "duration");
    t->width = (float)width;
    t->duration = (int)duration;
    return 0;
}

/* Opcionais do rastro: velocity e gravity (padrão 0), texture (sprite) e gradient (padrão branco). */
static int parse_trail_look(const Where *w, VfxTrail *t)
{
    double gravity = 0;
    const cJSON *grad = cJSON_GetObjectItemCaseSensitive(w->obj, "gradient");
    if (parse_velocity(w, t) || get_num(w, "gravity", 0, &gravity)) return 1;
    if (fabs(gravity) > VFX_LIMIT) return bad_field(w, "gravity");
    if (get_str(w, "texture", 0, t->texture)) return 1;
    if (t->texture[0] && !nome_seguro(t->texture)) return bad_field(w, "texture");
    if (grad && gradient_from(w, "gradient", grad, &t->gradient)) return 1;
    t->gravity = (float)gravity;
    return 0;
}

static int parse_trail(const Where *w, VfxTrail *t)
{
    return parse_trail_size(w, t) || parse_trail_look(w, t);
}

/* "screen": amplitude obrigatória em [0, 1000] px; decay em [0, 1] (padrão 0,3); shader opcional, e uniforms só com ele. */
static int parse_screen(const Where *w, VfxScreen *s)
{
    double amp = 0, decay = 0.3;
    if (get_num(w, "amplitude", 1, &amp) || get_num(w, "decay", 0, &decay)) return 1;
    if (!(amp >= 0 && amp <= 1000)) return bad_field(w, "amplitude");
    if (!(decay >= 0 && decay <= 1)) return bad_field(w, "decay");
    s->amplitude = (float)amp;
    s->decay = (float)decay;
    if (!cJSON_GetObjectItemCaseSensitive(w->obj, "shader"))
        return cJSON_GetObjectItemCaseSensitive(w->obj, "uniforms") ? bad_field(w, "uniforms") : 0;
    return parse_shader(w, &s->post);
}

/* Campos próprios de cada tipo de camada; tipo desconhecido é erro. */
static int parse_by_type(const Where *w, const char *type, VfxLayer *l)
{
    if (strcmp(type, "flipbook") == 0) {
        l->type = VFX_LAYER_FLIPBOOK;
        return parse_flipbook(w, &l->as.flipbook);
    }
    if (strcmp(type, "particles") == 0) {
        l->type = VFX_LAYER_PARTICLES;
        return parse_particles(w, &l->as.particles);
    }
    if (strcmp(type, "flash") == 0) {
        l->type = VFX_LAYER_FLASH;
        return parse_flash(w, &l->as.flash);
    }
    if (strcmp(type, "shader") == 0) {
        l->type = VFX_LAYER_SHADER;
        return parse_shader(w, &l->as.shader);
    }
    if (strcmp(type, "trail") == 0) {
        l->type = VFX_LAYER_TRAIL;
        return parse_trail(w, &l->as.trail);
    }
    if (strcmp(type, "screen") == 0) {
        l->type = VFX_LAYER_SCREEN;
        return parse_screen(w, &l->as.screen);
    }
    if (strcmp(type, "particles3d") == 0 || strcmp(type, "trail3d") == 0) return parse_3d_layer(w, type, l);
    return fail(w->c, w->line, "layers[%d].type \"%s\" ainda não suportado", w->layer, type);
}

static int parse_layer(Ctx *c, const cJSON *o, int idx, VfxLayer *l)
{
    Where w = {c, o, layer_line(c, idx), idx};
    char type[VFX_NAME_LEN];
    double start = 0;
    if (get_str(&w, "type", 1, type) || get_num(&w, "start", 0, &start)) return 1;
    if (start < 0 || start > 1e6 || start != floor(start)) return bad_field(&w, "start");
    l->start = (int)start;
    if (linear_rejects_layer(&w, type)) return 1;
    if (parse_end_follow(&w, type, start, l)) return 1;
    if (parse_by_type(&w, type, l)) return 1;
    return check_layer_timing(&w, l);
}

static int parse_root(Ctx *c, const cJSON *root, VfxEffect *e)
{
    Where w = {c, root, 0, -1}; /* raiz: a linha vem de root_line(), não de w.line */
    double seed = 0;
    const cJSON *layers = cJSON_GetObjectItemCaseSensitive(root, "layers");
    if (get_str(&w, "id", 1, e->id) || get_pos_int(&w, "duration", &e->duration)) return 1;
    if (get_num(&w, "seed", 1, &seed)) return 1;
    if (seed < 0 || seed > 4294967295.0) return bad_field(&w, "seed");
    e->seed = (unsigned int)seed;
    if (parse_color_space(&w, e)) return 1;
    if (parse_camera(&w, &e->camera) || parse_floor(&w, e) || parse_motion_root(&w, e) || parse_glow_root(&w, e)) return 1;
    if (!cJSON_IsArray(layers)) return bad_field(&w, "layers");
    if (cJSON_GetArraySize(layers) > VFX_MAX_LAYERS)
        return fail(c, root_line(c, "layers"), "layers tem mais de %d camadas", VFX_MAX_LAYERS);
    for (int i = 0; i < cJSON_GetArraySize(layers); i++) {
        if (parse_layer(c, cJSON_GetArrayItem(layers, i), i, &e->layers[i])) return 1;
        e->layer_count++;
    }
    return 0;
}

int vfx_parse(const char *json, VfxEffect *out, char *err, int errsz)
{
    Ctx c = {json, err, errsz, 0};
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
