#include <stdio.h>
#include "harness.h"

#define PNG_LISTRAS "sprites/teste_dewiggle_listras.png"
#define LINEAR "\"color_space\":\"linear\","

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

static void criar_textura(void)
{
    Image img = GenImageColor(1, 2, BLACK);
    ImageDrawPixel(&img, 0, 0, WHITE);
    ExportImage(img, PNG_LISTRAS);
    UnloadImage(img);
}

static Color quadro_em(int x, int y)
{
    RenderTexture2D scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(scene);
    ClearBackground(BLACK);
    vfx_draw(scene.texture, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene, out);
    Image img = LoadImageFromTexture(out.texture);
    Color c = GetImageColor(img, x, HEIGHT - 1 - y);
    UnloadImage(img);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return c;
}

static Vector2 projetar(Camera3D cam, Vector3 p) { return GetWorldToScreenEx(p, cam, WIDTH, HEIGHT); }

static int load_cena(const char *extra, const char *camada, int duration, float vx)
{
    char json[700];
    snprintf(json, sizeof json,
             "{\"id\":\"t\",\"duration\":%d,\"seed\":1,%s\"motion\":{\"velocity\":[%g,0,0]},\"layers\":[{%s}]}",
             duration, extra, vx, camada);
    return vfx_load_json(json) == 0;
}

static int test_scroll_fase_global_com_start(void)
{
    const char *cam_json = "\"camera\":{\"position\":[2.5,0,6],\"target\":[2.5,0,0],\"fov\":50},";
    const char *base = "\"type\":\"trail3d\",\"length_seconds\":0.5,\"texture\":\"teste_dewiggle_listras.png\",\"scroll\":[0,2]";
    Camera3D cam = {{2.5f, 0, 6}, {2.5f, 0, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
    Vector2 px = projetar(cam, (Vector3){2.5f, 0.5f, 0});
    int ok = 1;
    for (int k = 0; k < 2; k++) {
        char layer[256];
        snprintf(layer, sizeof layer, k ? "%s,\"start\":15" : "%s", base);
        ok &= ck(load_cena(cam_json, layer, 60, 6.0f), "carregar scroll com/sem start");
        vfx_seek(30);
        ok &= ck(quadro_em((int)px.x, (int)px.y).r > 200, "scroll em frame=30 na faixa branca");
        vfx_seek(45);
        ok &= ck(quadro_em((int)px.x, (int)px.y).r < 50, "scroll em frame=45 na faixa escura");
    }
    return ok;
}

static int test_scroll_precisao_grande(void)
{
    const char *cam_json = "\"camera\":{\"position\":[119,0,6],\"target\":[119,0,0],\"fov\":50},";
    const char *layer = "\"type\":\"trail3d\",\"length\":30,\"texture\":\"teste_dewiggle_listras.png\",\"scroll\":[0,1000000]";
    Camera3D cam = {{119, 0, 6}, {119, 0, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
    Vector2 cima = projetar(cam, (Vector3){119.0f, 0.5f, 0});
    Vector2 baixo = projetar(cam, (Vector3){119.0f, -0.5f, 0});
    int ok = ck(load_cena(cam_json, layer, 1300, 6.0f), "carregar scroll grande em double");
    vfx_seek(1200);
    ok &= ck(quadro_em((int)cima.x, (int)cima.y).r > 200, "scroll grande: cima na faixa branca");
    return ok & ck(quadro_em((int)baixo.x, (int)baixo.y).r < 50, "scroll grande: baixo na faixa escura");
}

static int load_trapezio(const char *space, const char *campos)
{
    char extra[160];
    snprintf(extra, sizeof extra, "%s\"camera\":{\"position\":[1,0,5],\"target\":[1,0,0],\"fov\":50},", space);
    return load_cena(extra, campos, 10, 120.0f);
}

static int test_dewiggle_trapezio_uv(void)
{
    static const char *const spaces[2] = {"", LINEAR};
    Camera3D cam = {{1, 0, 5}, {1, 0, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
    Vector2 cima = projetar(cam, (Vector3){1.5f, 0.15f, 0}), baixo = projetar(cam, (Vector3){1.5f, -0.15f, 0});
    int ok = 1;
    for (int i = 0; i < 2; i++) {
        ok &= ck(load_trapezio(spaces[i],
                 "\"type\":\"trail3d\",\"length\":3,\"texture\":\"teste_dewiggle_listras.png\","
                 "\"curve\":[[0,0.1],[0.4,1],[1,1]]"), "carregar trapezio 1-quad UV");
        vfx_seek(1);
        ok &= ck(quadro_em((int)cima.x, (int)cima.y).r > 200, "dewiggle UV: metade superior branca");
        ok &= ck(quadro_em((int)baixo.x, (int)baixo.y).r < 80, "dewiggle UV: metade inferior escura");
    }
    return ok;
}

static int test_dewiggle_trapezio_rampa(void)
{
    static const char *const spaces[2] = {"", LINEAR};
    Camera3D cam = {{1, 0, 5}, {1, 0, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
    Vector2 centro = projetar(cam, (Vector3){1.5f, 0.0f, 0});
    int ok = 1;
    for (int i = 0; i < 2; i++) {
        ok &= ck(load_trapezio(spaces[i],
                 "\"type\":\"trail3d\",\"length\":3,\"color_ramp\":[[0,\"#ffffff\"],[1,\"#000000\"]],"
                 "\"curve\":[[0,0.1],[0.4,1],[1,1]]"), "carregar trapezio rampa RGB");
        vfx_seek(1);
        Color cr = quadro_em((int)centro.x, (int)centro.y);
        ok &= ck(cr.r >= 145 && cr.r <= 170, "dewiggle rampa RGB: interpolacao projetiva (~157)");
        ok &= ck(load_trapezio(spaces[i],
                 "\"type\":\"trail3d\",\"length\":3,\"color_ramp\":[[0,\"#ffffff00\"],[1,\"#ffffffff\"]],"
                 "\"curve\":[[0,0.1],[0.4,1],[1,1]]"), "carregar trapezio rampa alfa");
        vfx_seek(1);
        Color ca = quadro_em((int)centro.x, (int)centro.y);
        int lo = i ? 155 : 85, hi = i ? 180 : 112;
        ok &= ck(ca.r >= lo && ca.r <= hi, "dewiggle rampa alfa: interpolacao projetiva");
    }
    return ok;
}

static int test_dewiggle_escala_pequena(void)
{
    Camera3D cam = {{1, 0, 5}, {1, 0, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
    Vector2 cima = projetar(cam, (Vector3){1.0f, 0.25f, 0}), baixo = projetar(cam, (Vector3){1.0f, -0.25f, 0});
    int ok = ck(load_trapezio("",
                "\"type\":\"trail3d\",\"length\":3,\"texture\":\"teste_dewiggle_listras.png\","
                "\"transform\":[1,0,0,0,1000000,0,0,0,1,0,0,0],\"curve\":[[0,0.0000005],[1,0.0000005]]"),
                "carregar trail escala 5e-7");
    vfx_seek(1);
    ok &= ck(quadro_em((int)cima.x, (int)cima.y).r > 200, "escala pequena: metade superior branca");
    return ok & ck(quadro_em((int)baixo.x, (int)baixo.y).r < 50, "escala pequena: metade inferior escura");
}

static int test_dewiggle_ponta_zero(void)
{
    static const char *const spaces[2] = {"", LINEAR};
    Camera3D cam = {{1, 0, 5}, {1, 0, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
    Vector2 cima = projetar(cam, (Vector3){0.4f, 0.4f, 0}), baixo = projetar(cam, (Vector3){0.4f, -0.4f, 0});
    int ok = 1;
    for (int i = 0; i < 2; i++) {
        ok &= ck(load_trapezio(spaces[i],
                 "\"type\":\"trail3d\",\"length\":3,\"texture\":\"teste_dewiggle_listras.png\","
                 "\"curve\":[[0,0],[0.4,1],[1,1]]"), "carregar trapezio ponta zero");
        vfx_seek(1);
        ok &= ck(quadro_em((int)cima.x, (int)cima.y).r > 200, "ponta zero: corpo superior branco");
        ok &= ck(quadro_em((int)baixo.x, (int)baixo.y).r < 80, "ponta zero: corpo inferior escuro");
        ok &= ck(vfx_last_error()[0] == '\0', "ponta zero sem erro de shader");
    }
    return ok;
}

int main(void)
{
    int ok = 1;
    if (!gpu_open("test_trail3d_dewiggle")) return SKIP_CODE;
    criar_textura();
    ok &= test_scroll_fase_global_com_start();
    ok &= test_scroll_precisao_grande();
    ok &= test_dewiggle_trapezio_uv();
    ok &= test_dewiggle_trapezio_rampa();
    ok &= test_dewiggle_escala_pequena();
    ok &= test_dewiggle_ponta_zero();
    remove(PNG_LISTRAS);
    CloseWindow();
    if (ok) printf("PASS test_trail3d_dewiggle\n");
    return ok ? 0 : 1;
}
