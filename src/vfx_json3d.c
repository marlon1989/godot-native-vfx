/* Fase 6B: camadas particles3d e trail3d, e a câmera da raiz. Só o que o palco 3D usa; o resto do JSON é ignorado. */
#include <math.h>
#include <string.h>
#include "vfx_json_int.h"

static const float IDENTIDADE[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};

/* Lista de n números finitos com |v| <= VFX_LIMIT em out; 0 = ok, 1 = não é essa lista. */
static int read_nums(const cJSON *arr, int n, float *out)
{
    if (!cJSON_IsArray(arr) || cJSON_GetArraySize(arr) != n) return 1;
    for (int i = 0; i < n; i++) {
        const cJSON *it = cJSON_GetArrayItem(arr, i);
        if (!cJSON_IsNumber(it) || !(fabs(it->valuedouble) <= VFX_LIMIT)) return 1;
        out[i] = (float)it->valuedouble;
    }
    return 0;
}

/* Caminho em sprites/: sem barra inicial, sem "\" nem "..", e terminado em ".png". */
static int textura_ok(const char *s)
{
    size_t n = strlen(s);
    return s[0] != '/' && !strchr(s, '\\') && !strstr(s, "..") && n > 4 && strcmp(s + n - 4, ".png") == 0;
}

/* Campo de um objeto dentro da camada: "campo layers[i].sub.key ausente ou inválido". */
static int bad_nested(const Where *w, const char *sub, const char *key)
{
    return fail(w->c, w->line, "campo \"layers[%d].%s.%s\" ausente ou inválido", w->layer, sub, key);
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

/* "life" em frames (inteiro de 1 a 1e6); ausente = 0, que quer dizer a duração do efeito. */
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
        if (!cJSON_IsString(tex) || strlen(tex->valuestring) >= VFX_NAME_LEN || !textura_ok(tex->valuestring))
            return bad_nested(w, "material", "texture");
        strcpy(p->texture, tex->valuestring);
    }
    if (blend && !cJSON_IsNull(blend)) {
        if (!cJSON_IsString(blend)) return bad_nested(w, "material", "blend");
        p->blend = strcmp(blend->valuestring, "add") == 0 ? VFX_BLEND_ADD : VFX_BLEND_ALPHA;
    }
    return 0;
}

/* "draw": o size [w, h] só vale com a malha "quad" (ou sem malha); outra malha, draw null ou ausente = [1,1]. */
static int parse_draw(const Where *w, float *size)
{
    const cJSON *d = cJSON_GetObjectItemCaseSensitive(w->obj, "draw");
    const cJSON *mesh, *sz;
    size[0] = size[1] = 1;
    if (!d || cJSON_IsNull(d)) return 0;
    if (!cJSON_IsObject(d)) return bad_field(w, "draw");
    mesh = cJSON_GetObjectItemCaseSensitive(d, "mesh");
    if (mesh && !(cJSON_IsString(mesh) && strcmp(mesh->valuestring, "quad") == 0)) return 0;
    sz = cJSON_GetObjectItemCaseSensitive(d, "size");
    if (!sz) return 0;
    return read_nums(sz, 2, size) ? bad_nested(w, "draw", "size") : 0;
}

static int parse_particles3d(const Where *w, VfxParticles3d *p)
{
    p->texture[0] = '\0';
    p->blend = VFX_BLEND_ALPHA;
    if (parse_transform(w, p->transform) || parse_life(w, &p->life)) return 1;
    if (parse_material(w, p)) return 1;
    return parse_draw(w, p->size);
}

static int parse_trail3d(const Where *w, VfxTrail3d *t)
{
    return parse_transform(w, t->transform) || parse_life(w, &t->life);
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
