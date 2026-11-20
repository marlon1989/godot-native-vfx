#include <stdio.h>
#include "harness.h"

#define TMP_OBJ "sprites/tmp_desc005_quad.obj"
#define CAM_JSON "{\"position\":[1,5,0],\"target\":[0,0,0],\"fov\":50}"

static Camera3D cam_obliqua(void)
{
    return (Camera3D){{1, 5, 0}, {0, 0, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
}

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

static Color ponto(Vector3 p)
{
    Vector2 s = GetWorldToScreenEx(p, cam_obliqua(), WIDTH, HEIGHT);
    RenderTexture2D rt = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(rt);
    ClearBackground(BLACK);
    vfx_draw(rt.texture, WIDTH, HEIGHT);
    EndTextureMode();
    Image img = LoadImageFromTexture(rt.texture);
    Color c = GetImageColor(img, (int)s.x, HEIGHT - 1 - (int)s.y);
    UnloadImage(img);
    UnloadRenderTexture(rt);
    return c;
}

static int carregar_camada(const char *bb, const char *extra)
{
    char json[1024];
    snprintf(json, sizeof json,
             "{\"id\":\"fy\",\"duration\":20,\"seed\":1,\"camera\":%s,\"layers\":[{"
             "\"type\":\"particles3d\",\"life\":20,\"amount\":1,\"one_shot\":true,"
             "\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
             "\"material\":{\"blend\":\"add\",\"cull\":\"disabled\",\"billboard\":\"%s\"}"
             "%s}]}",
             CAM_JSON, bb, extra);
    if (vfx_load_json(json) == 0) return 1;
    printf("FAIL carregar %s: %s\n", bb, vfx_last_error());
    return 0;
}

static int checar_billboard(const char *tag, const char *extra)
{
    Vector3 p_side = {0, 0, 0.35f}, p_top = {0, 0.85f, 0}, p_cam_far = {-0.80f, 0.16f, 0};
    int ok = carregar_camada("enabled", extra);
    vfx_seek(0);
    ok &= same_rgb(ponto(p_cam_far), WHITE, tag);
    ok &= carregar_camada("fixed_y", extra);
    vfx_seek(0);
    ok &= same_rgb(ponto(p_side), WHITE, tag);
    ok &= same_rgb(ponto(p_top), WHITE, tag);
    ok &= same_rgb(ponto(p_cam_far), BLACK, tag);
    return ok;
}

static int gravar_quad_obj(void)
{
    FILE *f = fopen(TMP_OBJ, "wb");
    if (!f) return 0;
    fputs("v -0.5 -1.0 0.0\nv 0.5 -1.0 0.0\nv 0.5 1.0 0.0\nv -0.5 1.0 0.0\n"
          "vt 0.0 0.0\nvt 1.0 0.0\nvt 1.0 1.0\nvt 0.0 1.0\n"
          "f 1/1 2/2 3/3\nf 1/1 3/3 4/4\n",
          f);
    fclose(f);
    return 1;
}

static int test_mesh_fixed_y(void)
{
    const char *clean = "{\"id\":\"ok\",\"duration\":4,\"seed\":1,\"layers\":[]}";
    int ok = ck(gravar_quad_obj(), "gravar quad obj");
    if (ok) ok &= checar_billboard("mesh fixed_y", ",\"draw\":{\"mesh\":\"tmp_desc005_quad.obj\"}");
    remove(TMP_OBJ);
    ok &= ck(vfx_load_json(clean) == 0, "descarregar modelo temporario");
    return ok;
}

int main(void)
{
    if (!gpu_open("test_billboard_fixed_y")) return SKIP_CODE;
    int ok = checar_billboard("quad fixed_y", ",\"draw\":{\"mesh\":\"quad\",\"size\":[1.0,2.0]}");
    ok &= test_mesh_fixed_y();
    remove(TMP_OBJ);
    CloseWindow();
    return ok ? 0 : 1;
}
