/* Material 3D (Fase 6D): shader por camada com samplers (texturas e gradientes), malhas .obj e culling. Os samplers
 * ficam em unidades de textura próprias (1, 2, ...): o batch do raylib usa só a 0 para o quad. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx_3d.h"
#include "vfx_material3d.h"
#include "vfx_shader.h"
#include "rlgl.h" /* depois do raylib.h, que define Matrix; rlgl.h só reaproveita o tipo */

#define GRAD_SIDE 64 /* lado da imagem de um gradiente: o padrão do Godot */
#define MODEL_MAX VFX_MAX_LAYERS
/* Material padrão (sem material.shader): textura × colDiffuse × cor do vértice, em HDR (rgb × 8). Slot interno, como o
 * do glow: um shader do usuário com este nome não o substitui. */
#define HDR_SLOT "__vfx_hdr"
static const char *HDR_SRC =
"in vec2 fragTexCoord;\n"
"in vec4 fragColor;\n"
"out vec4 finalColor;\n"
"uniform sampler2D texture0;\n"
"uniform vec4 colDiffuse;\n"
"void main() {\n"
"  vec4 c = texture(texture0, fragTexCoord) * colDiffuse * fragColor;\n"
"  finalColor = vec4(c.rgb * 8.0, c.a);\n"
"}\n";
#define HDR_LIN_SLOT "__vfx_hdr_lin" /* o mesmo material em linear (H1): outro fonte, mesmo papel */
/* Linear (H3, C-H3-04): o tint é u_hdr (cor-base, s2l da cor da camada) × colDiffuse × fragColor (rampa no vértice). Com
 * vertex_srgb (u_vtx), a 2a conversão entra e o tint tem teto VFX_TINT_MAX = 65504, o máximo do half float (C-H3-07:
 * s2l(131,4) = 107 061 > 65504, que o half float não guarda). O albedo já chega em linear: a textura da partícula é RGBA16F
 * em linear (TEX_LINEAR em vfx_3d.c, filtrada em linear como a sRGB do Godot), por isso sem s2l aqui e com sampler highp
 * (o padrão do sampler em GLSL ES é lowp, que não guarda o linear escuro). O alfa nunca converte. */
static const char *HDR_LIN_SRC =
"precision highp float;\n"
"in vec2 fragTexCoord;\n"
"in vec4 fragColor;\n"
"out vec4 finalColor;\n"
"uniform highp sampler2D texture0;\n"
"uniform vec4 colDiffuse;\n"
"uniform float u_vtx;\n"
"uniform vec3 u_hdr;\n"
"const float VFX_TINT_MAX = 65504.0;\n"
"float s2l1(float x) {\n"
"  x = x > 0.0 ? x : 0.0;\n"
"  return x < 0.04045 ? x / 12.92 : pow((x + 0.055) / 1.055, 2.4);\n"
"}\n"
"vec3 s2l(vec3 x) { return vec3(s2l1(x.r), s2l1(x.g), s2l1(x.b)); }\n"
"void main() {\n"
"  vec4 tx = texture(texture0, fragTexCoord);\n"
"  vec3 tint = u_hdr * colDiffuse.rgb * fragColor.rgb;\n"
"  if (u_vtx > 0.5) tint = min(s2l(tint), vec3(VFX_TINT_MAX));\n"
"  finalColor = vec4(tx.rgb * tint, tx.a * colDiffuse.a * fragColor.a);\n"
"}\n";
static int linear_mode; /* 1 = a camada em color_space linear (vfx_mat3d_set_linear) */

/* Cache até vfx_mat3d_free (um efeito novo): a textura de cada gradiente por camada e uniform, e as malhas. */
static Texture2D grad_tex[VFX_MAX_LAYERS][VFX_MAX_UNIFORMS];
static struct { char path[VFX_NAME_LEN]; Model model; } models[MODEL_MAX];
static int model_count;
static Texture2D white;
/* Material padrão do raylib, criado uma vez (LoadMaterialDefault aloca); cada camada copia a struct. */
static Material base;
static int base_ready;

/* Modo de repetição de t (0 = clamp, 1 = repeat, 2 = mirror), como o GradientTexture2D do Godot. */
static float wrap_t(float t, int mode)
{
    float f;
    if (mode == 0) return t < 0 ? 0 : (t > 1 ? 1 : t);
    if (mode == 1) return t - floorf(t);
    f = t - 2.0f * floorf(t / 2.0f);
    return f > 1.0f ? 2.0f - f : f;
}

/* Amostra do gradiente mais próxima de t em [0, 1]. */
static Color gradient_color(const VfxGradient *g, float t)
{
    int i = (int)(t * (VFX_CURVE_SAMPLES - 1) + 0.5f);
    VfxColor c;
    if (i < 0) i = 0;
    if (i > VFX_CURVE_SAMPLES - 1) i = VFX_CURVE_SAMPLES - 1;
    c = g->samples[i];
    return (Color){c.r, c.g, c.b, c.a};
}

/* Pixel (x, y) no centro: u e v em [0, 1], t = projeção de uv em from -> to, com o modo de repetição aplicado. */
Image vfx_gradient2d_image(const VfxSampler *s)
{
    Image img = GenImageColor(GRAD_SIDE, GRAD_SIDE, BLANK);
    Color *px = img.data;
    float dx = s->to[0] - s->from[0], dy = s->to[1] - s->from[1], len2 = dx * dx + dy * dy;
    for (int y = 0; y < GRAD_SIDE; y++) {
        for (int x = 0; x < GRAD_SIDE; x++) {
            float u = (x + 0.5f) / GRAD_SIDE, v = (y + 0.5f) / GRAD_SIDE;
            float t = len2 > 0 ? ((u - s->from[0]) * dx + (v - s->from[1]) * dy) / len2 : 0;
            px[y * GRAD_SIDE + x] = gradient_color(&s->gradient, wrap_t(t, s->repeat));
        }
    }
    return img;
}

Texture2D vfx_mat3d_white(void)
{
    if (white.id == 0) {
        Image img = GenImageColor(1, 1, WHITE);
        white = LoadTextureFromImage(img);
        UnloadImage(img);
    }
    return white;
}

/* Textura de um sampler: a de sprites/ (cache do desenho 3D) ou a do gradiente, gerada na primeira vez. Sem ela, branca. */
static Texture2D sampler_texture(int layer, int i, const VfxSampler *s)
{
    Texture2D t;
    if (s->path[0]) {
        t = vfx_3d_texture(s->path);
    } else {
        Texture2D *g = &grad_tex[layer][i];
        if (g->id == 0) {
            Image img = vfx_gradient2d_image(s);
            *g = LoadTextureFromImage(img);
            SetTextureFilter(*g, TEXTURE_FILTER_BILINEAR); /* 64 px com nearest mostraria degraus */
            SetTextureWrap(*g, TEXTURE_WRAP_CLAMP); /* repeat puxa a outra ponta na borda: anel na boca do Cylinder */
            UnloadImage(img);
        }
        t = *g;
    }
    return t.id ? t : vfx_mat3d_white();
}

/* Liga cada sampler que o shader usa a uma unidade (1, 2, ...): o uniform recebe a unidade e a textura fica nela.
 * Sampler que o shader não declara é pulado. */
static void bind_samplers(const VfxParticles3d *c, int layer, const Shader *sh)
{
    int unit = 1;
    for (int i = 0; i < c->sampler_count; i++) {
        int loc = GetShaderLocation(*sh, c->samplers[i].name);
        if (loc < 0) continue;
        rlActiveTextureSlot(unit);
        rlEnableTexture(sampler_texture(layer, i, &c->samplers[i]).id);
        SetShaderValue(*sh, loc, &unit, SHADER_UNIFORM_INT);
        unit++;
    }
    rlActiveTextureSlot(0);
}

/* Culling do material: back e front pela face; disabled desliga. */
static void set_cull(VfxCull m)
{
    if (m == VFX_CULL_DISABLED) {
        rlDisableBackfaceCulling();
        return;
    }
    rlEnableBackfaceCulling();
    rlSetCullFace(m == VFX_CULL_FRONT ? RL_CULL_FACE_FRONT : RL_CULL_FACE_BACK);
}

/* Shader do material padrão do espaço da camada (srgb: __vfx_hdr; linear: __vfx_hdr_lin), compilado pelo pipeline de
 * shaders; NULL = não compilou. */
static const Shader *hdr_shader(void)
{
    static VfxShader slot[2];
    static int ready[2];
    char err[VFX_ERR_LEN];
    int k = linear_mode ? 1 : 0;
    if (!ready[k]) {
        if (vfx_shader_store(k ? HDR_LIN_SLOT : HDR_SLOT, k ? HDR_LIN_SRC : HDR_SRC, err, sizeof err)) return NULL;
        strcpy(slot[k].shader, k ? HDR_LIN_SLOT : HDR_SLOT);
        ready[k] = 1;
    }
    return vfx_shader_use(&slot[k], 0);
}

/* Modo linear: o vértice do material padrão é sRGB só quando material.vertex_srgb (u_vtx do shader linear). */
static void set_vtx(const Shader *sh, int vtx)
{
    float v = vtx ? 1.0f : 0.0f;
    int loc = GetShaderLocation(*sh, "u_vtx");
    if (loc >= 0) SetShaderValue(*sh, loc, &v, SHADER_UNIFORM_FLOAT);
}

/* s2l (C-H3-01/02) de um canal da cor da camada: o canal é limitado a [0, 8] antes (NaN e negativo caem em 0). */
static float s2l_hdr(float x)
{
    x = x > 0 ? (x > VFX_HDR_SCALE ? VFX_HDR_SCALE : x) : 0;
    return x < 0.04045f ? x / 12.92f : powf((x + 0.055f) / 1.055f, 2.4f);
}

/* u_hdr (C-H3-06), se o shader o declara: srgb = 8 (o ×8 de sempre); linear = a cor-base da camada. O nome é reservado: um
 * uniform do JSON com esse nome é sobrescrito aqui. */
static void set_hdr(const Shader *sh, const VfxParticles3d *c)
{
    float v[3] = {VFX_HDR_SCALE, VFX_HDR_SCALE, VFX_HDR_SCALE};
    int loc = GetShaderLocation(*sh, "u_hdr");
    if (loc < 0) return;
    if (linear_mode) for (int i = 0; i < 3; i++) v[i] = s2l_hdr(c->color[i]);
    SetShaderValue(*sh, loc, v, SHADER_UNIFORM_VEC3);
}

int vfx_mat3d_begin(const VfxParticles3d *c, int layer, int frame, Material *mat)
{
    const Shader *sh;
    int com_shader = c->shader.shader[0] != 0;
    rlDrawRenderBatchActive(); /* o que já está no batch usa os uniforms e samplers de antes */
    if (!base_ready) {
        base = LoadMaterialDefault();
        base_ready = 1;
    }
    *mat = base;
    sh = com_shader ? vfx_shader_use(&c->shader, frame) : hdr_shader();
    if (!sh) return 0;
    mat->shader = *sh;
    bind_samplers(c, layer, sh);
    if (!com_shader && linear_mode) set_vtx(sh, c->vertex_srgb);
    set_hdr(sh, c);
    BeginShaderMode(*sh);
    set_cull(c->cull); /* também no material padrão: o StandardMaterial3D do Godot corta a face de trás */
    return 1;
}

void vfx_mat3d_end(void)
{
    rlDrawRenderBatchActive();
    EndShaderMode();
    rlSetCullFace(RL_CULL_FACE_BACK);
}

void vfx_mat3d_set_linear(int linear) { linear_mode = linear != 0; }

int vfx_mat3d_linear(void) { return linear_mode; }

const Model *vfx_mat3d_model(const char *path)
{
    char file[128];
    int i = 0;
    while (i < model_count && strcmp(models[i].path, path) != 0) i++;
    if (i == model_count) {
        if (model_count == MODEL_MAX) return NULL;
        snprintf(file, sizeof file, "sprites/%s", path);
        strcpy(models[i].path, path);
        models[i].model = LoadModel(file);
        model_count++;
    }
    return models[i].model.meshCount ? &models[i].model : NULL;
}

void vfx_mat3d_free(void)
{
    for (int i = 0; i < VFX_MAX_LAYERS; i++) {
        for (int k = 0; k < VFX_MAX_UNIFORMS; k++) {
            if (grad_tex[i][k].id) UnloadTexture(grad_tex[i][k]);
            grad_tex[i][k] = (Texture2D){0};
        }
    }
    for (int i = 0; i < model_count; i++) UnloadModel(models[i].model);
    model_count = 0;
    if (white.id) UnloadTexture(white);
    white = (Texture2D){0};
}
