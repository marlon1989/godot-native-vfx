/* Fase 2: gradiente e curva de scale mudam o desenho (palco laranja 255,140,0 ao fundo). */
#include "harness.h"

/* Uma partícula parada no centro, life 20, scale 1 (lado base 8 px). */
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
    /* frame 19: t = 0,95 -> amostra 60 -> r = 255*(1-60/63) = 12, b = 255*60/63 = 243. */
    vfx_seek(19);
    ok &= same_rgb(center_pixel(sprite), (Color){12, 0, 243, 255}, "gradiente t=0,95: quase azul");
    return ok;
}

static int test_size(Texture2D sprite)
{
    int ok = vfx_load_json(SIZE) == 0;
    Color white = {255, 255, 255, 255}, stage = {255, 140, 0, 255};
    vfx_seek(0); /* lado 8: cobre x de 316 a 323 */
    ok &= same_rgb(pixel_at(sprite, WIDTH / 2 + 3, HEIGHT / 2), white, "scale t=0: lado 8 cobre +3 px");
    vfx_seek(10); /* curva 0,49 -> lado 3,9: +3 px já é palco, o centro continua branco */
    ok &= same_rgb(pixel_at(sprite, WIDTH / 2 + 3, HEIGHT / 2), stage, "scale t=0,5: +3 px é palco");
    ok &= same_rgb(center_pixel(sprite), white, "scale t=0,5: centro branco");
    return ok;
}

int main(void)
{
    if (!gpu_open("test_particle_draw")) return SKIP_CODE;
    Texture2D sprite = LoadTexture("sprites/teste.png");
    int ok = sprite.id != 0;
    ok &= test_gradient(sprite);
    ok &= test_size(sprite);
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
