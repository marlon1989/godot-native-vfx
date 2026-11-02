#include "raylib.h"
#include "stage.h"
#include "vfx.h"

#if defined(__EMSCRIPTEN__)
#include <emscripten/emscripten.h>
#endif

#define WIDTH 640
#define HEIGHT 360
#define EFFECT_PATH "vfx/teste.json"

static Texture2D sprite;

#if !defined(__EMSCRIPTEN__)
/* shortcut: GetFileModTime tem resolução de 1 s; duas edições no mesmo segundo viram uma. */
static void reload_if_changed(void)
{
    static long seen;
    long mtime = GetFileModTime(EFFECT_PATH);
    if (mtime == seen) return;
    seen = mtime;
    char *text = LoadFileText(EFFECT_PATH);
    if (!text) return;
    if (vfx_load_json(text)) TraceLog(LOG_WARNING, "%s", vfx_last_error());
    UnloadFileText(text);
}
#endif

static void frame(void)
{
#if !defined(__EMSCRIPTEN__)
    reload_if_changed();
#endif
    BeginDrawing();
    stage_draw(sprite, GetScreenWidth(), GetScreenHeight());
    vfx_draw(sprite, GetScreenWidth(), GetScreenHeight());
    EndDrawing();
    vfx_tick();
}

int main(void)
{
    InitWindow(WIDTH, HEIGHT, "godot-vfx");
    sprite = LoadTexture("sprites/teste.png");
    vfx_play(1); /* na web a página carrega o JSON por vfx_load_json */
#if defined(__EMSCRIPTEN__)
    emscripten_set_main_loop(frame, 60, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose()) frame();
#endif
    UnloadTexture(sprite);
    CloseWindow();
    return 0;
}
