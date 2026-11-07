/* Glow (Fase 6H-H2, Godot 4.7.2 Forward+): níveis borrados em alvos RGBA16F (C-H2-01..07, 12). Cada passe é um quad de tela
 * cheia com um shader interno; o upsample soma no acumulador e a soma final escreve na cadeia. */
#include <string.h>
#include "vfx_glow.h"
#include "vfx_shader.h"
#include "rlgl.h" /* depois de raylib.h (via vfx.h) */

#define NLV 7
#define BLUR_SLOT "__vfx_glow_blur"
#define UP_SLOT "__vfx_glow_up"
#define ADD_SLOT "__vfx_glow_add"

/* Alvos do tamanho da cena: lvl (nível i, cena >> (i+1), mínimo 1), tmp (passe horizontal do nível), acc (acumulador). */
static RenderTexture2D lvl[NLV], tmp[NLV], acc;
static int tw, th, ok_targets;
static int force_incomplete; /* só testes: finge alvo float incompleto */
static int glow_degraded; /* glow pedido ficou desligado por alvo incompleto (vfx_glow_warning) */

/* Tamanho do nível i de um lado n: n >> (i+1), no mínimo 1 px (C-H2-01). */
static int lado(int n, int i)
{
    int s = n >> (i + 1);
    return s < 1 ? 1 : s;
}

/* Número de mips do Godot para a cena: floor(log2(maior lado)), no mínimo 1 (C-H2-07). */
static int nmips(int w, int h)
{
    int m = w > h ? w : h, k = 0;
    while (m >>= 1) k++;
    return k < 1 ? 1 : k;
}

static RenderTexture2D alvo(int w, int h)
{
    RenderTexture2D r = LoadRenderTextureEx(w, h, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    SetTextureFilter(r.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(r.texture, TEXTURE_WRAP_CLAMP);
    return r;
}

static void free_one(RenderTexture2D *r)
{
    if (r->id) UnloadRenderTexture(*r);
    r->id = 0;
}

static void free_targets(void)
{
    for (int i = 0; i < NLV; i++) {
        free_one(&lvl[i]);
        free_one(&tmp[i]);
    }
    free_one(&acc);
}

static int complete(void)
{
    if (force_incomplete) return 0;
    for (int i = 0; i < NLV; i++)
        if (!rlFramebufferComplete(lvl[i].id) || !rlFramebufferComplete(tmp[i].id)) return 0;
    return rlFramebufferComplete(acc.id);
}

/* Alvos do tamanho da cena; recriados só se ela mudar. Alvo float incompleto (WebGL2 sem EXT_color_buffer_float): libera o
 * que criou e o glow fica desligado nesse tamanho (uma vez só, LOG_ERROR). */
static int ensure_targets(int w, int h)
{
    if (w == tw && h == th) return ok_targets;
    free_targets();
    tw = w;
    th = h;
    for (int i = 0; i < NLV; i++) {
        lvl[i] = alvo(lado(w, i), lado(h, i));
        tmp[i] = alvo(lado(w, i), lado(h, i));
    }
    acc = alvo(w, h);
    ok_targets = complete();
    if (!ok_targets) {
        TraceLog(LOG_ERROR, "vfx: alvo float do glow incompleto; glow desligado");
        free_targets();
    }
    return ok_targets;
}

/* Shaders internos: guardados uma vez; a compilação é a do primeiro uso (vfx_shader_use). */
static int guarda(const char *nome, const char *fonte)
{
    char err[VFX_ERR_LEN];
    if (!vfx_shader_store(nome, fonte, err, sizeof err)) return 1;
    TraceLog(LOG_WARNING, "%s", err);
    return 0;
}

static int store_shaders(void)
{
    static int done, ok;
    if (done) return ok;
    done = 1;
    ok = guarda(BLUR_SLOT, VFX_GLOW_BLUR_SRC) & guarda(UP_SLOT, VFX_GLOW_UP_SRC) & guarda(ADD_SLOT, VFX_GLOW_ADD_SRC);
    return ok;
}

/* Shader interno compilado, ou NULL (o erro fica em vfx_shader_error). */
static const Shader *usa(const char *nome)
{
    VfxShader v;
    memset(&v, 0, sizeof v);
    strcpy(v.shader, nome);
    return vfx_shader_use(&v, 0);
}

static void set_f(const Shader *s, const char *nome, float v)
{
    int loc = GetShaderLocation(*s, nome);
    if (loc >= 0) SetShaderValue(*s, loc, &v, SHADER_UNIFORM_FLOAT);
}

static void set_v2(const Shader *s, const char *nome, float a, float b)
{
    float v[2] = {a, b};
    int loc = GetShaderLocation(*s, nome);
    if (loc >= 0) SetShaderValue(*s, loc, v, SHADER_UNIFORM_VEC2);
}

/* Quad de tela cheia de src sobre dst (limpo antes), sem mistura: a saída do shader é o valor, alfa incluso. */
static void passe(const Shader *sh, RenderTexture2D src, RenderTexture2D dst)
{
    BeginTextureMode(dst);
    ClearBackground(BLANK);
    rlSetBlendFactors(RL_ONE, RL_ZERO, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
    BeginShaderMode(*sh);
    DrawTexturePro(src.texture, (Rectangle){0, 0, (float)src.texture.width, (float)src.texture.height},
                   (Rectangle){0, 0, (float)dst.texture.width, (float)dst.texture.height}, (Vector2){0, 0}, 0, WHITE);
    EndShaderMode();
    EndBlendMode();
    EndTextureMode();
}

/* Nível i: horizontal de fonte para tmp[i], vertical de tmp[i] para lvl[i] (C-H2-02..04). */
static void borra(int i, RenderTexture2D fonte, float thr, float scale)
{
    const Shader *bl = usa(BLUR_SLOT);
    set_v2(bl, "u_size", (float)lvl[i].texture.width, (float)lvl[i].texture.height);
    set_f(bl, "u_first", i == 0);
    set_f(bl, "u_thr", thr);
    set_f(bl, "u_scale", scale);
    set_f(bl, "u_pass", 0);
    passe(bl, fonte, tmp[i]);
    set_f(bl, "u_pass", 1);
    passe(bl, tmp[i], lvl[i]);
}

/* Níveis 0..top em cadeia: cada um é borrado do anterior (o 0 da cena). */
static void niveis(RenderTexture2D scene, float thr, float scale, int top)
{
    RenderTexture2D fonte = scene;
    for (int i = 0; i <= top; i++) {
        borra(i, fonte, thr, scale);
        fonte = lvl[i];
    }
}

/* Soma w · bicúbico(lv) no acumulador (mistura ONE, ONE; C-H2-05/06). */
static void soma_nivel(const Shader *up, RenderTexture2D lv, float w)
{
    BeginTextureMode(acc);
    rlSetBlendFactors(RL_ONE, RL_ONE, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
    BeginShaderMode(*up);
    set_v2(up, "u_size", (float)acc.texture.width, (float)acc.texture.height);
    set_f(up, "u_w", w);
    DrawTexturePro(lv.texture, (Rectangle){0, 0, (float)lv.texture.width, (float)lv.texture.height},
                   (Rectangle){0, 0, (float)acc.texture.width, (float)acc.texture.height}, (Vector2){0, 0}, 0, WHITE);
    EndShaderMode();
    EndBlendMode();
    EndTextureMode();
}

/* Acumulador zerado e os níveis com peso acima de 0,0001 até maxi (C-H2-07); índices acima de top usam lvl[top]. */
static void acumula(const VfxGlow *g, int maxi, int top)
{
    const Shader *up = usa(UP_SLOT);
    BeginTextureMode(acc);
    ClearBackground(BLANK);
    EndTextureMode();
    for (int i = 0; i <= maxi; i++)
        if (g->levels[i] > 0.0001f) soma_nivel(up, lvl[i < top ? i : top], g->levels[i]);
}

/* Cena + intensity · acumulado, texel a texel, no destino (C-H2-05). */
static void soma_final(RenderTexture2D scene, RenderTexture2D dst, float intensity)
{
    const Shader *add = usa(ADD_SLOT);
    BeginTextureMode(dst);
    ClearBackground(BLANK);
    rlSetBlendFactors(RL_ONE, RL_ZERO, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
    BeginShaderMode(*add);
    SetShaderValueTexture(*add, GetShaderLocation(*add, "texture1"), acc.texture);
    set_f(add, "u_intensity", intensity);
    DrawTexturePro(scene.texture, (Rectangle){0, 0, (float)scene.texture.width, (float)scene.texture.height},
                   (Rectangle){0, 0, (float)dst.texture.width, (float)dst.texture.height}, (Vector2){0, 0}, 0, WHITE);
    EndShaderMode();
    EndBlendMode();
    EndTextureMode();
}

/* Índice do maior nível com peso acima de 0,01 (C-H2-07); -1 = nenhum. */
static int maior_nivel(const VfxGlow *g)
{
    int m = -1;
    for (int i = 0; i < NLV; i++)
        if (g->levels[i] > 0.01f) m = i;
    return m;
}

/* Glow pedido (g não NULL, intensity > 0, com nível) e alvo incompleto: o aviso fica em glow_degraded (vfx_glow_warning). */
int vfx_glow_apply(const VfxGlow *g, RenderTexture2D scene, RenderTexture2D dst)
{
    int w = scene.texture.width, h = scene.texture.height;
    int maxi = g ? maior_nivel(g) : -1, np, top;
    if (!g || g->intensity <= 0 || maxi < 0) {
        glow_degraded = 0;
        return 0;
    }
    if (!store_shaders()) return 0;
    if (!ensure_targets(w, h)) {
        glow_degraded = 1;
        return 0;
    }
    glow_degraded = 0;
    if (!usa(BLUR_SLOT) || !usa(UP_SLOT) || !usa(ADD_SLOT)) return 0;
    np = nmips(w, h);
    top = maxi < np - 1 ? maxi : np - 1;
    niveis(scene, g->threshold, g->scale, top);
    acumula(g, maxi, top);
    soma_final(scene, dst, g->intensity);
    return 1;
}

const char *vfx_glow_warning(void)
{
    return glow_degraded ? "glow sem float completo: glow desligado" : "";
}

void vfx_glow_test_force_incomplete(int on) { force_incomplete = on; }
