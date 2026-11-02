#include "raylib.h"
#include "stage.h"
#include "vfx.h"

#if defined(__EMSCRIPTEN__)
#include <emscripten/emscripten.h>
#endif

#define WIDTH 640
#define HEIGHT 360

static Texture2D sprite;

static void frame(void)
{
    BeginDrawing();
    stage_draw(sprite, GetScreenWidth(), GetScreenHeight());
    EndDrawing();
}

int main(void)
{
    InitWindow(WIDTH, HEIGHT, "godot-vfx");
    sprite = LoadTexture("sprites/teste.png");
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
