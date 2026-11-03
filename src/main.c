#include "raylib.h"
#include "rlgl.h" /* depois de raylib.h */
#include "stage.h"
#include "vfx.h"

#if defined(__EMSCRIPTEN__)
#include <emscripten/emscripten.h>
#endif

#define WIDTH 640
#define HEIGHT 360
#define EFFECT_PATH "vfx/teste.json"

static Texture2D sprite;
static RenderTexture2D scene, shown; /* cena (palco e camadas) e saída do pós-processamento (shake e shaders) */

#if !defined(__EMSCRIPTEN__)
/* shortcut: GetFileModTime tem resolução de 1 s; duas edições no mesmo segundo viram uma. */
static void reload_if_changed(void)
{
    static long long seen;
    long mtime = GetFileModTime(EFFECT_PATH);
    if (mtime == seen) return;
    seen = mtime;
    char *text = LoadFileText(EFFECT_PATH);
    if (!text) return;
    if (vfx_load_json(text)) TraceLog(LOG_WARNING, "%s", vfx_last_error());
    UnloadFileText(text);
}

static void load_shaders(FilePathList files)
{
    for (unsigned i = 0; i < files.count; i++) {
        char *text = LoadFileText(files.paths[i]);
        if (text && vfx_load_shader(GetFileNameWithoutExt(files.paths[i]), text)) TraceLog(LOG_WARNING, "%s", vfx_last_error());
        UnloadFileText(text);
    }
}

/* shortcut: muda se a soma dos mtimes dos .fs de shaders/ mudar (mesma resolução de 1 s; lista a pasta a cada frame). */
static void reload_shaders_if_changed(void)
{
    static long long seen;
    FilePathList files = LoadDirectoryFilesEx("shaders", ".fs", false);
    long long sum = 0;
    for (unsigned i = 0; i < files.count; i++) sum += GetFileModTime(files.paths[i]);
    if (sum != seen) {
        seen = sum;
        load_shaders(files);
    }
    UnloadDirectoryFiles(files);
}

/* Erro de carga ou de compilação no canto da janela (na web a página mostra a barra vermelha). */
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
#endif
    int w = scene.texture.width, h = scene.texture.height;
    BeginTextureMode(scene);
    stage_draw(sprite, w, h);
    vfx_draw(sprite, w, h);
    EndTextureMode();
    vfx_post_draw(scene, shown);
    BeginDrawing();
    ClearBackground(BLACK); /* o shake deixa uma faixa sem cena */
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
    sprite = LoadTexture("sprites/teste.png");
    scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    /* LoadRenderTextureEx devolve id > 0 mesmo com o framebuffer incompleto (sem EXT_color_buffer_float no WebGL2). */
    if (!rlFramebufferComplete(scene.id)) TraceLog(LOG_ERROR, "cena: framebuffer R16G16B16A16 incompleto");
    shown = LoadRenderTexture(WIDTH, HEIGHT);
    vfx_play(1); /* na web a página carrega o JSON por vfx_load_json */
#if defined(__EMSCRIPTEN__)
    emscripten_set_main_loop(frame, 60, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose()) frame();
#endif
    UnloadTexture(sprite);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(shown);
    CloseWindow();
    return 0;
}
