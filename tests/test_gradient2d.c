/* Fase 6D: gradiente de um GradientTexture2D na CPU (Image 64x64). Não usa GPU. Os valores esperados são calculados à
 * mão nos comentários: o gradiente é preto -> branco, então o valor de cada pixel é a posição da amostra em 0..255. */
#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "vfx.h"
#include "vfx_material3d.h"

static int ok = 1;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

/* Uniform Mask com o gradiente `uniform` (JSON de um GradientTexture2D); devolve o sampler pelo parser real. */
static int load_sampler(const char *uniform, VfxSampler *out)
{
    char json[600], err[VFX_ERR_LEN];
    VfxEffect e;
    snprintf(json, sizeof json,
             "{\"id\":\"g\",\"duration\":5,\"seed\":1,\"layers\":[{\"type\":\"particles3d\",\"life\":10,"
             "\"material\":{\"shader\":\"godot_scroll\",\"uniforms\":{\"Mask\":%s}}}]}", uniform);
    if (vfx_parse(json, &e, err, sizeof err) != 0) {
        printf("FAIL parse: %s\n", err);
        ok = 0;
        return 0;
    }
    *out = e.layers[0].as.particles3d.samplers[0];
    return 1;
}

/* Preto -> branco, como o padrão do Godot. */
#define PRETO_BRANCO "\"gradient\":[[0,\"#000000ff\"],[1,\"#ffffffff\"]]"

/* Topo preto e base branca (from (1,0), to (1,1), repeat 1): t = v, então a cor depende só da linha. */
static void test_topo_base(void)
{
    VfxSampler s;
    Image img;
    if (!load_sampler("{" PRETO_BRANCO ",\"from\":[1,0],\"to\":[1,1],\"repeat\":1}", &s)) return;
    img = vfx_gradient2d_image(&s);
    check(img.width == 64 && img.height == 64, "imagem de 64x64");
    check(GetImageColor(img, 0, 0).r == 0 && GetImageColor(img, 63, 0).r == 0, "topo: preto em toda a linha 0");
    check(GetImageColor(img, 0, 63).r == 255 && GetImageColor(img, 40, 63).r == 255, "base: branco na linha 63");
    check(GetImageColor(img, 30, 0).a == 255, "alfa das amostras é 255");
    UnloadImage(img);
}

/* Eixo invertido (from (1,1), to padrão (1,0)): t = 1 - v; o topo é branco e a base preta. */
static void test_eixo_invertido(void)
{
    VfxSampler s;
    Image img;
    if (!load_sampler("{" PRETO_BRANCO ",\"from\":[1,1]}", &s)) return;
    img = vfx_gradient2d_image(&s);
    check(GetImageColor(img, 0, 0).r == 255 && GetImageColor(img, 63, 0).r == 255, "invertido: branco no topo");
    check(GetImageColor(img, 0, 63).r == 0 && GetImageColor(img, 63, 63).r == 0, "invertido: preto na base");
    UnloadImage(img);
}

/* Espelho (from (0,0), to (0.5,0), repeat 2): t = 2u. Em x = 40, u = 40.5/64 = 0.6328, t = 1.2656 e o espelho dá
 * 2 - t = 0.7344; a amostra é round(0.7344 * 63) = 46, com valor 255 * 46 / 63 = 186,2 -> 186. Em x = 63, t = 1.9844,
 * espelho 0.0156, amostra 1, valor 4. Com repeat (1) seriam 250 e com clamp (0) seriam 255. */
static void test_espelho(void)
{
    VfxSampler s;
    Image img;
    if (!load_sampler("{" PRETO_BRANCO ",\"from\":[0,0],\"to\":[0.5,0],\"repeat\":2}", &s)) return;
    img = vfx_gradient2d_image(&s);
    check(GetImageColor(img, 40, 0).r == 186, "espelho: x = 40 vale 186");
    check(GetImageColor(img, 63, 0).r == 4, "espelho: x = 63 vale 4");
    UnloadImage(img);
}

int main(void)
{
    test_topo_base();
    test_eixo_invertido();
    test_espelho();
    return ok ? 0 : 1;
}
