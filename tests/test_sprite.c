/* Desenho do sprite do palco e posição do flipbook. */
#include "harness.h"

int main(void)
{
    if (!gpu_open("test_sprite")) return SKIP_CODE;
    if (!test_position_2d(FLIPBOOK_2D, ",\"x\":0,\"y\":0,\"blend\":\"alpha\"")) {
        CloseWindow();
        return 1;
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
