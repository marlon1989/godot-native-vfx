#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vfx_shader.h"
#include "rlgl.h"

#if defined(__EMSCRIPTEN__)
static const int on_web = 1;
#else
static const int on_web = 0;
#endif

typedef struct { char name[VFX_NAME_LEN]; int is_color, inactive; float min, max; } Annot;

int vfx_shader_build(int web, const char *src, char *out, int outsz)
{
    const char *head = web ? "#version 300 es\nprecision mediump float;\n" : "#version 330\n";
    return snprintf(out, (size_t)outsz, "%s%s", head, src) >= outsz;
}

int vfx_is_ident(const char *s)
{
    if (!(isalpha((unsigned char)*s) || *s == '_') || strlen(s) >= VFX_NAME_LEN) return 0;
    for (; *s; s++)
        if (!(isalnum((unsigned char)*s) || *s == '_')) return 0;
    return 1;
}

static int annot_line(const char *line, size_t len, Annot *a)
{
    char buf[256], type[16];
    if (len >= sizeof buf) len = sizeof buf - 1;
    memcpy(buf, line, len);
    buf[len] = '\0';
    const char *c = strstr(buf, "//");
    if (!c || sscanf(buf, " uniform %15s %63[A-Za-z0-9_]", type, a->name) != 2) return 0;
    const char *r = strstr(c, "@range"), *k = strstr(c, "@color");
    a->is_color = k != NULL && r == NULL;
    if (r) {
        int fits = strcmp(type, "float") == 0 && sscanf(r, "@range %f %f", &a->min, &a->max) == 2;
        return fits && a->min < a->max && fabsf(a->min) <= VFX_LIMIT && fabsf(a->max) <= VFX_LIMIT ? 1 : -1;
    }
    if (!k) return 0;
    return strcmp(type, "vec3") == 0 ? 1 : -1;
}

static int meta_append(char *out, int outsz, int pos, const Annot *a)
{
    const char *sep = pos > 1 ? "," : "";
    const char *act = a->inactive ? ",\"active\":false" : "";
    int room = outsz - pos;
    if (room <= 0) return outsz;
    if (a->is_color)
        return pos + snprintf(out + pos, (size_t)room, "%s{\"name\":\"%s\",\"type\":\"color\"%s}", sep, a->name, act);
    return pos + snprintf(out + pos, (size_t)room, "%s{\"name\":\"%s\",\"type\":\"float\",\"min\":%g,\"max\":%g%s}",
                          sep, a->name, a->min, a->max, act);
}

static int meta_json(const char *src, const Shader *sh, char *out, int outsz)
{
    int pos = 1, line = 1;
    Annot a;
    out[0] = '[';
    for (const char *p = src; *p; line++) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        int r = annot_line(p, len, &a);
        if (r < 0) {
            snprintf(out, (size_t)outsz, "linha %d: anotação @range/@color inválida", line);
            return 1;
        }
        if (r > 0) {
            a.inactive = sh != NULL && sh->id > 0 && GetShaderLocation(*sh, a.name) < 0;
            pos = meta_append(out, outsz, pos, &a);
        }
        p += nl ? len + 1 : len;
    }
    if (pos + 2 > outsz) {
        snprintf(out, (size_t)outsz, "anotações demais");
        return 1;
    }
    strcpy(out + pos, "]");
    return 0;
}

int vfx_shader_meta_json(const char *src, char *out, int outsz)
{
    return meta_json(src, NULL, out, outsz);
}

#define VFX_INTERNAL_SLOTS 7
typedef struct {
    char name[VFX_NAME_LEN];
    char *src, *vsrc;
    int dirty, loaded;
    Shader sh;
    char cerr[VFX_ERR_LEN];
    unsigned long long used_seq;
} Slot;

static Slot slots[VFX_MAX_LAYERS + VFX_INTERNAL_SLOTS];
static int slot_count, user_slots, internal_slots;
static const VfxEffect *active_effect;
static unsigned long long use_clock;
static char uerr[VFX_ERR_LEN];
static char captured[VFX_ERR_LEN];
static int failed;

static Slot *find_slot(const char *name)
{
    for (int i = 0; i < slot_count; i++)
        if (strcmp(slots[i].name, name) == 0) return &slots[i];
    return NULL;
}

static int internal_name(const char *name) { return name[0] == '_' && name[1] == '_'; }

static const VfxShader *layer_shader_cfg(const VfxLayer *l)
{
    if (l->type == VFX_LAYER_SHADER) return &l->as.shader;
    if (l->type == VFX_LAYER_SCREEN) return &l->as.screen.post;
    if (l->type == VFX_LAYER_PARTICLES3D) return &l->as.particles3d.shader;
    return NULL;
}

static const char *shader_name(const VfxLayer *l)
{
    const VfxShader *s = layer_shader_cfg(l);
    return s ? s->shader : "";
}

static int is_active_shader(const char *name)
{
    for (int i = 0; active_effect && i < active_effect->layer_count; i++)
        if (strcmp(shader_name(&active_effect->layers[i]), name) == 0) return 1;
    return 0;
}

static Slot *evict_victim(void)
{
    Slot *victim = NULL;
    for (int i = 0; i < slot_count; i++) {
        if (internal_name(slots[i].name) || is_active_shader(slots[i].name)) continue;
        if (!victim || slots[i].used_seq < victim->used_seq) victim = &slots[i];
    }
    return victim;
}

static void reset_slot(Slot *s, const char *name)
{
    char saved[VFX_NAME_LEN];
    strcpy(saved, name);
    if (s->loaded) UnloadShader(s->sh);
    free(s->src);
    free(s->vsrc);
    memset(s, 0, sizeof *s);
    strcpy(s->name, saved);
}

void vfx_shader_shutdown(void)
{
    for (int i = 0; i < slot_count; i++) reset_slot(&slots[i], "");
    slot_count = user_slots = internal_slots = 0;
    active_effect = NULL;
    use_clock = 0;
    uerr[0] = '\0';
}

static Slot *slot_for(const char *name)
{
    Slot *s = find_slot(name);
    int internal = internal_name(name);
    int *used = internal ? &internal_slots : &user_slots;
    if (s) return s;
    if (*used < (internal ? VFX_INTERNAL_SLOTS : VFX_MAX_LAYERS)) {
        s = &slots[slot_count++];
        strcpy(s->name, name);
        (*used)++;
        return s;
    }
    if (internal) return NULL;
    s = evict_victim();
    if (s) reset_slot(s, name);
    return s;
}

static int store_meta_error(const char *name, const char *meta, char *err, int errsz)
{
    Slot *s = find_slot(name);
    int internal = internal_name(name);
    int *used = internal ? &internal_slots : &user_slots;
    if (!s && *used < (internal ? VFX_INTERNAL_SLOTS : VFX_MAX_LAYERS)) {
        s = &slots[slot_count++];
        strcpy(s->name, name);
        (*used)++;
    }
    if (s) {
        s->used_seq = ++use_clock;
        snprintf(s->cerr, sizeof s->cerr, "%.60s.fs: %.150s", name, meta);
    } else {
        snprintf(err, (size_t)errsz, "%.60s.fs: %.150s", name, meta);
    }
    return 1;
}

int vfx_shader_store(const char *name, const char *source, char *err, int errsz)
{
    char meta[VFX_META_LEN];
    char *copy = vfx_is_ident(name) && source ? malloc(strlen(source) + 1) : NULL;
    if (!copy) {
        snprintf(err, (size_t)errsz, "shader \"%.60s\": nome inválido, shaders demais ou sem memória", name);
        return 1;
    }
    strcpy(copy, source);
    if (vfx_shader_meta_json(copy, meta, sizeof meta)) {
        free(copy);
        return store_meta_error(name, meta, err, errsz);
    }
    Slot *s = slot_for(name);
    if (!s) {
        free(copy);
        snprintf(err, (size_t)errsz, "shader \"%.60s\": nome inválido, shaders demais ou sem memória", name);
        return 1;
    }
    free(s->src);
    s->src = copy;
    s->dirty = 1;
    s->cerr[0] = '\0';
    s->used_seq = ++use_clock;
    return 0;
}

int vfx_shader_set_vs(const char *name, const char *vsrc)
{
    Slot *s = name ? find_slot(name) : NULL;
    if (!s) return 1;
    if (!vsrc) {
        if (!s->vsrc) return 0;
        free(s->vsrc);
        s->vsrc = NULL;
        s->dirty = 1;
        return 0;
    }
    if (s->vsrc && strcmp(s->vsrc, vsrc) == 0) return 0;
    char *copy = malloc(strlen(vsrc) + 1);
    if (!copy) {
        snprintf(s->cerr, sizeof s->cerr, "%.60s.vs: sem memória", s->name);
        return 1;
    }
    strcpy(copy, vsrc);
    free(s->vsrc);
    s->vsrc = copy;
    s->dirty = 1;
    return 0;
}

int vfx_shader_lacks_uniform(const char *shader, const char *uniform)
{
    const Slot *s = find_slot(shader);
    return s && s->loaded && GetShaderLocation(s->sh, uniform) < 0;
}

const char *vfx_shader_source(const char *name)
{
    Slot *s = find_slot(name);
    if (!s || !s->src) return NULL;
    s->used_seq = ++use_clock;
    return s->src;
}

int vfx_shader_ensure(const char *name, const char *source)
{
    char err[VFX_ERR_LEN];
    if (vfx_shader_source(name)) return 1;
    if (!vfx_shader_store(name, source, err, sizeof err)) return 1;
    TraceLog(LOG_WARNING, "%s", err);
    return 0;
}

void vfx_shader_set_active(const VfxEffect *e) { active_effect = e; }

int vfx_shader_active_missing(const char *name)
{
    const Slot *s = find_slot(name);
    return is_active_shader(name) && (!s || !s->src);
}

const char *vfx_shader_error(const VfxEffect *e)
{
    for (int i = 0; e && i < e->layer_count; i++) {
        const Slot *s = find_slot(shader_name(&e->layers[i]));
        if (s && s->cerr[0]) return s->cerr;
    }
    for (int i = 0; i < slot_count; i++)
        if (internal_name(slots[i].name) && slots[i].cerr[0]) return slots[i].cerr;
    return uerr;
}

void vfx_shader_frame_begin(void) { uerr[0] = '\0'; }

void vfx_shader_clear_errors(void)
{
    uerr[0] = '\0';
    for (int i = 0; i < slot_count; i++)
        if (internal_name(slots[i].name))
            slots[i].cerr[0] = '\0';
}

static void on_log(int level, const char *text, va_list args)
{
    char line[VFX_ERR_LEN];
    size_t n = strlen(captured);
    (void)level;
    vsnprintf(line, sizeof line, text, args);
    if (strstr(line, "Failed to")) failed = 1;
    if (!strstr(line, "error: ")) return;
    for (char *c = line; *c; c++)
        if (*c == '\n') *c = ' ';
    if (n + 1 >= sizeof captured) return;
    size_t room = sizeof captured - n - 1;
    if (n) { captured[n++] = ' '; room--; }
    size_t len = strlen(line);
    if (len > room) len = room;
    memcpy(captured + n, line, len);
    captured[n + len] = '\0';
}

static char *build_code(const char *src)
{
    if (!src) return NULL;
    size_t size = strlen(src) + 64;
    char *code = malloc(size);
    if (code) vfx_shader_build(on_web, src, code, (int)size);
    return code;
}

static int build_pair(Slot *s, char **code, char **vcode)
{
    *code = build_code(s->src);
    *vcode = build_code(s->vsrc);
    if (*code && (!s->vsrc || *vcode)) return 0;
    snprintf(s->cerr, sizeof s->cerr, "%.60s.%s: sem memória ao montar shader", s->name, *code ? "vs" : "fs");
    free(*code);
    free(*vcode);
    return 1;
}

static void compile(Slot *s)
{
    char *code, *vcode;
    if (build_pair(s, &code, &vcode)) return;
    s->dirty = 0;
    captured[0] = '\0';
    failed = 0;
    SetTraceLogCallback(on_log);
    Shader sh = LoadShaderFromMemory(vcode, code);
    SetTraceLogCallback(NULL);
    free(vcode);
    free(code);
    if (failed || sh.id == 0 || sh.id == rlGetShaderIdDefault()) {
        UnloadShader(sh);
        snprintf(s->cerr, sizeof s->cerr, "%s.fs (+%d linhas de cabeçalho): %.150s", s->name, on_web ? 2 : 1,
                 captured[0] ? captured : "falha ao compilar");
        return;
    }
    if (s->loaded) UnloadShader(s->sh);
    s->sh = sh;
    s->loaded = 1;
    s->cerr[0] = '\0';
}

static int check_layer_uniforms(const Slot *s, const VfxShader *l)
{
    for (int i = 0; i < l->uniform_count; i++) {
        const VfxUniform *u = &l->uniforms[i];
        if (GetShaderLocation(s->sh, u->name) >= 0) continue;
        snprintf(uerr, sizeof uerr, "%s.fs: uniform \"%s\" não existe no shader (ou não é usado)", s->name, u->name);
        return 0;
    }
    return 1;
}

void vfx_shader_compile(const char *name)
{
    Slot *s = name && IsWindowReady() ? find_slot(name) : NULL;
    if (s && s->dirty) compile(s);
}

void vfx_shader_prepare(const VfxEffect *e)
{
    uerr[0] = '\0';
    if (!e || !IsWindowReady()) return;
    for (int i = 0; i < e->layer_count; i++) {
        const VfxShader *l = layer_shader_cfg(&e->layers[i]);
        Slot *s = l && l->shader[0] ? find_slot(l->shader) : NULL;
        if (!s) continue;
        if (s->dirty) compile(s);
        if (s->loaded && !uerr[0]) check_layer_uniforms(s, l);
    }
}

int vfx_shader_meta_for(const char *name, char *out, int outsz)
{
    Slot *s = name ? find_slot(name) : NULL;
    if (!s || !s->src) return 1;
    s->used_seq = ++use_clock;
    if (s->dirty && IsWindowReady()) compile(s);
    const Shader *sh = s->loaded && !s->cerr[0] && s->sh.id > 0 ? &s->sh : NULL;
    return meta_json(s->src, sh, out, outsz);
}

static void set_float(const Slot *s, const char *name, float v)
{
    int loc = GetShaderLocation(s->sh, name);
    if (loc >= 0) SetShaderValue(s->sh, loc, &v, SHADER_UNIFORM_FLOAT);
}

static int set_uniforms(const Slot *s, const VfxShader *l, int elapsed)
{
    static const int types[] = {SHADER_UNIFORM_FLOAT, SHADER_UNIFORM_VEC2, SHADER_UNIFORM_VEC3, SHADER_UNIFORM_VEC4};
    set_float(s, "u_time", (float)elapsed / VFX_FPS);
    set_float(s, "u_frame", (float)elapsed);
    for (int i = 0; i < l->uniform_count; i++) {
        const VfxUniform *u = &l->uniforms[i];
        int loc = GetShaderLocation(s->sh, u->name);
        if (loc < 0) {
            snprintf(uerr, sizeof uerr, "%s.fs: uniform \"%s\" não existe no shader (ou não é usado)", s->name, u->name);
            return 0;
        }
        SetShaderValue(s->sh, loc, u->value, types[u->count - 1]);
    }
    return 1;
}

static const Slot *ready(const VfxShader *l, int elapsed)
{
    Slot *s = find_slot(l->shader);
    if (!s) {
        snprintf(uerr, sizeof uerr, "shader \"%.60s\" não carregado", l->shader);
        return NULL;
    }
    s->used_seq = ++use_clock;
    if (s->dirty) compile(s);
    return s->loaded && set_uniforms(s, l, elapsed) ? s : NULL;
}

static void draw_quad(const Slot *s, Texture2D tex, Rectangle src, Rectangle dst)
{
    BeginShaderMode(s->sh);
    DrawTexturePro(tex, src, dst, (Vector2){0, 0}, 0, WHITE);
    EndShaderMode();
}

void vfx_shader_draw(const VfxShader *l, int elapsed, Texture2D quad, Vector2 size)
{
    const Slot *s = ready(l, elapsed);
    if (!quad.id) quad = (Texture2D){.id = rlGetTextureIdDefault(), .width = 1, .height = 1};
    if (s) draw_quad(s, quad, (Rectangle){0, 0, (float)quad.width, (float)quad.height}, (Rectangle){0, 0, size.x, size.y});
}

const Shader *vfx_shader_use(const VfxShader *l, int elapsed)
{
    const Slot *s = ready(l, elapsed);
    return s ? &s->sh : NULL;
}

int vfx_shader_post(const VfxShader *l, int elapsed, Texture2D scene)
{
    const Slot *s = ready(l, elapsed);
    if (!s) return 0;
    draw_quad(s, scene, (Rectangle){0, 0, (float)scene.width, -(float)scene.height},
              (Rectangle){0, 0, (float)scene.width, (float)scene.height});
    return 1;
}
