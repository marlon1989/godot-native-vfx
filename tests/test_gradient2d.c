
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

#define PRETO_BRANCO "\"gradient\":[[0,\"#000000ff\"],[1,\"#ffffffff\"]]"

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
