#include "harness.h"

static const char *EFFECT =
    "{\"id\":\"f\",\"duration\":24,\"seed\":1,\"layers\":["
    "{\"type\":\"flipbook\",\"start\":0,\"sheet\":\"fx_teste\",\"frames\":8,\"fps\":30}]}";

static const char *DELAYED =
    "{\"id\":\"f\",\"duration\":24,\"seed\":1,\"layers\":["
    "{\"type\":\"flipbook\",\"start\":4,\"sheet\":\"fx_teste\",\"frames\":8,\"fps\":30}]}";

int main(void)
{
    if (!gpu_open("test_flipbook")) return SKIP_CODE;
    Texture2D sprite = LoadTexture("sprites/teste.png");
    int ok = sprite.id != 0 && vfx_load_json(EFFECT) == 0;
    if (!ok) printf("FAIL: sprite ou efeito não carregou: %s\n", vfx_last_error());

    vfx_play(1);
    ok &= same_rgb(center_pixel(sprite), (Color){255, 0, 0, 255}, "tick 0 = quadro 0");
    ticks(4);
    ok &= same_rgb(center_pixel(sprite), (Color){0, 0, 255, 255}, "tick 4 = quadro 2");
    ticks(12);
    ok &= same_rgb(center_pixel(sprite), (Color){255, 140, 0, 255}, "tick 16 = palco");

    ok &= vfx_load_json(DELAYED) == 0;
    vfx_play(1);
    ok &= same_rgb(center_pixel(sprite), (Color){255, 140, 0, 255}, "start 4: tick 0 = palco");
    ticks(4);
    ok &= same_rgb(center_pixel(sprite), (Color){255, 0, 0, 255}, "start 4: tick 4 = quadro 0");
    ticks(4);
    ok &= same_rgb(center_pixel(sprite), (Color){0, 0, 255, 255}, "start 4: tick 8 = quadro 2");

    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
