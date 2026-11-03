/* Camada screen: shake do palco inteiro (deslocamento sem estado) e cadeia de shaders de pós-processamento. */
#include <math.h>
#include "vfx_particles.h"
#include "vfx_screen.h"
#include "vfx_shader.h"
#include "rlgl.h" /* depois de raylib.h (via vfx.h) */

static RenderTexture2D pp[2]; /* alvos alternados da cadeia, do tamanho da cena */
static int pp_w, pp_h;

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
/* Alvos do tamanho da cena; recriados se ela mudar de tamanho. */
static void ensure_pingpong(int w, int h)
{
    if (pp_w == w && pp_h == h) return;
    for (int i = 0; i < 2; i++) {
        if (pp[i].id) UnloadRenderTexture(pp[i]);
        pp[i] = LoadRenderTexture(w, h);
    }
    pp_w = w;
    pp_h = h;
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

/* Passa a cena pelos shaders das camadas screen ativas, na ordem; devolve a render texture com o resultado. */
static RenderTexture2D chain(const VfxEffect *e, int frame, RenderTexture2D scene)
{
    RenderTexture2D src = scene;
    int k = 0;
    for (int i = 0; e && i < e->layer_count; i++) {
        const VfxLayer *l = &e->layers[i];
        int elapsed = frame - l->start;
        if (l->type != VFX_LAYER_SCREEN || elapsed < 0 || !l->as.screen.post.shader[0]) continue;
        if (post_pass(src, pp[k], &l->as.screen.post, elapsed)) {
            src = pp[k];
            k ^= 1;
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
        if (l->type != VFX_LAYER_SCREEN) continue;
        Vector2 d = vfx_screen_shake(&l->as.screen, e->seed, i, frame - l->start);
        sum.x += d.x;
        sum.y += d.y;
    }
    return (Vector2){roundf(sum.x), roundf(sum.y)};
}

/* Copia src para out (limpo antes), deslocado por off. */
static void compose(RenderTexture2D src, RenderTexture2D out, Vector2 off)
{
    BeginTextureMode(out);
    ClearBackground(BLANK);
    copy_rt(src, off);
    EndTextureMode();
}

void vfx_screen_draw(const VfxEffect *e, int frame, RenderTexture2D scene, RenderTexture2D out)
{
    ensure_pingpong(scene.texture.width, scene.texture.height);
    compose(chain(e, frame, scene), out, total_shake(e, frame));
}

void vfx_present(RenderTexture2D fx)
{
    copy_rt(fx, (Vector2){0, 0});
}
