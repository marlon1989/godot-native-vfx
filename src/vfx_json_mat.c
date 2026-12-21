#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx_json_int.h"
#include "vfx_shader.h"

static const char *const CULLS[] = {"back", "front", "disabled", NULL};

int read_asset_path(const cJSON *item, const char *ext, char *out)
{
    if (!cJSON_IsString(item)) return 1;
    const char *s = item->valuestring;
    size_t n = strlen(s), k = strlen(ext);
    if (n >= VFX_NAME_LEN || n <= k || s[0] == '/' || strchr(s, '\\') || strstr(s, "..") || strcmp(s + n - k, ext))
        return 1;
    strcpy(out, s);
    return 0;
}

int parse_texture(const Campo *k, char *out)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(k->o, "texture");
    if (!item || cJSON_IsNull(item)) return 0;
    return read_asset_path(item, ".png", out) ? erro_campo(k, "texture") : 0;
}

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

static int add_sampler(const Where *w, const char *key, const cJSON *it, VfxParticles3d *p)
{
    VfxSampler *s = &p->samplers[p->sampler_count];
    memset(s, 0, sizeof *s);
    strcpy(s->name, it->string);
    if (cJSON_IsObject(it)) {
        if (parse_gradient_uniform(w, key, it, s)) return 1;
    } else if (read_asset_path(it, ".png", s->path)) return bad_field(w, key);
    p->sampler_count++;
    return 0;
}

static int add_float(const Where *w, const char *key, const cJSON *it, VfxParticles3d *p)
{
    VfxUniform *u = &p->shader.uniforms[p->shader.uniform_count];
    memset(u, 0, sizeof *u);
    strcpy(u->name, it->string);
    if (parse_uniform_value(it, 2, u)) return bad_field(w, key);
    p->shader.uniform_count++;
    return 0;
}

static int add_uniform(const Where *w, const char *key, const cJSON *it, VfxParticles3d *p)
{
    if (cJSON_IsString(it) || cJSON_IsObject(it)) return add_sampler(w, key, it, p);
    return add_float(w, key, it, p);
}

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

static int scalar_uniforms(const Where *w, VfxShader *s, const char *const *names, int count)
{
    VfxUniform values[VFX_MAX_UNIFORMS] = {0};
    if (count > VFX_MAX_UNIFORMS) return bad_field(w, "material.uniforms");
    for (int i = 0; i < s->uniform_count; i++) {
        const VfxUniform *u = &s->uniforms[i];
        int k = 0;
        while (k < count && strcmp(names[k], u->name)) k++;
        if (k == count || values[k].count || u->count != 1) return bad_field(w, "material.uniforms");
        values[k] = *u;
    }
    for (int i = 0; i < count; i++) {
        strcpy(values[i].name, names[i]);
        values[i].count = 1;
    }
    memcpy(s->uniforms, values, sizeof values);
    s->uniform_count = count;
    return 0;
}

static int typed_uniforms(const Where *w, VfxParticles3d *p)
{
    static const char *const shield[] = {
        "GridScroll", "GridIntensity", "CellIntensity", "HitX", "HitY", "WaveWidth", "WaveSpeed", "WaveIntensity"
    };
    static const char *const ice[] = {"BreakStart", "EdgeGlow"};
    static const char *const mask[] = {"Turns", "Reveal"};
    if (strcmp(p->shader.shader, "godot_shield") == 0) {
        if (p->sampler_count) return bad_field(w, "material.uniforms");
        return scalar_uniforms(w, &p->shader, shield, sizeof shield / sizeof shield[0]);
    }
    if (strcmp(p->shader.shader, "godot_ice") == 0) {
        if (p->sampler_count != 1 || strcmp(p->samplers[0].name, "IceTex") || !p->samplers[0].path[0])
            return bad_field(w, "material.uniforms.IceTex");
        return scalar_uniforms(w, &p->shader, ice, sizeof ice / sizeof ice[0]);
    }
    if (strcmp(p->shader.shader, "godot_phase_mask") == 0) {
        if (p->sampler_count != 1 || strcmp(p->samplers[0].name, "PhaseMask") || !p->samplers[0].path[0])
            return bad_field(w, "material.uniforms.PhaseMask");
        return scalar_uniforms(w, &p->shader, mask, sizeof mask / sizeof mask[0]);
    }
    return 0;
}

int parse_shader3d(const Where *w, VfxParticles3d *p)
{
    const cJSON *m = cJSON_GetObjectItemCaseSensitive(w->obj, "material");
    const cJSON *sh, *u, *cull;
    const Campo k = {w, m, "material"};
    int cull_value = p->cull, srgb = p->vertex_srgb;
    if (!m || !cJSON_IsObject(m)) return 0;
    sh = cJSON_GetObjectItemCaseSensitive(m, "shader");
    u = cJSON_GetObjectItemCaseSensitive(m, "uniforms");
    cull = cJSON_GetObjectItemCaseSensitive(m, "cull");
    if ((cull && !cJSON_IsNull(cull) && enum_in(&k, "cull", CULLS, &cull_value)) ||
        bool_in(&k, "vertex_srgb", &srgb)) return 1;
    p->cull = (VfxCull)cull_value;
    p->vertex_srgb = (unsigned char)srgb;
    if (!sh || cJSON_IsNull(sh)) return u && !cJSON_IsNull(u) ? bad_nested(w, "material", "uniforms") : 0;
    if (!cJSON_IsString(sh) || !vfx_is_ident(sh->valuestring)) return bad_nested(w, "material", "shader");
    strcpy(p->shader.shader, sh->valuestring);
    if (u && !cJSON_IsNull(u)) {
        if (!cJSON_IsObject(u)) return bad_nested(w, "material", "uniforms");
        if (parse_uniforms3d(w, u, p)) return 1;
    }
    return typed_uniforms(w, p);
}
