/* Fase 6D: material com shader (material.shader, cull e uniforms) e draw.mesh .obj da camada particles3d. Erro vira
 * "linha N: campo ...", como no resto do parser. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx_json_int.h"
#include "vfx_shader.h"

static const char *const CULLS[] = {"back", "front", "disabled", NULL}; /* na ordem de VfxCull */

/* Caminho em sprites/ terminado em `ext`: sem barra inicial, sem "\" nem "..". */
int caminho_ok(const char *s, const char *ext)
{
    size_t n = strlen(s), k = strlen(ext);
    return s[0] != '/' && !strchr(s, '\\') && !strstr(s, "..") && n > k && strcmp(s + n - k, ext) == 0;
}

/* draw.mesh: um .obj em sprites/ (mesma regra dos caminhos de textura). */
int parse_mesh(const Where *w, const cJSON *mesh, VfxParticles3d *p)
{
    if (!cJSON_IsString(mesh) || strlen(mesh->valuestring) >= VFX_NAME_LEN || !caminho_ok(mesh->valuestring, ".obj"))
        return bad_nested(w, "draw", "mesh");
    strcpy(p->mesh, mesh->valuestring);
    return 0;
}

/* material.cull: "back", "front" ou "disabled"; ausente ou null fica o padrão (back, valor 0 do enum). */
static int parse_cull(const Where *w, const cJSON *cull, VfxParticles3d *p)
{
    int i = 0;
    if (!cull || cJSON_IsNull(cull)) return 0;
    if (!cJSON_IsString(cull)) return bad_nested(w, "material", "cull");
    while (CULLS[i] && strcmp(CULLS[i], cull->valuestring) != 0) i++;
    if (!CULLS[i]) return bad_nested(w, "material", "cull");
    p->cull = (VfxCull)i;
    return 0;
}

/* Uniform numérico: um número, ou uma lista de 2 a 4 números (vec2..vec4). */
static int parse_float_uniform(const Where *w, const char *key, const cJSON *it, VfxUniform *u)
{
    int lista = cJSON_IsArray(it), n = lista ? cJSON_GetArraySize(it) : 1;
    if (n < 1 || (lista && n < 2) || n > 4) return bad_field(w, key);
    for (int i = 0; i < n; i++) {
        const cJSON *c = lista ? cJSON_GetArrayItem(it, i) : it;
        if (!cJSON_IsNumber(c) || !(fabs(c->valuedouble) <= VFX_LIMIT)) return bad_field(w, key);
        u->value[i] = (float)c->valuedouble;
    }
    u->count = n;
    return 0;
}

/* Uniform de textura: caminho .png em sprites/. */
static int parse_path_uniform(const Where *w, const char *key, const cJSON *it, VfxSampler *s)
{
    if (!cJSON_IsString(it) || strlen(it->valuestring) >= VFX_NAME_LEN || !caminho_ok(it->valuestring, ".png"))
        return bad_field(w, key);
    strcpy(s->path, it->valuestring);
    return 0;
}

/* GradientTexture2D: {gradient, from, to, repeat}; gradient é obrigatório; from (padrão (0,0)) e to (padrão (1,0)) são
 * pares; repeat é 0 (clamp), 1 (repeat) ou 2 (mirror). */
static int parse_gradient_uniform(const Where *w, const char *key, const cJSON *it, VfxSampler *s)
{
    const cJSON *grad = cJSON_GetObjectItemCaseSensitive(it, "gradient");
    const cJSON *from = cJSON_GetObjectItemCaseSensitive(it, "from");
    const cJSON *to = cJSON_GetObjectItemCaseSensitive(it, "to");
    const cJSON *rep = cJSON_GetObjectItemCaseSensitive(it, "repeat");
    s->from[0] = s->to[0] = 0;
    s->from[1] = s->to[1] = 0;
    s->to[0] = 1;
    if (!grad || gradient_from(w, key, grad, &s->gradient)) return bad_field(w, key);
    if (from && read_nums(from, 2, s->from)) return bad_field(w, key);
    if (to && read_nums(to, 2, s->to)) return bad_field(w, key);
    if (!rep) return 0;
    if (!cJSON_IsNumber(rep) || rep->valuedouble < 0 || rep->valuedouble > 2 || rep->valuedouble != (int)rep->valuedouble)
        return bad_field(w, key);
    s->repeat = (int)rep->valuedouble;
    return 0;
}

/* Sampler (textura ou gradiente) com o nome do uniform (a chave de `it`); conta só se der certo. */
static int add_sampler(const Where *w, const char *key, const cJSON *it, VfxParticles3d *p)
{
    VfxSampler *s = &p->samplers[p->sampler_count];
    memset(s, 0, sizeof *s);
    strcpy(s->name, it->string);
    if (cJSON_IsObject(it) ? parse_gradient_uniform(w, key, it, s) : parse_path_uniform(w, key, it, s)) return 1;
    p->sampler_count++;
    return 0;
}

/* Uniform numérico do shader, com o nome da chave de `it`; conta só se der certo. */
static int add_float(const Where *w, const char *key, const cJSON *it, VfxParticles3d *p)
{
    VfxUniform *u = &p->shader.uniforms[p->shader.uniform_count];
    memset(u, 0, sizeof *u);
    strcpy(u->name, it->string);
    if (parse_float_uniform(w, key, it, u)) return 1;
    p->shader.uniform_count++;
    return 0;
}

/* Texto ou objeto vão para os samplers; número ou lista, para os uniforms do shader. */
static int add_uniform(const Where *w, const char *key, const cJSON *it, VfxParticles3d *p)
{
    if (cJSON_IsString(it) || cJSON_IsObject(it)) return add_sampler(w, key, it, p);
    return add_float(w, key, it, p);
}

/* "uniforms": no total (numéricos e samplers) no máximo VFX_MAX_UNIFORMS; cada nome é um identificador. */
static int parse_uniforms3d(const Where *w, const cJSON *o, VfxParticles3d *p)
{
    char key[VFX_NAME_LEN + 32];
    const cJSON *it;
    if (cJSON_GetArraySize(o) > VFX_MAX_UNIFORMS) return bad_field(w, "material.uniforms");
    cJSON_ArrayForEach(it, o) {
        snprintf(key, sizeof key, "material.uniforms.%.63s", it->string);
        if (!vfx_is_ident(it->string)) return bad_field(w, key);
        if (p->shader.uniform_count + p->sampler_count == VFX_MAX_UNIFORMS) return bad_field(w, "material.uniforms");
        if (add_uniform(w, key, it, p)) return 1;
    }
    return 0;
}

/* material.vertex_srgb (H1): bool opcional, padrão false. Só tem efeito com color_space linear. */
static int parse_vertex_srgb(const Where *w, const cJSON *m, VfxParticles3d *p)
{
    const cJSON *v = cJSON_GetObjectItemCaseSensitive(m, "vertex_srgb");
    if (!v) return 0;
    if (!cJSON_IsBool(v)) return bad_nested(w, "material", "vertex_srgb");
    p->vertex_srgb = cJSON_IsTrue(v);
    return 0;
}

/* "material": shader (identificador), cull e uniforms. Uniforms sem shader é erro; sem material, nada disso. */
int parse_shader3d(const Where *w, VfxParticles3d *p)
{
    const cJSON *m = cJSON_GetObjectItemCaseSensitive(w->obj, "material");
    const cJSON *sh, *u;
    if (!m || !cJSON_IsObject(m)) return 0;
    sh = cJSON_GetObjectItemCaseSensitive(m, "shader");
    u = cJSON_GetObjectItemCaseSensitive(m, "uniforms");
    if (parse_cull(w, cJSON_GetObjectItemCaseSensitive(m, "cull"), p) || parse_vertex_srgb(w, m, p)) return 1;
    if (!sh || cJSON_IsNull(sh)) return u && !cJSON_IsNull(u) ? bad_nested(w, "material", "uniforms") : 0;
    if (!cJSON_IsString(sh) || !vfx_is_ident(sh->valuestring)) return bad_nested(w, "material", "shader");
    strcpy(p->shader.shader, sh->valuestring);
    if (!u || cJSON_IsNull(u)) return 0;
    if (!cJSON_IsObject(u)) return bad_nested(w, "material", "uniforms");
    return parse_uniforms3d(w, u, p);
}
