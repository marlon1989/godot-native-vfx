/* Fase 6C/6D/6E: camadas particles3d (todos os campos da simulação, o material e a malha), trail3d (comprimento,
 * textura, rolagem, rampa, curva e bandeiras), o movimento (motion) e a câmera e o chão da raiz. O material com shader
 * fica em vfx_json_mat.c. */
#include <math.h>
#include <string.h>
#include "vfx_json_int.h"

static const float IDENTIDADE[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};

/* Faixa aceita de um campo numérico: [lo, hi], e inteiro quando `inteiro`. */
typedef struct { double lo, hi; int inteiro; } Faixa;
static const Faixa R01 = {0, 1, 0}, POSITIVO = {0, VFX_LIMIT, 0}, QUALQUER = {-VFX_LIMIT, VFX_LIMIT, 0};
static const Faixa SPREAD = {0, 180, 0};
static const Faixa SEGUNDOS = {0, 10, 0}; /* length_seconds do rastro */

/* Objeto de onde se lêem os campos: a própria camada (grupo NULL) ou um sub-objeto, como "emission". */
typedef struct { const Where *w; const cJSON *o; const char *grupo; } Campo;

int read_nums(const cJSON *arr, int n, float *out)
{
    if (!cJSON_IsArray(arr) || cJSON_GetArraySize(arr) != n) return 1;
    for (int i = 0; i < n; i++) {
        const cJSON *it = cJSON_GetArrayItem(arr, i);
        if (!cJSON_IsNumber(it) || !(fabs(it->valuedouble) <= VFX_LIMIT)) return 1;
        out[i] = (float)it->valuedouble;
    }
    return 0;
}

/* Campo de um objeto dentro da camada: "campo layers[i].sub.key ausente ou inválido". */
int bad_nested(const Where *w, const char *sub, const char *key)
{
    return fail(w->c, w->line, "campo \"layers[%d].%s.%s\" ausente ou inválido", w->layer, sub, key);
}

/* Erro do campo `key` de k: com o nome do grupo quando há um ("emission.radius"). */
static int erro_campo(const Campo *k, const char *key)
{
    if (!k->grupo) return bad_field(k->w, key);
    return bad_nested(k->w, k->grupo, key);
}

/* Número opcional em `key` dentro de r; ausente mantém *v (o padrão já escrito). */
static int num_in(const Campo *k, const char *key, Faixa r, float *v)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(k->o, key);
    if (!it) return 0;
    if (!cJSON_IsNumber(it) || it->valuedouble < r.lo || it->valuedouble > r.hi) return erro_campo(k, key);
    *v = (float)it->valuedouble;
    return 0;
}

/* Inteiro opcional em [lo, hi]; ausente mantém *v. */
static int int_in(const Campo *k, const char *key, Faixa r, int *v)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(k->o, key);
    if (!it) return 0;
    if (!cJSON_IsNumber(it) || it->valuedouble < r.lo || it->valuedouble > r.hi ||
        it->valuedouble != (int)it->valuedouble)
        return erro_campo(k, key);
    *v = (int)it->valuedouble;
    return 0;
}

/* Lista de n números opcional (|v| <= VFX_LIMIT); ausente mantém out. */
static int vec_in(const Campo *k, const char *key, int n, float *out)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(k->o, key);
    if (!it) return 0;
    return read_nums(it, n, out) ? erro_campo(k, key) : 0;
}

/* Booleano opcional; ausente mantém *v. */
static int bool_in(const Campo *k, const char *key, int *v)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(k->o, key);
    if (!it) return 0;
    if (!cJSON_IsBool(it)) return erro_campo(k, key);
    *v = cJSON_IsTrue(it);
    return 0;
}

/* Texto opcional entre as opções de `nomes` (lista terminada em NULL); o índice da opção vai para *v. */
static int enum_in(const Campo *k, const char *key, const char *const *nomes, int *v)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(k->o, key);
    if (!it) return 0;
    if (!cJSON_IsString(it)) return erro_campo(k, key);
    for (int i = 0; nomes[i]; i++)
        if (strcmp(nomes[i], it->valuestring) == 0) {
            *v = i;
            return 0;
        }
    return erro_campo(k, key);
}

/* Sub-objeto opcional `key`: ausente ou null dá NULL e não é erro; outro tipo é erro. */
static int obj_in(const Campo *k, const char *key, const cJSON **out)
{
    const cJSON *o = cJSON_GetObjectItemCaseSensitive(k->o, key);
    *out = NULL;
    if (!o || cJSON_IsNull(o)) return 0;
    if (!cJSON_IsObject(o)) return erro_campo(k, key);
    *out = o;
    return 0;
}

/* "transform": 12 números (base por linhas, depois a origem); ausente = identidade. */
static int parse_transform(const Where *w, float *m)
{
    const cJSON *t = cJSON_GetObjectItemCaseSensitive(w->obj, "transform");
    if (!t) {
        memcpy(m, IDENTIDADE, sizeof IDENTIDADE);
        return 0;
    }
    return read_nums(t, 12, m) ? bad_field(w, "transform") : 0;
}

/* "life" do rastro (trail3d) em frames (inteiro de 1 a 1e6); ausente = 0, que quer dizer a duração do efeito. */
static int parse_life(const Where *w, int *life)
{
    double d = 0;
    *life = 0;
    if (!cJSON_GetObjectItemCaseSensitive(w->obj, "life")) return 0;
    if (get_num(w, "life", 1, &d)) return 1;
    if (d < 1 || d > 1e6 || d != (int)d) return bad_field(w, "life");
    *life = (int)d;
    return 0;
}

/* "life" da partícula: obrigatório, inteiro de 1 a 1e6 frames. */
static int parse_life3d(const Where *w, VfxParticles3d *p)
{
    double d = 0;
    if (get_num(w, "life", 1, &d)) return 1;
    if (d < 1 || d > 1e6 || d != (int)d) return bad_field(w, "life");
    p->life = (int)d;
    return 0;
}

/* "material": texture (caminho em sprites/, opcional; null = sem) e blend ("add" = aditivo, o resto = alfa). */
static int parse_material(const Where *w, VfxParticles3d *p)
{
    const cJSON *m = cJSON_GetObjectItemCaseSensitive(w->obj, "material");
    const cJSON *tex, *blend;
    if (!m || cJSON_IsNull(m)) return 0;
    if (!cJSON_IsObject(m)) return bad_field(w, "material");
    tex = cJSON_GetObjectItemCaseSensitive(m, "texture");
    blend = cJSON_GetObjectItemCaseSensitive(m, "blend");
    if (tex && !cJSON_IsNull(tex)) {
        if (!cJSON_IsString(tex) || strlen(tex->valuestring) >= VFX_NAME_LEN || !caminho_ok(tex->valuestring, ".png"))
            return bad_nested(w, "material", "texture");
        strcpy(p->texture, tex->valuestring);
    }
    if (blend && !cJSON_IsNull(blend)) {
        if (!cJSON_IsString(blend)) return bad_nested(w, "material", "blend");
        p->blend = strcmp(blend->valuestring, "add") == 0 ? VFX_BLEND_ADD : VFX_BLEND_ALPHA;
    }
    return 0;
}

/* "material": billboard (none, enabled, fixed_y, particles) e priority (inteiro de -128 a 127). */
static int parse_material3d(const Where *w, VfxParticles3d *p)
{
    static const char *const BILLBOARDS[] = {"none", "enabled", "fixed_y", "particles", NULL};
    const Campo k = {w, w->obj, NULL};
    Campo km;
    const cJSON *m;
    int bb = 0;
    if (obj_in(&k, "material", &m)) return 1;
    km = (Campo){w, m, "material"};
    if (enum_in(&km, "billboard", BILLBOARDS, &bb)) return 1;
    p->billboard = (VfxBillboard)bb;
    return int_in(&km, "priority", (Faixa){-128, 127, 1}, &p->priority);
}

/* "draw": a malha "quad" com size [w, h] (padrão [1,1]) ou um .obj em sprites/ (parse_mesh, que ignora o size);
 * draw null ou ausente = quad [1,1]. */
static int parse_draw(const Where *w, VfxParticles3d *p)
{
    const cJSON *d = cJSON_GetObjectItemCaseSensitive(w->obj, "draw");
    const cJSON *mesh, *sz;
    p->size[0] = p->size[1] = 1;
    if (!d || cJSON_IsNull(d)) return 0;
    if (!cJSON_IsObject(d)) return bad_field(w, "draw");
    mesh = cJSON_GetObjectItemCaseSensitive(d, "mesh");
    if (mesh && !(cJSON_IsString(mesh) && strcmp(mesh->valuestring, "quad") == 0)) return parse_mesh(w, mesh, p);
    sz = cJSON_GetObjectItemCaseSensitive(d, "size");
    if (!sz) return 0;
    return read_nums(sz, 2, p->size) ? bad_nested(w, "draw", "size") : 0;
}

/* Padrões do Godot 4.4 para os campos que faltam (o importador já escreve todos). Zera o resto. */
static void defaults3d(VfxParticles3d *p)
{
    memset(p, 0, sizeof *p);
    memcpy(p->transform, IDENTIDADE, sizeof IDENTIDADE);
    p->amount = 8;
    p->emission.radius = 1;
    p->emission.extents[0] = p->emission.extents[1] = p->emission.extents[2] = 1;
    p->emission.scale[0] = p->emission.scale[1] = p->emission.scale[2] = 1;
    p->direction[0] = 1;
    p->spread = 45;
    p->gravity[1] = -9.8f;
    p->scale.min = p->scale.max = 1;
    p->color[0] = p->color[1] = p->color[2] = p->color[3] = 1;
    p->alpha.min = p->alpha.max = 1;
    p->size[0] = p->size[1] = 1;
}

/* Emissão, o que é o padrão: amount, life_random, explosiveness, randomness e os três bools. */
static int parse_emitter(const Where *w, VfxParticles3d *p)
{
    const Campo k = {w, w->obj, NULL};
    int os = p->one_shot, lc = p->local_coords, ay = p->align_y;
    int r = int_in(&k, "amount", (Faixa){1, VFX_MAX_PARTICLES, 1}, &p->amount) ||
           num_in(&k, "life_random", R01, &p->life_random) ||
           num_in(&k, "explosiveness", R01, &p->explosiveness) ||
           num_in(&k, "randomness", R01, &p->randomness) ||
           bool_in(&k, "one_shot", &os) ||
           bool_in(&k, "local_coords", &lc) ||
           bool_in(&k, "align_y", &ay);
    p->one_shot = (unsigned char)os;
    p->local_coords = (unsigned char)lc;
    p->align_y = (unsigned char)ay;
    return r;
}

/* "seed": seed fixa da camada, inteiro de 0 a 2^32 − 1 (use_fixed_seed + seed do GPUParticles3D); ausente = a camada
 * sorteia pela seed do efeito e pelo próprio índice. */
static int parse_seed3d(const Where *w, VfxParticles3d *p)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(w->obj, "seed");
    double v;
    if (!it) return 0;
    if (!cJSON_IsNumber(it)) return bad_field(w, "seed");
    v = it->valuedouble;
    if (!(v >= 0 && v <= 4294967295.0) || v != floor(v)) return bad_field(w, "seed");
    p->has_seed = 1;
    p->seed = (unsigned int)v;
    return 0;
}

/* "emission": shape (point, sphere, sphere_surface ou box), radius (>= 0), extents (>= 0 cada eixo) e scale. */
static int parse_emission(const Where *w, VfxParticles3d *p)
{
    static const char *const FORMAS[] = {"point", "sphere", "sphere_surface", "box", NULL};
    const Campo kl = {w, w->obj, NULL};
    const cJSON *o;
    Campo k;
    int shape = (int)p->emission.shape;
    if (obj_in(&kl, "emission", &o)) return 1;
    k = (Campo){w, o, "emission"};
    if (enum_in(&k, "shape", FORMAS, &shape)) return 1;
    p->emission.shape = (VfxEmitShape)shape;
    if (num_in(&k, "radius", POSITIVO, &p->emission.radius) || vec_in(&k, "extents", 3, p->emission.extents))
        return 1;
    if (vec_in(&k, "scale", 3, p->emission.scale)) return 1;
    for (int i = 0; i < 3; i++)
        if (p->emission.extents[i] < 0) return erro_campo(&k, "extents");
    return 0;
}

/* "direction" (não nula), "spread" em [0, 180], "gravity" e as faixas de speed, radial_accel, damping e angle. */
static int parse_motion3d(const Where *w, VfxParticles3d *p)
{
    const Campo k = {w, w->obj, NULL};
    float len2;
    if (vec_in(&k, "direction", 3, p->direction) || num_in(&k, "spread", SPREAD, &p->spread)) return 1;
    if (vec_in(&k, "gravity", 3, p->gravity)) return 1;
    len2 = p->direction[0] * p->direction[0] + p->direction[1] * p->direction[1] + p->direction[2] * p->direction[2];
    if (!(len2 > 0)) return bad_field(w, "direction");
    return parse_param(w, "speed", 0, &p->speed) || parse_param(w, "radial_accel", -VFX_LIMIT, &p->radial) ||
           parse_param(w, "damping", 0, &p->damping) || parse_param(w, "angle", -VFX_LIMIT, &p->angle);
}

/* "scale": {min,max,curve} ou {min,max,curve_xyz:[cx,cy,cz]}: cx na largura, cy na altura e cz na profundidade (só a
 * malha usa; o billboard de quad não). */
static int parse_scale3d(const Where *w, VfxParticles3d *p)
{
    const cJSON *o, *xyz;
    if (parse_param(w, "scale", 0, &p->scale)) return 1;
    o = cJSON_GetObjectItemCaseSensitive(w->obj, "scale");
    xyz = o ? cJSON_GetObjectItemCaseSensitive(o, "curve_xyz") : NULL;
    if (!xyz) return 0;
    if (!cJSON_IsArray(xyz) || cJSON_GetArraySize(xyz) != 3) return bad_nested(w, "scale", "curve_xyz");
    return parse_curve(w, "scale.curve_xyz", cJSON_GetArrayItem(xyz, 0), &p->scale) ||
           parse_curve(w, "scale.curve_xyz", cJSON_GetArrayItem(xyz, 1), &p->scale_y) ||
           parse_curve(w, "scale.curve_xyz", cJSON_GetArrayItem(xyz, 2), &p->scale_z);
}

/* "color" [r,g,b,a] HDR; "color_ramp" (gradiente [[t,"#hex"]]) e "alpha_curve" (curva), se houver. */
static int parse_color3d(const Where *w, VfxParticles3d *p)
{
    const cJSON *ramp = cJSON_GetObjectItemCaseSensitive(w->obj, "color_ramp");
    const cJSON *alpha = cJSON_GetObjectItemCaseSensitive(w->obj, "alpha_curve");
    const Campo k = {w, w->obj, NULL};
    if (vec_in(&k, "color", 4, p->color)) return 1;
    if (ramp && !cJSON_IsNull(ramp) && gradient_from(w, "color_ramp", ramp, &p->color_ramp)) return 1;
    if (alpha && !cJSON_IsNull(alpha) && parse_curve(w, "alpha_curve", alpha, &p->alpha)) return 1;
    return 0;
}

/* "turbulence": null ou ausente = desligada; senão strength, scale, speed [3], speed_random em [0, 1] e
 * influence {min, max} (ambos >= 0). */
static int parse_turbulence(const Where *w, VfxParticles3d *p)
{
    const Campo kl = {w, w->obj, NULL};
    const cJSON *t, *inf;
    Campo kt, ki;
    VfxTurbulence *tb = &p->turbulence;
    if (obj_in(&kl, "turbulence", &t) || !t) return 0;
    kt = (Campo){w, t, "turbulence"};
    tb->on = 1;
    tb->strength = 1;
    tb->scale = 9;
    tb->speed_random = 0.2f;
    tb->influence_min = tb->influence_max = 0.1f;
    if (num_in(&kt, "strength", QUALQUER, &tb->strength) || num_in(&kt, "scale", POSITIVO, &tb->scale) ||
        vec_in(&kt, "speed", 3, tb->speed) || num_in(&kt, "speed_random", R01, &tb->speed_random))
        return 1;
    if (obj_in(&kt, "influence", &inf)) return 1;
    ki = (Campo){w, inf, "turbulence.influence"};
    return num_in(&ki, "min", POSITIVO, &tb->influence_min) || num_in(&ki, "max", POSITIVO, &tb->influence_max);
}

/* "collision": null ou ausente = sem colisão; senão bounce e friction em [0, 1]. */
static int parse_collision(const Where *w, VfxParticles3d *p)
{
    const Campo kl = {w, w->obj, NULL};
    const cJSON *c;
    Campo kc;
    if (obj_in(&kl, "collision", &c) || !c) return 0;
    kc = (Campo){w, c, "collision"};
    p->collision.on = 1;
    return num_in(&kc, "bounce", R01, &p->collision.bounce) || num_in(&kc, "friction", R01, &p->collision.friction);
}

/* "amount" com o padrão do Godot e os campos da simulação, na ordem do PLANO_VFX.md. */
static int parse_particles3d(const Where *w, VfxParticles3d *p)
{
    defaults3d(p);
    if (parse_transform(w, p->transform) || parse_life3d(w, p)) return 1;
    if (parse_emitter(w, p) || parse_seed3d(w, p) || parse_emission(w, p) || parse_motion3d(w, p)) return 1;
    if (parse_scale3d(w, p) || parse_color3d(w, p) || parse_turbulence(w, p) || parse_collision(w, p)) return 1;
    if (parse_material(w, p) || parse_material3d(w, p) || parse_shader3d(w, p)) return 1;
    return parse_draw(w, p);
}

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

#define VFX_MAX_STOPS 16
typedef struct { double t; float rgba[4]; } HdrStop;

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
        if (hdr_stop(cJSON_GetArrayItem(ramp, i), i ? st[i-1].t : -1, &st[i])) return bad_field(k->w, "color_ramp");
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
static int parse_trail3d(const Where *w, VfxTrail3d *t)
{
    const Campo k = {w, w->obj, NULL};
    if (parse_transform(w, t->transform) || parse_life(w, &t->life)) return 1;
    if (parse_trail_length(&k, t) || parse_trail_texture(&k, t)) return 1;
    if (vec_in(&k, "scroll", 2, t->scroll)) return 1;
    return int_in(&k, "priority", (Faixa){-128, 127, 1}, &t->priority) || parse_trail_look(&k, t);
}

/* "motion" da raiz (Fase 6E): velocity [x,y,z], em unidades por segundo; null ou ausente = parado. */
int parse_motion_root(const Where *w, VfxEffect *e)
{
    const cJSON *m = cJSON_GetObjectItemCaseSensitive(w->obj, "motion"), *v;
    if (!m || cJSON_IsNull(m)) return 0;
    if (!cJSON_IsObject(m)) return bad_field(w, "motion");
    v = cJSON_GetObjectItemCaseSensitive(m, "velocity");
    if (!v) return 0;
    if (read_nums(v, 3, e->velocity)) return fail(w->c, root_line(w->c, "motion"), "campo \"motion.velocity\" ausente ou inválido");
    return 0;
}

int parse_3d_layer(const Where *w, const char *type, VfxLayer *l)
{
    if (strcmp(type, "trail3d") == 0) {
        l->type = VFX_LAYER_TRAIL3D;
        return parse_trail3d(w, &l->as.trail3d);
    }
    l->type = VFX_LAYER_PARTICLES3D;
    return parse_particles3d(w, &l->as.particles3d);
}

/* "camera" da raiz: position e target (3 números cada) e fov em (0, 180) graus; cada campo ausente vale o padrão. */
int parse_camera(const Where *w, VfxCamera *c)
{
    const cJSON *o = cJSON_GetObjectItemCaseSensitive(w->obj, "camera");
    const cJSON *pos, *tgt, *fov;
    *c = (VfxCamera){{0, 2, 6}, {0, -0.5f, 0}, 50};
    if (!o) return 0;
    if (!cJSON_IsObject(o)) return bad_field(w, "camera");
    pos = cJSON_GetObjectItemCaseSensitive(o, "position");
    tgt = cJSON_GetObjectItemCaseSensitive(o, "target");
    fov = cJSON_GetObjectItemCaseSensitive(o, "fov");
    if (pos && read_nums(pos, 3, c->position)) return bad_field(w, "camera.position");
    if (tgt && read_nums(tgt, 3, c->target)) return bad_field(w, "camera.target");
    if (!fov) return 0;
    if (!cJSON_IsNumber(fov) || !(fov->valuedouble > 0 && fov->valuedouble < 180)) return bad_field(w, "camera.fov");
    c->fov = (float)fov->valuedouble;
    return 0;
}

/* "floor" da raiz (Fase 6C): y do chão, número com |v| <= VFX_LIMIT; null ou ausente = sem chão. */
int parse_floor(const Where *w, VfxEffect *e)
{
    const cJSON *f = cJSON_GetObjectItemCaseSensitive(w->obj, "floor");
    if (!f || cJSON_IsNull(f)) return 0;
    if (!cJSON_IsNumber(f) || !(fabs(f->valuedouble) <= VFX_LIMIT)) return bad_field(w, "floor");
    e->has_floor = 1;
    e->floor_y = (float)f->valuedouble;
    return 0;
}
