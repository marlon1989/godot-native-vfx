/* Fase 2: a tira de PNG é determinística (mesma seed = mesmos bytes) e tem um quadro por captura. */
#include <string.h>
#include "harness.h"

#define EVERY 12

static const char *EFFECT_A =
    "{\"id\":\"s\",\"duration\":48,\"seed\":%d,\"layers\":["
    "{\"type\":\"particles\",\"burst\":40,\"life\":{\"min\":20,\"max\":40},"
    "\"speed\":{\"min\":40,\"max\":120},\"scale\":{\"min\":1,\"max\":2},"
    "\"color\":{\"gradient\":[[0,\"#ffffff\"],[1,\"#ff6a00\"]]}}]}";

static unsigned char copy[1 << 20];

static int load_seed(int seed)
{
    char json[600];
    snprintf(json, sizeof json, EFFECT_A, seed);
    return vfx_load_json(json) == 0;
}

/* Captura e guarda uma cópia dos bytes; devolve o tamanho. */
static int capture(void)
{
    int n = vfx_capture_strip(EVERY, 0);
    if (n > 0 && n <= (int)sizeof copy) memcpy(copy, vfx_strip_png(), (size_t)n);
    return n;
}

/* Largura no cabeçalho IHDR do PNG (bytes 16..19, big-endian). */
static int png_width(const unsigned char *p)
{
    return (p[16] << 24) | (p[17] << 16) | (p[18] << 8) | p[19];
}

static int has_opaque_pixel(const unsigned char *png, int n)
{
    Image img = LoadImageFromMemory(".png", png, n);
    int found = 0;
    for (int x = 0; x < img.width && !found; x++)
        for (int y = 0; y < img.height && !found; y++) found = GetImageColor(img, x, y).a > 0;
    UnloadImage(img);
    return found;
}

/* Partículas descendo (angle 90, y para baixo): no quadro 24 ficam 40 px abaixo do centro da tela. */
static const char *DOWN =
    "{\"id\":\"d\",\"duration\":48,\"seed\":1,\"layers\":["
    "{\"type\":\"particles\",\"burst\":5,\"life\":{\"min\":100,\"max\":100},"
    "\"speed\":{\"min\":100,\"max\":100},\"angle\":{\"min\":90,\"max\":90}}]}";

static int strip_not_flipped(void)
{
    if (vfx_load_json(DOWN) != 0) return 0;
    int n = vfx_capture_strip(24, 0);
    if (n <= 0) return 0;
    Image img = LoadImageFromMemory(".png", vfx_strip_png(), n);
    int below = GetImageColor(img, WIDTH + WIDTH / 2, HEIGHT / 2 + 40).a > 0;
    int above = GetImageColor(img, WIDTH + WIDTH / 2, HEIGHT / 2 - 40).a > 0;
    UnloadImage(img);
    return below && !above;
}

/* Duração absurda: o tamanho da tira estouraria int; a captura deve recusar (0). */
static const char *HUGE_EFFECT =
    "{\"id\":\"h\",\"duration\":1000000000,\"seed\":1,\"layers\":["
    "{\"type\":\"particles\",\"burst\":1,\"life\":{\"min\":5,\"max\":5}}]}";

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

static int same_as(const unsigned char *ref, int n)
{
    return capture() == n && memcmp(ref, copy, (size_t)n) == 0;
}

/* Mesma seed = mesmos bytes (também depois de outra seed); seed diferente = bytes diferentes. */
static int test_determinism(Texture2D sprite)
{
    static unsigned char first[1 << 20];
    int ok = load_seed(1);
    vfx_play(1);
    ticks(5);
    center_pixel(sprite); /* um vfx_draw: informa o tamanho do alvo */
    int a = capture();
    if (!ck(a > 0 && a <= (int)sizeof first, "captura falhou")) return 0;
    memcpy(first, copy, (size_t)a);
    ok &= ck(same_as(first, a), "duas capturas diferem");
    ok &= ck(png_width(first) == 4 * WIDTH, "largura = 4 quadros");
    ok &= ck(has_opaque_pixel(first, a), "tira vazia");
    ok &= ck(vfx_frame() == 5, "frame não restaurado");
    vfx_tick();
    ok &= ck(vfx_frame() == 6, "reprodução não restaurada");
    ok &= load_seed(2);
    ok &= ck(!same_as(first, a), "seed diferente, mesmos bytes");
    ok &= load_seed(1);
    ok &= ck(same_as(first, a), "seed 1 de novo difere da primeira captura");
    return ok;
}

static int test_limits(void)
{
    int ok = ck(strip_not_flipped(), "tira de cabeça para baixo ou vazia");
    ok &= ck(vfx_load_json(HUGE_EFFECT) == 0, "carregar efeito enorme");
    ok &= ck(vfx_capture_strip(1, 0) == 0, "tira gigante deve ser recusada");
    return ok;
}

/* Pixel (x, y) da tira capturada de 24 em 24 frames, sobre o palco ou não. */
static Color strip_pixel(int on_stage, int x, int y)
{
    int n = vfx_capture_strip(24, on_stage);
    if (n <= 0) return (Color){0, 0, 0, 0};
    Image img = LoadImageFromMemory(".png", vfx_strip_png(), n);
    Color c = GetImageColor(img, x, y);
    UnloadImage(img);
    return c;
}

/* Sobre o palco (escuro, com o sprite laranja no centro) a tira é o que o editor mostra; sem ele, o canto é vazio. */
static int test_on_stage(void)
{
    int ok = ck(vfx_load_json(DOWN) == 0, "carregar efeito");
    Color corner = strip_pixel(1, 5, 5), center = strip_pixel(1, WIDTH + WIDTH / 2, HEIGHT / 2);
    ok &= same_rgb(corner, (Color){24, 24, 32, 255}, "canto: palco escuro") && ck(corner.a == 255, "palco opaco");
    ok &= same_rgb(center, (Color){255, 140, 0, 255}, "quadro 1, centro: sprite do palco (as partículas já desceram 40 px)");
    return ok && ck(strip_pixel(0, 5, 5).a == 0, "sem palco o canto continua vazio");
}

int main(void)
{
    if (!gpu_open("test_strip")) return SKIP_CODE;
    Texture2D sprite = LoadTexture("sprites/teste.png");
    int ok = sprite.id != 0 && test_determinism(sprite) && test_limits() && test_on_stage();
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
