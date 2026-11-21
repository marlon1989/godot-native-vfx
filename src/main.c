#include "raylib.h"
#include "rlgl.h"
#include "stage.h"
#include "vfx.h"
#include "vfx_shader.h"

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

#define WIDTH 640
#define HEIGHT 360

static RenderTexture2D scene;
static RenderTexture2D shown;

#if !defined(__EMSCRIPTEN__)
static long long last_json_time = 0;
static long long last_shader_time = 0;

static void load_missing_active_shaders(void)
{
    FilePathList files = LoadDirectoryFilesEx("shaders", ".fs", false);
    for (unsigned int i = 0; i < files.count; i++) {
        const char *name = GetFileNameWithoutExt(files.paths[i]);
        if (!vfx_shader_active_missing(name)) continue;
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
        if (vfx_load_json(text) == 0) load_missing_active_shaders();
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
    FilePathList files = LoadDirectoryFilesEx("shaders", ".fs", false);
    for (unsigned int i = 0; i < files.count; i++) {
        char *text = LoadFileText(files.paths[i]);
        if (text) {
            vfx_load_shader(GetFileNameWithoutExt(files.paths[i]), text);
            UnloadFileText(text);
        }
    }
    UnloadDirectoryFiles(files);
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
    Texture2D target = stage_get_target_texture();
    int w = scene.texture.width, h = scene.texture.height;
    BeginTextureMode(scene);
    stage_draw(target, w, h);
    vfx_draw(target, w, h);
    EndTextureMode();
    vfx_post_draw(scene, shown);
    BeginDrawing();
    ClearBackground(BLACK);
    vfx_present(shown);
#if !defined(__EMSCRIPTEN__)
    draw_error();
#endif
    EndDrawing();
    vfx_tick();
}

int main(void)
{
    InitWindow(WIDTH, HEIGHT, "godot-vfx");
    scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    if (!rlFramebufferComplete(scene.id)) TraceLog(LOG_ERROR, "cena: framebuffer R16G16B16A16 incompleto");
    shown = LoadRenderTexture(WIDTH, HEIGHT);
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
