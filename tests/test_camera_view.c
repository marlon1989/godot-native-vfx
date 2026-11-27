#include <math.h>
#include <string.h>
#include "harness.h"
#include "vfx_camera.h"

#define SCENE "{\"id\":\"view\",\"duration\":4,\"seed\":1,"
#define PARTICLE "{\"type\":\"particles3d\",\"life\":4,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
#define MATERIAL "\"material\":{\"blend\":\"alpha\",\"priority\":0,\"billboard\":\"enabled\"}}"

static const char depth_scene[] = SCENE "\"layers\":["
    PARTICLE "\"transform\":[1,0,0,0,1,0,0,0,1,0,0,1],\"color\":[1,0,0,1],\"draw\":{\"size\":[3,3]}," MATERIAL ","
    PARTICLE "\"transform\":[1,0,0,0,1,0,0,0,1,0,0,-1],\"color\":[0,0,1,1],\"draw\":{\"size\":[3,3]}," MATERIAL "]}";

static const char lateral_scene[] = SCENE "\"camera\":{\"position\":[0,0,6],\"target\":[0,0,0],\"fov\":34},\"layers\":["
    PARTICLE "\"transform\":[1,0,0,0,1,0,0,0,1,1,0,0],\"draw\":{\"size\":[0.4,0.4]}," MATERIAL "]}";

static int check(int ok, const char *what)
{
    if (!ok) printf("FAIL %s\n", what);
    return ok;
}

static int load(const char *json)
{
    if (vfx_load_json(json) == 0) return 1;
    printf("FAIL vfx_load_json: %s\n", vfx_last_error());
    return 0;
}

static int same_frame(RenderTexture2D rt, Image expected, const char *what)
{
    Image img = frame_2d(rt, BLACK);
    int size = GetPixelDataSize(expected.width, expected.height, expected.format);
    int ok = img.format == expected.format && img.width == expected.width && img.height == expected.height
             && img.data && expected.data && memcmp(img.data, expected.data, size) == 0;
    UnloadImage(img);
    return check(ok, what);
}

static int test_depth(RenderTexture2D rt)
{
    if (!load(depth_scene)) return 0;
    Image front = frame_2d(rt, BLACK);
    vfx_view_camera_pos(0, 0, -6);
    Image back = frame_2d(rt, BLACK);
    int ok = same_rgb(GetImageColor(front, WIDTH / 2, HEIGHT / 2), (Color){255, 0, 0, 255}, "+Z vermelho");
    ok &= same_rgb(GetImageColor(back, WIDTH / 2, HEIGHT / 2), (Color){0, 0, 255, 255}, "-Z azul");
    UnloadImage(front);
    UnloadImage(back);
    return ok;
}

static int check_side(Image img, int right)
{
    Camera3D cam = {{0, 0, 6}, {0, 0, 0}, {0, 1, 0}, 34, CAMERA_PERSPECTIVE};
    int x = (int)GetWorldToScreenEx((Vector3){1, 0, 0}, cam, WIDTH, HEIGHT).x;
    int left = WIDTH - 1 - x;
    int ok = same_rgb(GetImageColor(img, x, HEIGHT / 2), right ? WHITE : BLACK, "direita");
    return same_rgb(GetImageColor(img, left, HEIGHT / 2), right ? BLACK : WHITE, "esquerda") && ok;
}

static int test_orbit(RenderTexture2D rt)
{
    vfx_view_camera_pos(4, 5, 6);
    if (!load(lateral_scene)) return 0;
    Image fixed = frame_2d(rt, BLACK);
    int ok = check_side(fixed, 1);
    vfx_view_camera_pos(0, 0, -6);
    Image reverse = frame_2d(rt, BLACK);
    ok &= check_side(reverse, 0);
    vfx_view_camera_reset();
    ok &= same_frame(rt, fixed, "reset restaura a imagem fixa");
    vfx_view_camera_pos(0, 0, -6);
    vfx_view_camera_target(1, 0, 0);
    ok &= load(lateral_scene) && same_frame(rt, fixed, "reload restaura a imagem fixa");
    UnloadImage(reverse);
    UnloadImage(fixed);
    return ok;
}

static int test_strip(RenderTexture2D rt)
{
    VfxTarget view = {{0}, WIDTH, HEIGHT};
    if (!load(lateral_scene)) return 0;
    int size = vfx_capture_strip_with(view, 2, 0);
    if (!check(size > 0, "tira fixa")) return 0;
    unsigned char *fixed = MemAlloc(size);
    if (!check(fixed != NULL, "cópia da tira")) return 0;
    memcpy(fixed, vfx_strip_png(), size);
    vfx_view_camera_pos(0, 0, -6);
    vfx_view_camera_target(1, 0, 0);
    Image orbit = frame_2d(rt, BLACK);
    int ok = same_rgb(GetImageColor(orbit, WIDTH / 2, HEIGHT / 2), WHITE, "alvo em +X");
    int orbit_size = vfx_capture_strip_with(view, 2, 0);
    ok &= check(orbit_size == size && memcmp(fixed, vfx_strip_png(), size) == 0, "PNG da tira durante a órbita");
    ok &= same_frame(rt, orbit, "captura preserva posição e alvo");
    MemFree(fixed);
    UnloadImage(orbit);
    return ok;
}

static int same_camera(VfxCamera cam, VfxCamera expected)
{
    return cam.fov == expected.fov && !memcmp(cam.position, expected.position, sizeof cam.position)
           && !memcmp(cam.target, expected.target, sizeof cam.target);
}

static void invalid_edits(void)
{
    vfx_view_camera_pos(NAN, 7, 8);
    vfx_view_camera_pos(9, INFINITY, 7);
    vfx_view_camera_pos(8, 9, 1e7f);
    vfx_view_camera_target(1e7f, 7, 8);
    vfx_view_camera_target(9, NAN, 7);
    vfx_view_camera_target(8, 9, INFINITY);
}

static int test_validation(void)
{
    VfxCamera base = {{1, 2, 3}, {4, 5, 6}, 34};
    VfxCamera edited = {{-VFX_LIMIT, 1, 2}, {3, 4, VFX_LIMIT}, 34};
    vfx_view_camera_reset();
    invalid_edits();
    int ok = check(same_camera(vfx_view_camera_resolve(&base), base), "entrada inválida ativou a câmera");
    vfx_view_camera_pos(-VFX_LIMIT, 1, 2);
    vfx_view_camera_target(3, 4, VFX_LIMIT);
    invalid_edits();
    ok &= check(same_camera(vfx_view_camera_resolve(&base), edited), "entrada inválida alterou a câmera");
    ok &= check(!vfx_last_error()[0], "erro após entrada inválida");
    vfx_set_param(-1, "x", 0);
    char prior_error[VFX_ERR_LEN];
    snprintf(prior_error, sizeof prior_error, "%s", vfx_last_error());
    invalid_edits();
    ok &= check(prior_error[0] && !strcmp(prior_error, vfx_last_error()), "entrada inválida alterou o erro anterior");
    vfx_shutdown();
    VfxCamera defaults = {VFX_TEST_CAM_POS, VFX_TEST_CAM_TARGET, VFX_TEST_CAM_FOV};
    return check(same_camera(vfx_view_camera_resolve(NULL), defaults), "shutdown restaura a câmera padrão") && ok;
}

static int test_degenerate(RenderTexture2D rt)
{
    if (!load(depth_scene)) return 0;
    Image fixed = frame_2d(rt, BLACK);
    vfx_view_camera_pos(0, -0.5f, 0);
    int ok = same_frame(rt, fixed, "posição coincide com alvo");
    vfx_view_camera_pos(0, 6, 0);
    vfx_view_camera_target(0, 0, 0);
    Image pole = frame_2d(rt, BLACK);
    Camera3D cam = {{0, 6, 0}, {0, 0, 0}, {0, 0, -1}, VFX_TEST_CAM_FOV, CAMERA_PERSPECTIVE};
    int y = (int)GetWorldToScreenEx((Vector3){0, 0, 1}, cam, WIDTH, HEIGHT).y;
    ok &= same_rgb(GetImageColor(pole, WIDTH / 2, y), (Color){255, 0, 0, 255}, "polo: +Z vermelho");
    ok &= same_rgb(GetImageColor(pole, WIDTH / 2, HEIGHT - 1 - y), (Color){0, 0, 255, 255}, "polo: -Z azul");
    ok &= check(!vfx_last_error()[0], "erro com câmera degenerada ou polar");
    UnloadImage(pole);
    UnloadImage(fixed);
    return ok;
}

int main(void)
{
    if (!gpu_open("test_camera_view")) return SKIP_CODE;
    RenderTexture2D rt = LoadRenderTexture(WIDTH, HEIGHT);
    int ok = test_depth(rt);
    ok &= test_orbit(rt);
    ok &= test_strip(rt);
    ok &= test_degenerate(rt);
    ok &= test_validation();
    UnloadRenderTexture(rt);
    CloseWindow();
    return ok ? 0 : 1;
}
