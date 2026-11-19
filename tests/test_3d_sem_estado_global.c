#include "harness.h"
#include "vfx_tex3d.h"
#include "vfx_trail3d.h"

static const Camera3D cam = {{0, 0, 5}, {0, 0, 0}, {0, 1, 0}, 4, CAMERA_ORTHOGRAPHIC};

static Color pixel_central(Texture2D textura)
{
    Image img = LoadImageFromTexture(textura);
    if (!img.data) return BLANK;
    Color cor = GetImageColor(img, img.width / 2, img.height / 2);
    UnloadImage(img);
    return cor;
}

static int desenhar_efeito_linear(RenderTexture2D alvo)
{
    const char *json = "{\"id\":\"cinza\",\"duration\":10,\"seed\":1,\"color_space\":\"linear\","
                       "\"camera\":{\"position\":[0,0,5],\"target\":[0,0,0],\"fov\":50},"
                       "\"layers\":[{\"type\":\"particles3d\",\"amount\":1,\"life\":10,\"color\":[0.5,0.5,0.5,1],"
                       "\"material\":{\"vertex_srgb\":false}}]}";
    if (vfx_load_json(json)) {
        printf("FAIL T-3D-01 carga do efeito linear: %s\n", vfx_last_error());
        return 0;
    }
    vfx_seek(0);
    BeginTextureMode(alvo);
    ClearBackground(BLACK);
    vfx_draw((Texture2D){0}, alvo.texture.width, alvo.texture.height);
    EndTextureMode();
    return same_rgb(pixel_central(alvo.texture), (Color){55, 55, 55, 255}, "T-3D-01 efeito linear");
}

static Color desenhar_fita(RenderTexture2D alvo, const VfxTrailView *v, int linear)
{
    BeginTextureMode(alvo);
    ClearBackground(BLACK);
    BeginMode3D(cam);
    vfx_trail3d_draw(v, linear);
    EndMode3D();
    EndTextureMode();
    return pixel_central(alvo.texture);
}

static int testar_fita(void)
{
    VfxTrail3d t = {.length = 3};
    VfxTrailSim3d sim = {.seg = {{{-1, 0, 0}, {0, 1, 0}}, {{1, 0, 0}, {0, 1, 0}}}, .count = 2};
    VfxTrailView v = {&t, &sim, cam.position, 1};
    RenderTexture2D srgb = LoadRenderTexture(64, 64), linear = LoadRenderTexture(64, 64);
    t.color_ramp.has_gradient = 1;
    for (int i = 0; i < VFX_CURVE_SAMPLES; i++) t.color_ramp.samples[i] = (VfxColor){128, 128, 128, 255};
    int ok = desenhar_efeito_linear(linear);
    ok &= same_rgb(desenhar_fita(srgb, &v, 0), (Color){128, 128, 128, 255}, "T-3D-01 fita sRGB");
    ok &= same_rgb(desenhar_fita(linear, &v, 1), (Color){55, 55, 55, 255}, "T-3D-01 fita linear");
    UnloadRenderTexture(srgb);
    UnloadRenderTexture(linear);
    return ok;
}

static int testar_variantes(void)
{
    const char *nome = "testes/hdr_cinza.png";
    Texture2D srgb = vfx_3d_trail_texture(nome, 1, 0);
    Texture2D linear = vfx_3d_trail_texture(nome, 1, 1);
    if (srgb.id && linear.id && srgb.id != linear.id &&
        srgb.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 && linear.format == PIXELFORMAT_UNCOMPRESSED_R16G16B16A16)
        return 1;
    printf("FAIL T-3D-02 variantes sRGB e linear: ids %u/%u, formatos %d/%d\n",
           srgb.id, linear.id, srgb.format, linear.format);
    return 0;
}

static int testar_branca(void)
{
    Texture2D branca = vfx_3d_white();
    if (!branca.id) {
        puts("FAIL T-3D-02 textura branca inicial");
        return 0;
    }
    /* Marca a textura antiga para detectar seu reuso mesmo se o driver reciclar o ID. */
    UpdateTexture(branca, &BLACK);
    vfx_3d_free_textures();
    branca = vfx_3d_white();
    if (!branca.id || branca.width != 1 || branca.height != 1) {
        puts("FAIL T-3D-02 textura branca recriada");
        return 0;
    }
    return same_rgb(pixel_central(branca), WHITE, "T-3D-02 texel branco recriado");
}

int main(void)
{
    if (!gpu_open("test_3d_sem_estado_global")) return SKIP_CODE;
    int ok = testar_fita();
    ok &= testar_variantes();
    ok &= testar_branca();
    vfx_3d_free_textures();
    CloseWindow();
    return ok ? 0 : 1;
}
