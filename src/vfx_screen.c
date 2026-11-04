/* Camada screen: shake do palco inteiro (deslocamento sem estado) e cadeia de shaders de pós-processamento. */
#include <math.h>
#include <string.h>
#include "vfx_layer.h"
#include "vfx_particles.h"
#include "vfx_screen.h"
#include "vfx_shader.h"
#include "rlgl.h" /* depois de raylib.h (via vfx.h) */

static RenderTexture2D pp[2]; /* alvos alternados da cadeia, do tamanho da cena */
static int pp_w, pp_h, pp_linear;

float vfx_screen_amplitude(const VfxScreen *s, int elapsed)
{
    if (elapsed < 0) return 0;
    return s->amplitude * powf(1.0f - s->decay, (float)elapsed);
}

/* Estado do xorshift no quadro: seed do efeito, camada e quadro (nunca 0). */
static unsigned int shake_state(unsigned int effect_seed, int layer, int elapsed)
{
    unsigned int st = vfx_layer_seed(effect_seed, layer) ^ ((unsigned int)elapsed * 0x85EBCA6Bu);
    return st ? st : 1u;
}

/* Número em [-1, 1) a partir de um sorteio de 32 bits. */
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

/* shortcut: os alvos da cadeia ficam alocados até o fim do processo (sem vfx_shutdown). */
static void load_pingpong(int w, int h, int linear)
{
    for (int i = 0; i < 2; i++)
        pp[i] = linear ? LoadRenderTextureEx(w, h, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16) : LoadRenderTexture(w, h);
}

/* Alvos do tamanho da cena; recriados se ela mudar de tamanho ou de formato (H1: float em linear). Sem float completo
 * (WebGL2 sem EXT_color_buffer_float), a cadeia linear cai para 8 bits: o degrau escuro some, mas nada fica sem desenho. */
static void ensure_pingpong(int w, int h, int linear)
{
    if (pp_w == w && pp_h == h && pp_linear == linear) return;
    for (int i = 0; i < 2; i++)
        if (pp[i].id) UnloadRenderTexture(pp[i]);
    load_pingpong(w, h, linear);
    if (linear && !(rlFramebufferComplete(pp[0].id) && rlFramebufferComplete(pp[1].id))) {
        TraceLog(LOG_ERROR, "vfx: alvo float da cadeia linear incompleto; cai para 8 bits");
        for (int i = 0; i < 2; i++) UnloadRenderTexture(pp[i]);
        load_pingpong(w, h, 0);
    }
    pp_w = w;
    pp_h = h;
    pp_linear = linear;
}

/* Cópia de render texture sem mistura: a fonte substitui o destino, cor e alfa. BLEND_ALPHA multiplicaria o RGB
 * pelo alfa e elevaria o alfa ao quadrado a cada cópia. */
static void begin_copy(void)
{
    rlSetBlendFactors(RL_ONE, RL_ZERO, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
}

static void end_copy(void) { EndBlendMode(); }

/* Copia src (de cabeça para baixo) para o alvo atual, deslocada por off. A fonte tem altura negativa para voltar ao normal. */
static void copy_rt(RenderTexture2D src, Vector2 off)
{
    begin_copy();
    DrawTextureRec(src.texture, (Rectangle){0, 0, (float)src.texture.width, -(float)src.texture.height}, off, WHITE);
    end_copy();
}

/* Um passo da cadeia: src pelo shader para dst (limpo antes). 1 = o shader desenhou; 0 = src segue como está. */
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

/* Passa src pelos shaders das camadas screen ativas, na ordem; devolve a render texture com o resultado.
 * k aponta para o proximo alvo livre de pp, para encadear com um passe anterior (ex.: glow). */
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

/* Soma dos shakes das camadas screen no quadro, arredondada para pixel inteiro. */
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

/* Encode linear -> sRGB (H1, C-H1-02): clamp em [0, 1] com guarda de NaN (NaN vira 0, +Inf vira 1), alfa intacto. Num
 * efeito srgb não roda: compose faz a cópia pura de sempre. */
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

/* Shader do encode, compilado na primeira vez; NULL = não compilou (o erro vai para o log). */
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

/* Copia src para out (limpo antes), deslocado por off. Em linear, a cópia passa pelo encode para sRGB. */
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

static const char *GLOW_SRC =
"precision highp float;\n"
"in vec2 fragTexCoord;\n"
"in vec4 fragColor;\n"
"out vec4 finalColor;\n"
"uniform sampler2D texture0;\n"
"uniform float u_threshold; // @range 0 10\n"
"uniform float u_scale; // @range 0 10\n"
"uniform float u_intensity; // @range 0 1\n"
"uniform float u_levels; // @range 0 10\n"
"void main() {\n"
"  vec2 uv = fragTexCoord;\n"
"  vec2 t = 1.0 / vec2(textureSize(texture0, 0));\n"
"  vec4 smp = texture(texture0, uv);\n"
"  vec3 scene = vec3(smp.r > 0.0 ? smp.r : 0.0, smp.g > 0.0 ? smp.g : 0.0, smp.b > 0.0 ? smp.b : 0.0);\n"
"  float a = smp.a;\n"
"  vec3 glow = vec3(0.0);\n"
"  float ws = 0.0;\n"
"  for (int x = -2; x <= 2; x++) {\n"
"    for (int y = -2; y <= 2; y++) {\n"
"      vec3 c = texture(texture0, uv + vec2(float(x), float(y)) * t).rgb;\n"
"      c = vec3(c.r > 0.0 ? c.r : 0.0, c.g > 0.0 ? c.g : 0.0, c.b > 0.0 ? c.b : 0.0);\n"
"      float l = max(max(c.r, c.g), c.b);\n"
"      float diff = l - u_threshold;\n"
"      float contrib = (diff > 0.0) ? diff * u_scale : 0.0;\n"
"      float w = 1.0 / (1.0 + float(x*x + y*y));\n"
"      glow += c * contrib * w;\n"
"      ws += w;\n"
"    }\n"
"  }\n"
"  glow = (ws > 1e-4) ? (glow / ws) * (u_intensity * u_levels) : vec3(0.0);\n"
"  vec3 outc = clamp(scene + glow, 0.0, 1.0);\n"
"  finalColor = vec4(outc, a);\n"
"}\n";

#define GLOW_SLOT "__vfx_glow" /* fora do espaço dos nomes dos shaders do usuário: um glow.fs dele não o substitui */

static void ensure_glow_shader(void)
{
    static int done;
    if (done) return;
    done = 1;
    char err[VFX_ERR_LEN];
    if (vfx_shader_store(GLOW_SLOT, GLOW_SRC, err, sizeof err)) TraceLog(LOG_WARNING, "%s", err);
}

/* Os parâmetros do glow como o VfxShader do passe; u_levels é a soma das forças dos dois níveis (levels 6 e 7). */
static void glow_shader(const VfxGlow *g, VfxShader *gs)
{
    static const char *const names[4] = {"u_threshold", "u_scale", "u_intensity", "u_levels"};
    const float value[4] = {g->threshold, g->scale, g->intensity, g->levels[0] + g->levels[1]};
    memset(gs, 0, sizeof *gs);
    strcpy(gs->shader, GLOW_SLOT);
    gs->uniform_count = 4;
    for (int i = 0; i < 4; i++) {
        strcpy(gs->uniforms[i].name, names[i]);
        gs->uniforms[i].value[0] = value[i];
        gs->uniforms[i].count = 1;
    }
}

void vfx_screen_draw(const VfxEffect *e, int frame, RenderTexture2D scene, RenderTexture2D out)
{
    int linear = e && e->linear;
    ensure_pingpong(scene.texture.width, scene.texture.height, linear);
    int k = 0;
    RenderTexture2D src = scene;
    if (e && e->has_glow) {
        VfxShader gs;
        ensure_glow_shader();
        glow_shader(&e->glow, &gs);
        if (post_pass(src, pp[k], &gs, 0)) {
            src = pp[k];
            k ^= 1;
        }
    }
    src = chain(e, frame, src, &k);
    compose(src, out, total_shake(e, frame), linear);
}

void vfx_present(RenderTexture2D fx)
{
    copy_rt(fx, (Vector2){0, 0});
}
