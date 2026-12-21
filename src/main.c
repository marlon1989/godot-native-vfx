#include "raylib.h"
#include "rlgl.h"
#include "stage.h"
#include "vfx.h"
#include "vfx_shader.h"

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

#define BASE_W 640
#define BASE_H 360
#define HD 80

static RenderTexture2D scene;
static RenderTexture2D shown;
static int requested = HD, samples = 1;

#if defined(__EMSCRIPTEN__)
void vfx_preview_size(int units, int ssaa)
{
    if (units < 40 || units > 120) return;
    requested = units;
    samples = ssaa && units == HD ? 2 : 1;
}
#endif

static int resize_targets(int w, int h)
{
    RenderTexture2D hdr = LoadRenderTextureEx(w, h, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(w, h);
    if (!hdr.id || !out.id || !rlFramebufferComplete(hdr.id) || !rlFramebufferComplete(out.id)) {
        if (hdr.id) UnloadRenderTexture(hdr);
        if (out.id) UnloadRenderTexture(out);
        return 0;
    }
    SetTextureFilter(out.texture, TEXTURE_FILTER_BILINEAR);
    if (scene.id) UnloadRenderTexture(scene);
    if (shown.id) UnloadRenderTexture(shown);
    scene = hdr;
    shown = out;
    return 1;
}

static int prepare_preview(void)
{
    int w = requested * 16, h = requested * 9;
    if (scene.texture.width != w * samples && !resize_targets(w * samples, h * samples)) {
        TraceLog(LOG_WARNING, "preview: framebuffer %dx%d indisponivel", w * samples, h * samples);
        requested = 40;
        samples = 1;
        if (!scene.id && !resize_targets(BASE_W, BASE_H)) return 0;
        return 1;
    }
    if (GetScreenWidth() != w || GetScreenHeight() != h) SetWindowSize(w, h);
    return 1;
}

#if !defined(__EMSCRIPTEN__)
static long long last_json_time = 0;
static long long last_shader_time = 0;

static void load_shaders(int missing_only)
{
    FilePathList files = LoadDirectoryFilesEx("shaders", ".fs", false);
    for (unsigned int i = 0; i < files.count; i++) {
        const char *name = GetFileNameWithoutExt(files.paths[i]);
        if (missing_only && !vfx_shader_active_missing(name)) continue;
        char *text = LoadFileText(files.paths[i]);
        if (text) {
            vfx_load_shader(name, text);
            UnloadFileText(text);
        }
    }
    UnloadDirectoryFiles(files);
}

static void reload_if_changed(void)
{
    long long t = GetFileModTime("vfx/teste.json");
    if (t <= last_json_time) return;
    last_json_time = t;
    char *text = LoadFileText("vfx/teste.json");
    if (text) {
        if (vfx_load_json(text) == 0) load_shaders(1);
        UnloadFileText(text);
    }
}

static long long shaders_mod_time(void)
{
    long long max_t = 0;
    FilePathList files = LoadDirectoryFilesEx("shaders", ".fs", false);
    for (unsigned int i = 0; i < files.count; i++) {
        long long t = GetFileModTime(files.paths[i]);
        if (t > max_t) max_t = t;
    }
    UnloadDirectoryFiles(files);
    return max_t;
}

static void reload_shaders_if_changed(void)
{
    long long t = shaders_mod_time();
    if (t <= last_shader_time) return;
    last_shader_time = t;
    load_shaders(0);
}

static void draw_error(void)
{
    if (vfx_last_error()[0]) DrawText(vfx_last_error(), 8, 8, 10, RED);
}
#endif

static void frame(void)
{
#if !defined(__EMSCRIPTEN__)
    reload_if_changed();
    reload_shaders_if_changed();
    if (IsKeyPressed(KEY_T)) stage_set_target((stage_get_target() + 1) % 3);
#endif
    if (!prepare_preview()) return;
    Texture2D target = stage_get_target_texture();
    float zoom = (float)scene.texture.width / BASE_W;
    BeginTextureMode(scene);
    BeginMode2D((Camera2D){.zoom = zoom});
    stage_draw(target, BASE_W, BASE_H);
    vfx_draw(target, BASE_W, BASE_H);
    EndMode2D();
    EndTextureMode();
    vfx_post_draw_scaled(scene, shown, zoom);
    BeginDrawing();
    ClearBackground(BLACK);
    BeginMode2D((Camera2D){.zoom = (float)GetScreenWidth() / shown.texture.width});
    vfx_present(shown);
    EndMode2D();
#if !defined(__EMSCRIPTEN__)
    draw_error();
#endif
    EndDrawing();
    vfx_tick();
}

int main(void)
{
    InitWindow(HD * 16, HD * 9, "godot-vfx");
    vfx_play(1);
#if defined(__EMSCRIPTEN__)
    emscripten_set_main_loop(frame, 60, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose()) frame();
#endif
    vfx_shutdown();
    UnloadRenderTexture(scene);
    UnloadRenderTexture(shown);
    CloseWindow();
    return 0;
}
