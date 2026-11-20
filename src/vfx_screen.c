#include <math.h>
#include <string.h>
#include "vfx_glow.h"
#include "vfx_layer.h"
#include "vfx_particles.h"
#include "vfx_screen.h"
#include "vfx_shader.h"
#include "rlgl.h"

static RenderTexture2D pp[2];
static int pp_w, pp_h, pp_linear;
static int pp_degraded;
static int force_incomplete;

float vfx_screen_amplitude(const VfxScreen *s, int elapsed)
{
    if (elapsed < 0) return 0;
    return s->amplitude * powf(1.0f - s->decay, (float)elapsed);
}

static unsigned int shake_state(unsigned int effect_seed, int layer, int elapsed)
{
    unsigned int st = vfx_layer_seed(effect_seed, layer) ^ ((unsigned int)elapsed * 0x85EBCA6Bu);
    return st ? st : 1u;
}

static float unit(unsigned int r)
{
    return (float)(r >> 8) / 16777216.0f * 2.0f - 1.0f;
}

Vector2 vfx_screen_shake(const VfxScreen *s, unsigned int effect_seed, int layer, int elapsed)
{
    float amp = vfx_screen_amplitude(s, elapsed);
    unsigned int st = shake_state(effect_seed, layer, elapsed);
    float ux = unit(vfx_rng_next(&st));
    float uy = unit(vfx_rng_next(&st));
    return (Vector2){amp * ux, amp * uy};
}

static void load_pingpong(int w, int h, int linear)
{
    for (int i = 0; i < 2; i++)
        pp[i] = linear ? LoadRenderTextureEx(w, h, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16) : LoadRenderTexture(w, h);
}

static int pp_complete(void)
{
    return !force_incomplete && rlFramebufferComplete(pp[0].id) && rlFramebufferComplete(pp[1].id);
}

static void ensure_pingpong(int w, int h, int linear)
{
    if (pp_w == w && pp_h == h && pp_linear == linear) return;
    for (int i = 0; i < 2; i++)
        if (pp[i].id) UnloadRenderTexture(pp[i]);
    load_pingpong(w, h, linear);
    pp_degraded = linear && !pp_complete();
    if (pp_degraded) {
        TraceLog(LOG_ERROR, "vfx: alvo float da cadeia linear incompleto; cai para 8 bits");
        for (int i = 0; i < 2; i++) UnloadRenderTexture(pp[i]);
        load_pingpong(w, h, 0);
    }
    pp_w = w;
    pp_h = h;
    pp_linear = linear;
}

static void begin_copy(void)
{
    rlSetBlendFactors(RL_ONE, RL_ZERO, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
}

static void end_copy(void) { EndBlendMode(); }

static void copy_rt(RenderTexture2D src, Vector2 off)
{
    begin_copy();
    DrawTextureRec(src.texture, (Rectangle){0, 0, (float)src.texture.width, -(float)src.texture.height}, off, WHITE);
    end_copy();
}

static int post_pass(RenderTexture2D src, RenderTexture2D dst, const VfxShader *sh, int elapsed)
{
    BeginTextureMode(dst);
    ClearBackground(BLANK);
    begin_copy();
    int drawn = vfx_shader_post(sh, elapsed, src.texture);
    end_copy();
    EndTextureMode();
    return drawn;
}

static RenderTexture2D chain(const VfxEffect *e, int frame, RenderTexture2D src, int *k)
{
    for (int i = 0; e && i < e->layer_count; i++) {
        const VfxLayer *l = &e->layers[i];
        int elapsed = frame - l->start;
        if (l->type != VFX_LAYER_SCREEN || !vfx_layer_live(l, frame) || !l->as.screen.post.shader[0]) continue;
        if (post_pass(src, pp[*k], &l->as.screen.post, elapsed)) {
            src = pp[*k];
            *k ^= 1;
        }
    }
    return src;
}

static Vector2 total_shake(const VfxEffect *e, int frame)
{
    Vector2 sum = {0, 0};
    for (int i = 0; e && i < e->layer_count; i++) {
        const VfxLayer *l = &e->layers[i];
        if (l->type != VFX_LAYER_SCREEN || !vfx_layer_live(l, frame)) continue;
        Vector2 d = vfx_screen_shake(&l->as.screen, e->seed, i, frame - l->start);
        sum.x += d.x;
        sum.y += d.y;
    }
    return (Vector2){roundf(sum.x), roundf(sum.y)};
}

#define ENCODE_SLOT "__vfx_encode"
static const char *ENCODE_SRC =
"precision highp float;\n"
"in vec2 fragTexCoord;\n"
"in vec4 fragColor;\n"
"out vec4 finalColor;\n"
"uniform sampler2D texture0;\n"
"uniform vec4 colDiffuse;\n"
"float l2s1(float x) {\n"
"  x = x > 0.0 ? min(x, 1.0) : 0.0;\n"
"  return x < 0.0031308 ? 12.92 * x : 1.055 * pow(x, 1.0 / 2.4) - 0.055;\n"
"}\n"
"void main() {\n"
"  vec4 c = texture(texture0, fragTexCoord) * colDiffuse * fragColor;\n"
"  finalColor = vec4(l2s1(c.r), l2s1(c.g), l2s1(c.b), c.a);\n"
"}\n";

static const Shader *encode_shader(void)
{
    static VfxShader slot;
    static int ready;
    char err[VFX_ERR_LEN];
    if (!ready) {
        if (vfx_shader_store(ENCODE_SLOT, ENCODE_SRC, err, sizeof err)) {
            TraceLog(LOG_WARNING, "%s", err);
            return NULL;
        }
        strcpy(slot.shader, ENCODE_SLOT);
        ready = 1;
    }
    return vfx_shader_use(&slot, 0);
}

static void compose(RenderTexture2D src, RenderTexture2D out, Vector2 off, int linear)
{
    const Shader *sh = linear ? encode_shader() : NULL;
    BeginTextureMode(out);
    ClearBackground(BLANK);
    if (sh) BeginShaderMode(*sh);
    copy_rt(src, off);
    if (sh) EndShaderMode();
    EndTextureMode();
}

void vfx_screen_draw(const VfxEffect *e, int frame, RenderTexture2D scene, RenderTexture2D out)
{
    int linear = e && e->linear;
    ensure_pingpong(scene.texture.width, scene.texture.height, linear);
    int k = 0;
    RenderTexture2D src = scene;
    if (vfx_glow_apply(e && e->has_glow ? &e->glow : NULL, scene, pp[k])) {
        src = pp[k];
        k ^= 1;
    }
    src = chain(e, frame, src, &k);
    compose(src, out, total_shake(e, frame), linear);
}

void vfx_present(RenderTexture2D fx)
{
    copy_rt(fx, (Vector2){0, 0});
}

const char *vfx_screen_warning(void)
{
    return pp_degraded ? "cadeia linear sem float completo: desenha em 8 bits" : "";
}

void vfx_screen_test_force_incomplete(int on) { force_incomplete = on; }
