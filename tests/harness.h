#ifndef HARNESS_H
#define HARNESS_H

#include <stdio.h>
#include "raylib.h"
#include "stage.h"
#include "vfx.h"

#define SKIP_CODE 77
#define TEST_LOG_LEVEL LOG_WARNING
#define WIDTH 640
#define HEIGHT 360
#define VFX_TEST_CAM_POS {0, 2, 6}
#define VFX_TEST_CAM_TARGET {0, -0.5f, 0}
#define VFX_TEST_CAM_FOV 50.0f

static inline Camera3D default_camera_3d(void)
{
    static VfxEffect e;
    char err[VFX_ERR_LEN];
    if (vfx_parse("{\"id\":\"cam\",\"duration\":1,\"seed\":1,\"layers\":[]}", &e, err, sizeof err) == 0) {
        Vector3 pos = {e.camera.position[0], e.camera.position[1], e.camera.position[2]};
        Vector3 tgt = {e.camera.target[0], e.camera.target[1], e.camera.target[2]};
        return (Camera3D){pos, tgt, {0, 1, 0}, e.camera.fov, CAMERA_PERSPECTIVE};
    }
    return (Camera3D){VFX_TEST_CAM_POS, VFX_TEST_CAM_TARGET, {0, 1, 0}, VFX_TEST_CAM_FOV, CAMERA_PERSPECTIVE};
}

static int gpu_open(const char *title)
{
    SetTraceLogLevel(TEST_LOG_LEVEL);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(WIDTH, HEIGHT, title);
    if (IsWindowReady()) return 1;
    printf("SKIP: sem contexto OpenGL\n");
    return 0;
}

static inline Color pixel_at(Texture2D sprite, int x, int y)
{
    RenderTexture2D target = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(target);
    stage_draw(sprite, WIDTH, HEIGHT);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    Image img = LoadImageFromTexture(target.texture);
    Color c = GetImageColor(img, x, HEIGHT - 1 - y);
    UnloadImage(img);
    UnloadRenderTexture(target);
    return c;
}

static inline Color center_pixel(Texture2D sprite)
{
    return pixel_at(sprite, WIDTH / 2, HEIGHT / 2);
}

static inline int same_rgb(Color got, Color want, const char *where)
{
    if (got.r == want.r && got.g == want.g && got.b == want.b) return 1;
    printf("FAIL %s: esperado (%d,%d,%d), obtido (%d,%d,%d)\n",
           where, want.r, want.g, want.b, got.r, got.g, got.b);
    return 0;
}

static inline void ticks(int n)
{
    for (int i = 0; i < n; i++) vfx_tick();
}

#define FLIPBOOK_2D "\"type\":\"flipbook\",\"sheet\":\"teste\",\"frames\":1,\"fps\":1"
#define PARTICLES_2D "\"type\":\"particles\",\"burst\":2,\"life\":{\"min\":20,\"max\":20}," \
                     "\"speed\":{\"min\":30,\"max\":60},\"color\":{\"gradient\":[[0,\"#204060\"]]}"
#define TRAIL_2D "\"type\":\"trail\",\"width\":6,\"duration\":8,\"velocity\":{\"x\":180,\"y\":60}"

static inline int load_2d(const char *layer, const char *extra)
{
    char json[1024];
    snprintf(json, sizeof json, "{\"id\":\"xy\",\"duration\":20,\"seed\":73,\"layers\":[{%s%s}]}", layer, extra);
    if (vfx_load_json(json)) {
        printf("FAIL %s\n", vfx_last_error());
        return 0;
    }
    return 1;
}

static inline Image frame_2d(RenderTexture2D rt, Color background)
{
    BeginTextureMode(rt);
    ClearBackground(background);
    vfx_draw((Texture2D){0}, rt.texture.width, rt.texture.height);
    EndTextureMode();
    Image img = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&img);
    return img;
}

static inline int translated_2d(Image base, Image moved, int dx, int dy)
{
    int visible = 0;
    for (int y = 0; y < moved.height; y++) {
        for (int x = 0; x < moved.width; x++) {
            int sx = x - dx, sy = y - dy;
            Color expected = BLANK;
            if (sx >= 0 && sy >= 0 && sx < base.width && sy < base.height) expected = GetImageColor(base, sx, sy);
            if (ColorToInt(GetImageColor(moved, x, y)) != ColorToInt(expected)) return 0;
            visible += expected.a != 0;
        }
    }
    return visible > 0;
}

static inline int test_position_2d(const char *layer, const char *defaults)
{
    RenderTexture2D rt = LoadRenderTexture(128, 96);
    int ok = load_2d(layer, "");
    vfx_seek(5);
    Image base = frame_2d(rt, BLANK);
    ok &= load_2d(layer, defaults);
    Image zero = frame_2d(rt, BLANK);
    int same = translated_2d(base, zero, 0, 0);
    ok &= load_2d(layer, ",\"x\":7,\"y\":-3");
    Image moved = frame_2d(rt, BLANK);
    int shifted = translated_2d(base, moved, 7, -3);
    if (!same) printf("FAIL campos omitidos diferem dos padrões: %s\n", layer);
    if (!shifted) printf("FAIL deslocamento esperado (7,-3): %s\n", layer);
    UnloadImage(moved);
    UnloadImage(zero);
    UnloadImage(base);
    UnloadRenderTexture(rt);
    return ok && same && shifted;
}

#endif
