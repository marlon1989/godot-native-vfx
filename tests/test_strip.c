#include <string.h>
#include "harness.h"
#include "vfx_layer.h"
#include "vfx_particles.h"

#define EVERY 12

static const char *EFFECT_A =
    "{\"id\":\"s\",\"duration\":48,\"seed\":%d,\"layers\":["
    "{\"type\":\"particles\",\"burst\":40,\"life\":{\"min\":20,\"max\":40},"
    "\"speed\":{\"min\":40,\"max\":120},\"scale\":{\"min\":1,\"max\":2},"
    "\"color\":{\"gradient\":[[0,\"#ffffff\"],[1,\"#ff6a00\"]]}}]}";

static unsigned char copy[1 << 20];
static unsigned char explicit_ref[1 << 20];
static int explicit_n;

static const char *LONG_EFFECT =
    "{\"id\":\"s\",\"duration\":480,\"seed\":1,\"layers\":["
    "{\"type\":\"particles\",\"burst\":40,\"life\":{\"min\":20,\"max\":40},"
    "\"speed\":{\"min\":40,\"max\":120},\"scale\":{\"min\":1,\"max\":2},"
    "\"color\":{\"gradient\":[[0,\"#ffffff\"],[1,\"#ff6a00\"]]}}]}";

typedef struct { int frame, count; unsigned int hash; } SimSnap;

static unsigned int fnv1a(unsigned int h, const void *data, size_t n)
{
    const unsigned char *b = data;
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}

static SimSnap sim_snap(void)
{
    const VfxSim *s = vfx_layer_sim(0);
    SimSnap r = {vfx_frame(), -1, 0};
    if (!s) return r;
    r.count = s->count;
    r.hash = fnv1a(2166136261u, &s->count, sizeof s->count);
    if (s->count > 0 && s->count <= VFX_MAX_PARTICLES) r.hash = fnv1a(r.hash, s->p, (size_t)s->count * sizeof s->p[0]);
    return r;
}

static int load_seed(int seed)
{
    char json[600];
    snprintf(json, sizeof json, EFFECT_A, seed);
    return vfx_load_json(json) == 0;
}

static int capture(void)
{
    int n = vfx_capture_strip(EVERY, 0);
    if (n > 0 && n <= (int)sizeof copy) memcpy(copy, vfx_strip_png(), (size_t)n);
    return n;
}

static int be32(const unsigned char *p, int at)
{
    return (p[at] << 24) | (p[at + 1] << 16) | (p[at + 2] << 8) | p[at + 3];
}

static int png_width(const unsigned char *p)
{
    return be32(p, 16);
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

static int check_same(const unsigned char *ref, int n, const char *what)
{
    int m = capture();
    if (m == n && memcmp(ref, copy, (size_t)n) == 0) return 1;
    printf("FAIL %s (esperado %d bytes, obtido %d bytes)\n", what, n, m);
    return 0;
}

static int test_determinism(Texture2D sprite)
{
    static unsigned char first[1 << 20];
    int ok = load_seed(1);
    vfx_play(1);
    ticks(5);
    center_pixel(sprite);
    int a = capture();
    if (!ck(a > 0 && a <= (int)sizeof first, "captura falhou")) return 0;
    memcpy(first, copy, (size_t)a);
    ok &= ck(a == explicit_n && memcmp(first, explicit_ref, (size_t)a) == 0, "alvo explicito difere do legado");
    ok &= check_same(first, a, "duas capturas diferem");
    ok &= ck(png_width(first) == 4 * WIDTH, "largura = 4 quadros");
    ok &= ck(has_opaque_pixel(first, a), "tira vazia");
    ok &= ck(vfx_frame() == 5, "frame não restaurado");
    vfx_tick();
    ok &= ck(vfx_frame() == 6, "reprodução não restaurada");
    ok &= load_seed(2);
    ok &= ck(!same_as(first, a), "seed diferente, mesmos bytes");
    ok &= load_seed(1);
    ok &= check_same(first, a, "seed 1 de novo difere da primeira captura");
    return ok;
}

static int test_limits(void)
{
    int ok = ck(strip_not_flipped(), "tira de cabeça para baixo ou vazia");
    ok &= ck(vfx_load_json(HUGE_EFFECT) == 0, "carregar efeito enorme");
    ok &= ck(vfx_capture_strip(1, 0) == 0, "tira gigante deve ser recusada");
    ok &= ck(vfx_capture_strip_with((VfxTarget){(Texture2D){0}, 1 << 30, 1 << 30}, 1, 0) == 0,
             "dimensoes enormes sem overflow devem ser recusadas");
    return ok;
}

static Color strip_pixel(int on_stage, int x, int y)
{
    int n = vfx_capture_strip(24, on_stage);
    if (n <= 0) return (Color){0, 0, 0, 0};
    Image img = LoadImageFromMemory(".png", vfx_strip_png(), n);
    Color c = GetImageColor(img, x, y);
    UnloadImage(img);
    return c;
}

static int test_on_stage(void)
{
    int ok = ck(vfx_load_json(DOWN) == 0, "carregar efeito");
    Color corner = strip_pixel(1, 5, 5), center = strip_pixel(1, WIDTH + WIDTH / 2, HEIGHT / 2);
    ok &= same_rgb(corner, (Color){24, 24, 32, 255}, "canto: palco escuro") && ck(corner.a == 255, "palco opaco");
    ok &= same_rgb(center, (Color){255, 140, 0, 255}, "quadro 1, centro: sprite do palco (as partículas já desceram 40 px)");
    return ok && ck(strip_pixel(0, 5, 5).a == 0, "sem palco o canto continua vazio");
}

static int test_explicit_target_before_draw(Texture2D sprite)
{
    int ok = load_seed(1);
    vfx_play(1);
    ticks(5);
    ok &= ck(vfx_capture_strip(EVERY, 0) == 0, "sem vfx_draw previo deve retornar 0");
    ok &= ck(vfx_capture_frames("0", 0) == 0, "lista sem vfx_draw previo deve retornar 0");
    ok &= ck(vfx_capture_strip_with((VfxTarget){sprite, 0, HEIGHT}, EVERY, 0) == 0, "largura 0 deve falhar");
    ok &= ck(vfx_capture_strip_with((VfxTarget){sprite, WIDTH, 0}, EVERY, 0) == 0, "altura 0 deve falhar");
    int n = vfx_capture_strip_with((VfxTarget){sprite, WIDTH, HEIGHT}, EVERY, 0);
    ok &= ck(n > 0 && n <= (int)sizeof explicit_ref, "captura com alvo explicito falhou");
    if (n > 0 && n <= (int)sizeof explicit_ref) {
        memcpy(explicit_ref, vfx_strip_png(), (size_t)n);
        explicit_n = n;
        ok &= ck(png_width(explicit_ref) == 4 * WIDTH && has_opaque_pixel(explicit_ref, n), "tira explicita invalida");
    }
    ok &= ck(vfx_load_json(DOWN) == 0, "carregar efeito DOWN");
    int m = vfx_capture_strip_with((VfxTarget){sprite, WIDTH, HEIGHT}, 24, 1);
    ok &= ck(m > 0, "captura com palco explicito falhou");
    if (m > 0) {
        Image img = LoadImageFromMemory(".png", vfx_strip_png(), m);
        ok &= same_rgb(GetImageColor(img, WIDTH + WIDTH / 2, HEIGHT / 2), (Color){255, 140, 0, 255},
                       "alvo explicito desenhou sprite no palco antes de vfx_draw");
        UnloadImage(img);
    }
    return ok;
}

static int test_linear_steps(Texture2D sprite)
{
    int ok = ck(vfx_load_json(LONG_EFFECT) == 0, "carregar efeito longo");
    vfx_seek(5);
    SimSnap before = sim_snap();
    long long s0 = vfx_sim_steps();
    int n = vfx_capture_strip_with((VfxTarget){sprite, 64, 36}, 12, 0);
    long long steps = vfx_sim_steps() - s0;
    SimSnap after = sim_snap();
    ok &= ck(n > 0 && png_width(vfx_strip_png()) == 40 * 64, "tira longa invalida");
    if (steps != 475) printf("FAIL custo nao linear: %lld passos (esperado 475)\n", steps);
    ok &= steps == 475;
    ok &= ck(vfx_frame() == 5 && after.count == before.count && after.hash == before.hash,
             "estado nao restaurado apos tira longa");
    return ok;
}

static int test_invalid_csv(void)
{
    const char *invalid[] = {NULL, "", ",0", "0,,12", "0,12,", "5,5", "10,2", "-1",
                             "+1", "0, 1", "a", "48", "999", "99999999999999999999"};
    const unsigned char *png = vfx_strip_png();
    long long steps = vfx_sim_steps();
    for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; i++) {
        if (!ck(vfx_capture_frames(invalid[i], 0) == 0, invalid[i] ? invalid[i] : "CSV nulo")) return 0;
    }
    return ck(vfx_strip_png() == png && vfx_sim_steps() == steps && vfx_frame() == 5,
              "CSV invalido alterou a captura ou a simulacao");
}

static int test_capture_frames(Texture2D sprite)
{
    const char *flash = "{\"id\":\"f\",\"duration\":48,\"seed\":1,\"layers\":["
                        "{\"type\":\"flash\",\"start\":15,\"frames\":2,\"intensity\":1,\"color\":\"#ffffff\"}]}";
    if (!ck(vfx_load_json(flash) == 0, "carregar flash")) return 0;
    vfx_seek(5);
    vfx_draw(sprite, WIDTH, HEIGHT);
    int n = vfx_capture_frames("0,12,15,24", 0);
    if (!ck(n > 0, "captura por lista falhou")) return 0;
    Image img = LoadImageFromMemory(".png", vfx_strip_png(), n);
    int ok = ck(img.width == 4 * WIDTH && img.height == HEIGHT, "dimensoes da tira por lista");
    for (int i = 0; ok && i < 4; i++) {
        Color center = GetImageColor(img, i * WIDTH + WIDTH / 2, HEIGHT / 2);
        ok = ck((center.r > 0) == (i == 2), "flash visivel apenas no quadro 15");
    }
    UnloadImage(img);
    return ok && test_invalid_csv();
}

int main(void)
{
    if (!gpu_open("test_strip")) return SKIP_CODE;
    Texture2D sprite = LoadTexture("sprites/teste.png");
    int ok = sprite.id != 0 && test_explicit_target_before_draw(sprite) &&
             test_determinism(sprite) && test_limits() && test_on_stage() &&
             test_linear_steps(sprite) && test_capture_frames(sprite);
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
