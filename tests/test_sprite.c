/* Fase 0: o sprite aparece centralizado sobre o fundo. */
#include <stdio.h>
#include "raylib.h"
#include "stage.h"

#define SKIP_CODE 77
#define WIDTH 640
#define HEIGHT 360

static int same_rgb(Color got, Color want, const char *where)
{
    if (got.r == want.r && got.g == want.g && got.b == want.b) return 1;
    printf("FAIL %s: esperado (%d,%d,%d), obtido (%d,%d,%d)\n",
           where, want.r, want.g, want.b, got.r, got.g, got.b);
    return 0;
}

int main(void)
{
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(WIDTH, HEIGHT, "test_sprite");
    if (!IsWindowReady()) {
        printf("SKIP: sem contexto OpenGL\n");
        return SKIP_CODE;
    }

    Texture2D sprite = LoadTexture("sprites/teste.png");
    RenderTexture2D target = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(target);
    stage_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    Image frame = LoadImageFromTexture(target.texture);

    /* Valores literais: laranja do teste.png e fundo #181820. */
    int ok = sprite.id != 0;
    if (!ok) printf("FAIL: sprites/teste.png não carregou\n");
    ok &= same_rgb(GetImageColor(frame, WIDTH / 2, HEIGHT / 2), (Color){255, 140, 0, 255}, "centro");
    ok &= same_rgb(GetImageColor(frame, 2, 2), (Color){24, 24, 32, 255}, "canto");

    UnloadImage(frame);
    UnloadRenderTexture(target);
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
