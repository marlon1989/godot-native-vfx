/* Fase 6B: billboard de particles3d com a câmera padrão do efeito, quadros de início e fim, e textura reduzida.
 * Precisa de GPU: sem ela o teste sai com SKIP. A projeção vem do raylib (GetWorldToScreenEx), não de vfx.c. */
#include <stdio.h>
#include <string.h>
#include "harness.h"
#include "vfx_3d.h"

/* Quadro 0 do efeito, sem câmera nossa: a câmera padrão escrita à mão (position 0,2,6; target 0,-0.5,0; fov 50). */
static Vector2 projetar(Vector3 p)
{
    Camera3D cam = {{0, 2, 6}, {0, -0.5f, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
    return GetWorldToScreenEx(p, cam, WIDTH, HEIGHT);
}

/* Cor do pixel (x, y) (origem no canto de cima) do quadro atual, desenhado sobre fundo preto. */
static Color quadro_em(int x, int y)
{
    RenderTexture2D rt = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(rt);
    ClearBackground(BLACK);
    vfx_draw(rt.texture, WIDTH, HEIGHT);
    EndTextureMode();
    Image img = LoadImageFromTexture(rt.texture);
    Color c = GetImageColor(img, x, HEIGHT - 1 - y); /* a imagem de uma render texture vem de cabeça para baixo */
    UnloadImage(img);
    UnloadRenderTexture(rt);
    return c;
}

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

/* Efeito de duração 40 com uma camada: `camada` é o texto JSON da camada. */
static int load_layer(const char *camada)
{
    char json[400];
    snprintf(json, sizeof json, "{\"id\":\"t\",\"duration\":40,\"seed\":1,\"layers\":[%s]}", camada);
    return vfx_load_json(json) == 0;
}

static const char *ORIGEM = "{\"type\":\"particles3d\",\"life\":40,\"material\":{\"blend\":\"add\"}}";
static const char *ALTO =
    "{\"type\":\"particles3d\",\"life\":40,\"transform\":[1,0,0,0,1,0,0,0,1,0,1,0],\"material\":{\"blend\":\"add\"}}";
static const char *TEMPO = "{\"type\":\"particles3d\",\"start\":10,\"life\":20,\"material\":{\"blend\":\"add\"}}";
static const char *SEM_VIDA = "{\"type\":\"particles3d\",\"material\":{\"blend\":\"add\"}}";

/* Sem textura, identidade e blend add: branco no ponto onde (0,0,0) é projetado. */
static int test_origem(void)
{
    Vector2 o = projetar((Vector3){0, 0, 0});
    int ok = ck(load_layer(ORIGEM), "carregar particles3d da origem");
    vfx_seek(0);
    return ok & same_rgb(quadro_em((int)o.x, (int)o.y), WHITE, "origem: branco no centro do billboard");
}

/* Origem y = +1 aparece acima da origem: o billboard sai do ponto de (0,0,0). */
static int test_altura(void)
{
    Vector2 acima = projetar((Vector3){0, 1, 0}), centro = projetar((Vector3){0, 0, 0});
    int ok = ck(load_layer(ALTO), "carregar particles3d em y = 1");
    vfx_seek(0);
    ok &= same_rgb(quadro_em((int)acima.x, (int)acima.y), WHITE, "y = 1: branco acima");
    return ok & same_rgb(quadro_em((int)centro.x, (int)centro.y), BLACK, "y = 1: nada no ponto de (0,0,0)");
}

/* Visível de start (10) até start + life (30), exclusive; life ausente vale a duração do efeito (40). */
static int test_tempo(void)
{
    Vector2 o = projetar((Vector3){0, 0, 0});
    int x = (int)o.x, y = (int)o.y;
    int ok = ck(load_layer(TEMPO), "carregar particles3d com start 10 e life 20");
    vfx_seek(9);
    ok &= same_rgb(quadro_em(x, y), BLACK, "quadro 9: antes de start");
    vfx_seek(10);
    ok &= same_rgb(quadro_em(x, y), WHITE, "quadro 10: início");
    vfx_seek(29);
    ok &= same_rgb(quadro_em(x, y), WHITE, "quadro 29: último quadro de vida");
    vfx_seek(30);
    ok &= same_rgb(quadro_em(x, y), BLACK, "quadro 30: depois de start + life");
    ok &= ck(load_layer(SEM_VIDA), "carregar particles3d sem life");
    vfx_seek(39);
    ok &= same_rgb(quadro_em(x, y), WHITE, "sem life: visível até o fim do efeito");
    vfx_seek(40);
    return ok & same_rgb(quadro_em(x, y), BLACK, "sem life: some na duração do efeito");
}

/* Flare01.png tem 2048 px de lado: a textura 3D carrega reduzida a 512 px, proporção mantida. */
static int test_textura_reduzida(void)
{
    Texture2D t = vfx_3d_texture("demo/Textures/Flare01.png");
    return ck(t.id != 0 && t.width == 512 && t.height == 512, "Flare01 deve carregar em 512x512");
}

/* A tira (sem palco) desenha o billboard como o vfx_draw: quadro 0 e quadro 1 (frame 10) no ponto de (0,0,0). */
static int test_tira(void)
{
    Vector2 o = projetar((Vector3){0, 0, 0});
    int x = (int)o.x, y = (int)o.y, n;
    Image img;
    int ok = ck(load_layer(ORIGEM), "carregar particles3d para a tira");
    quadro_em(0, 0); /* um vfx_draw: informa o tamanho do alvo da tira */
    n = vfx_capture_strip(10, 0);
    if (!ck(n > 0, "captura da tira")) return 0;
    img = LoadImageFromMemory(".png", vfx_strip_png(), n);
    ok &= same_rgb(GetImageColor(img, x, y), WHITE, "tira, quadro 0: branco no ponto de (0,0,0)");
    ok &= ck(GetImageColor(img, x, y).a > 0, "tira, quadro 0: alfa > 0");
    ok &= same_rgb(GetImageColor(img, WIDTH + x, y), WHITE, "tira, quadro 1 (frame 10): branco");
    UnloadImage(img);
    return ok;
}

int main(void)
{
    if (!gpu_open("test_draw3d")) return SKIP_CODE;
    int ok = test_origem();
    ok &= test_altura();
    ok &= test_tempo();
    ok &= test_textura_reduzida();
    ok &= test_tira();
    CloseWindow();
    return ok ? 0 : 1;
}
