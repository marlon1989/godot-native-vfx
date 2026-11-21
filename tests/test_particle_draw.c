#include "harness.h"

static const char *GRADIENT =
    "{\"id\":\"g\",\"duration\":20,\"seed\":1,\"layers\":["
    "{\"type\":\"particles\",\"burst\":1,\"life\":{\"min\":20,\"max\":20},\"speed\":{\"min\":0,\"max\":0},"
    "\"color\":{\"gradient\":[[0,\"#ff0000\"],[1,\"#0000ff\"]]}}]}";

static const char *SIZE =
    "{\"id\":\"s\",\"duration\":20,\"seed\":1,\"layers\":["
    "{\"type\":\"particles\",\"burst\":1,\"life\":{\"min\":20,\"max\":20},\"speed\":{\"min\":0,\"max\":0},"
    "\"scale\":{\"min\":1,\"max\":1,\"curve\":[[0,1],[1,0]]}}]}";

static int test_gradient(Texture2D sprite)
{
    int ok = vfx_load_json(GRADIENT) == 0;
    vfx_seek(0);
    ok &= same_rgb(center_pixel(sprite), (Color){255, 0, 0, 255}, "gradiente t=0: vermelho");

    vfx_seek(19);
    ok &= same_rgb(center_pixel(sprite), (Color){12, 0, 243, 255}, "gradiente t=0,95: quase azul");
    return ok;
}

static int test_size(Texture2D sprite)
{
    int ok = vfx_load_json(SIZE) == 0;
    Color white = {255, 255, 255, 255}, stage = {255, 140, 0, 255};
    vfx_seek(0);
    ok &= same_rgb(pixel_at(sprite, WIDTH / 2 + 3, HEIGHT / 2), white, "scale t=0: lado 8 cobre +3 px");
    vfx_seek(10);
    ok &= same_rgb(pixel_at(sprite, WIDTH / 2 + 3, HEIGHT / 2), stage, "scale t=0,5: +3 px é palco");
    ok &= same_rgb(center_pixel(sprite), white, "scale t=0,5: centro branco");
    return ok;
}

static const char *DOWN =
    "{\"id\":\"d\",\"duration\":48,\"seed\":1,\"layers\":["
    "{\"type\":\"particles\",\"burst\":5,\"life\":{\"min\":100,\"max\":100},"
    "\"speed\":{\"min\":100,\"max\":100},\"angle\":{\"min\":90,\"max\":90}}]}";

static int test_pixel_at_orientation(Texture2D sprite)
{
    int ok = vfx_load_json(DOWN) == 0;
    vfx_seek(24);
    ok &= same_rgb(pixel_at(sprite, WIDTH / 2, HEIGHT / 2 + 40), (Color){255, 255, 255, 255}, "partícula abaixo");
    ok &= same_rgb(pixel_at(sprite, WIDTH / 2, HEIGHT / 2 - 40), (Color){24, 24, 32, 255}, "acima só palco");
    return ok;
}

int main(void)
{
    if (!gpu_open("test_particle_draw")) return SKIP_CODE;
    Texture2D sprite = LoadTexture("sprites/teste.png");
    int ok = sprite.id != 0;
    ok &= test_gradient(sprite);
    ok &= test_size(sprite);
    ok &= test_pixel_at_orientation(sprite);
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
