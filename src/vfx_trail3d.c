/* Rastro 3D (Fase 6E): os segmentos do emissor em CPU (refeitos do frame 0, como as partículas) e a fita entre eles,
 * desenhada com rlgl. A largura é o meio-eixo × curva(u); com billboard, o meio-eixo gira para a câmera.
 * shortcut (simplificações em relação ao GPUTrail3D.gd): dewiggle não existe, então a textura não se corrige pela curva
 * da largura; clip_overlaps não existe, e a fita pode cruzar a si mesma; snap_to_transform fica sempre ligado (cada
 * segmento é o do emissor no quadro, sem atraso); vertical_texture não existe (u segue a fita, v a atravessa); fixed_fps
 * é 60 fixos (VFX_FPS), não o refresh da tela (75 no caso citado); delay_trails_start fica no ProjectileMove.gd, não no
 * GPUTrail: o importador soma round(delay · 60) ao start dos rastros listados em trails (a rolagem conta desde o start,
 * e o GPUTrail a conta desde o ready, sem o atraso: a fase da rolagem difere do atraso vezes scroll);
 * o billboard não desloca a origem meia largura ao longo do movimento, como _update_billboard_transform faz. */
#include <math.h>
#include <string.h>
#include "vfx_3d.h"
#include "vfx_material3d.h"
#include "vfx_particles.h" /* vfx_curve_index */
#include "vfx_particles3d.h" /* vfx_p3d_origin */
#include "vfx_shader.h"
#include "vfx_trail3d.h"
#include "rlgl.h" /* depois do raylib.h, que define Matrix; rlgl.h só reaproveita o tipo */

/* Vértices da fita para o desenho: static, a pilha do wasm é pequena. */
static VfxTrailVtx strip_buf[6 * (VFX_TRAIL3D_MAX - 1)];

#define TRAIL_LIN_SLOT "__vfx_trail_lin"
/* Os bytes do vértice guardam sRGB ou RGB linear normalizado por canal. Em alvo sRGB a textura vem em gama. */
static const char *TRAIL_LIN_SRC =
"precision highp float;\n"
"in vec2 fragTexCoord;\n"
"in vec4 fragColor;\n"
"out vec4 finalColor;\n"
"uniform highp sampler2D texture0;\n"
"uniform float u_red_alpha;\n"
"uniform vec3 u_hdr;\n"
"uniform float u_hdr_ramp;\n"
"uniform float u_srgb_target;\n"
"float s2l1(float x) {\n"
"  return x < 0.04045 ? x / 12.92 : pow((x + 0.055) / 1.055, 2.4);\n"
"}\n"
"vec3 s2l(vec3 x) { return vec3(s2l1(x.r), s2l1(x.g), s2l1(x.b)); }\n"
"float l2s1(float x) { return x < 0.0031308 ? 12.92 * x : 1.055 * pow(x, 1.0 / 2.4) - 0.055; }\n"
"void main() {\n"
"  vec4 tx = texture(texture0, fragTexCoord);\n"
"  if (u_red_alpha > 0.5) tx = vec4(1.0, 1.0, 1.0, tx.r);\n"
"  vec3 rgb = u_hdr_ramp > 0.5 ? fragColor.rgb * u_hdr : s2l(fragColor.rgb);\n"
"  if (u_srgb_target > 0.5) {\n"
"    rgb *= s2l(tx.rgb);\n"
"    rgb = vec3(l2s1(rgb.r), l2s1(rgb.g), l2s1(rgb.b));\n"
"  } else rgb *= tx.rgb;\n"
"  finalColor = vec4(rgb, tx.a * fragColor.a);\n"
"}\n";

/* Fontes internos persistem entre cargas; consultar o registro evita um ready separado do estado do slot. */
static const Shader *linear_shader(void)
{
    static VfxShader slot = {.shader = TRAIL_LIN_SLOT};
    char err[VFX_ERR_LEN];
    if (!vfx_shader_source(TRAIL_LIN_SLOT) && vfx_shader_store(TRAIL_LIN_SLOT, TRAIL_LIN_SRC, err, sizeof err)) {
        TraceLog(LOG_WARNING, "%s", err);
        return NULL;
    }
    return vfx_shader_use(&slot, 0);
}

static float len3(const float *a) { return sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); }

static void cross3(const float *a, const float *b, float *out)
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

void vfx_trail3d_reset(VfxTrailSim3d *s) { s->count = 0; }

/* Guarda o segmento do quadro `frame`: centro na origem do emissor e meio-eixo na coluna y da base (m[1], m[4], m[7]). */
void vfx_trail3d_step(VfxTrailSim3d *s, const VfxEffect *e, const VfxLayer *l, int frame)
{
    const VfxTrail3d *t = &l->as.trail3d;
    VfxSeg *g;
    int cap = t->length > 1 ? t->length - 1 : 1; /* o GPUTrail desenha N − 1 segmentos */
    if (s->count == cap) {
        memmove(s->seg, s->seg + 1, (size_t)(cap - 1) * sizeof s->seg[0]);
        s->count--;
    }
    g = &s->seg[s->count++];
    vfx_p3d_origin(t->transform, vfx_layer_velocity(e, l), frame, g->c);
    for (int i = 0; i < 3; i++) g->h[i] = t->transform[1 + 3 * i];
}

/* Meio-eixo do segmento i, com a curva w. Sem billboard é o da base. Com billboard, é perpendicular à tangente do
 * movimento (diferença entre os vizinhos) e ao olhar (cross(posição − câmera, tangente)), com o mesmo comprimento.
 * Sem movimento não há tangente, e fica o da base. */
static void half_width(const VfxTrailView *v, int i, float w, float *out)
{
    const VfxSeg *g = v->s->seg;
    int n = v->s->count, a = i > 0 ? i - 1 : 0, b = i < n - 1 ? i + 1 : n - 1;
    float cam[3] = {v->cam.x, v->cam.y, v->cam.z}, tg[3], ray[3], d[3], dl, hl = len3(g[i].h);
    for (int k = 0; k < 3; k++) out[k] = g[i].h[k] * w;
    if (!v->t->billboard) return;
    for (int k = 0; k < 3; k++) {
        tg[k] = g[b].c[k] - g[a].c[k];
        ray[k] = g[i].c[k] - cam[k];
    }
    cross3(ray, tg, d);
    dl = len3(d);
    if (dl <= 0) return;
    for (int k = 0; k < 3; k++) out[k] = d[k] / dl * hl * w;
}

/* Os dois vértices do segmento i (0 = o mais velho): u = idade/(N-1), com 0 no mais novo. A borda esquerda tem v = 0 e a
 * direita, v = 1. A textura usa uv − scroll · t (t em segundos desde o start); a cor é a rampa em u. */
static void point(const VfxTrailView *v, int i, VfxTrailVtx out[2])
{
    const VfxTrail3d *t = v->t;
    const VfxSeg *g = &v->s->seg[i];
    int n = v->s->count, k;
    float u = (float)(n - 1 - i) / (float)(t->length - 1), w = 1, half[3], secs = v->elapsed / (float)VFX_FPS;
    VfxColor c = {255, 255, 255, 255};
    k = vfx_curve_index(u);
    if (t->curve.has_curve) w = t->curve.curve[k];
    if (t->color_ramp.has_gradient) c = t->color_ramp.samples[k];
    half_width(v, i, w, half);
    for (int s = 0; s < 2; s++) {
        float sg = s == 0 ? 1.0f : -1.0f;
        out[s].p = (Vector3){g->c[0] + sg * half[0], g->c[1] + sg * half[1], g->c[2] + sg * half[2]};
        out[s].uv[0] = u - t->scroll[0] * secs;
        out[s].uv[1] = (float)s - t->scroll[1] * secs;
        out[s].rgba[0] = c.r;
        out[s].rgba[1] = c.g;
        out[s].rgba[2] = c.b;
        out[s].rgba[3] = c.a;
    }
}

int vfx_trail3d_strip(const VfxTrailView *v, VfxTrailVtx *out)
{
    VfxTrailVtx prev[2], cur[2];
    int n = v->s->count, m = 0;
    if (n < 2) return 0;
    point(v, 0, prev);
    for (int i = 1; i < n; i++) {
        point(v, i, cur);
        out[m++] = prev[0];
        out[m++] = prev[1];
        out[m++] = cur[0];
        out[m++] = prev[1];
        out[m++] = cur[1];
        out[m++] = cur[0];
        prev[0] = cur[0];
        prev[1] = cur[1];
    }
    return m;
}

static void emit(const VfxTrailVtx *q)
{
    rlTexCoord2f(q->uv[0], q->uv[1]);
    rlColor4ub(q->rgba[0], q->rgba[1], q->rgba[2], q->rgba[3]);
    rlVertex3f(q->p.x, q->p.y, q->p.z);
}

/* O flush ainda no shader da fita envia texture0 e os triangulos antes de restaurar o estado do rlgl. */
static void draw_strip(Texture2D tex, int m, const Shader *sh, const VfxTrail3d *t)
{
    BeginBlendMode(BLEND_ALPHA);
    if (sh) {
        float srgb_target = vfx_mat3d_linear() ? 0.0f : 1.0f;
        /* A textura sRGB com use_red_as_alpha já traz o vermelho no alfa. */
        float red_alpha = vfx_mat3d_linear() && t->texture[0] && t->use_red_as_alpha ? 1.0f : 0.0f;
        float hdr_ramp = t->is_hdr ? 1.0f : 0.0f;
        const float *scale = t->is_hdr ? t->hdr_scale : (const float[3]){1, 1, 1};
        BeginShaderMode(*sh);
        SetShaderValue(*sh, GetShaderLocation(*sh, "u_red_alpha"), &red_alpha, SHADER_UNIFORM_FLOAT);
        SetShaderValue(*sh, GetShaderLocation(*sh, "u_hdr"), scale, SHADER_UNIFORM_VEC3);
        SetShaderValue(*sh, GetShaderLocation(*sh, "u_hdr_ramp"), &hdr_ramp, SHADER_UNIFORM_FLOAT);
        SetShaderValue(*sh, GetShaderLocation(*sh, "u_srgb_target"), &srgb_target, SHADER_UNIFORM_FLOAT);
    }
    rlDisableBackfaceCulling();
    rlSetTexture(tex.id);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < m; i++) emit(&strip_buf[i]);
    rlEnd();
    rlDrawRenderBatchActive();
    rlSetTexture(0);
    rlEnableBackfaceCulling();
    if (sh) EndShaderMode();
    EndBlendMode();
}

/* Sem culling (a fita aparece dos dois lados) e sem escrita de profundidade, que o chamador ja desligou. A textura que
 * nao carregou nao desenha, como o flipbook. Em sRGB só a rampa float precisa do shader. */
void vfx_trail3d_draw(const VfxTrail3d *t, const VfxTrailSim3d *s, Camera3D cam, int elapsed)
{
    VfxTrailView v = {t, s, cam.position, elapsed};
    Texture2D tex;
    const Shader *sh = NULL;
    int m = vfx_trail3d_strip(&v, strip_buf);
    if (m == 0) return;
    tex = t->texture[0] ? vfx_3d_trail_texture(t->texture, t->use_red_as_alpha) : vfx_mat3d_white();
    if (tex.id == 0) return;
    /* Envia o batch anterior antes de configurar o shader e o uniform desta camada. */
    rlDrawRenderBatchActive();
    if (vfx_mat3d_linear() || t->is_hdr) {
        sh = linear_shader();
        if (!sh) return;
    }
    draw_strip(tex, m, sh, t);
}
