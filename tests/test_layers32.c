
#include <stdio.h>
#include <string.h>
#include "harness.h"
#include "vfx_particles.h"

#define N 32
#define EVERY 12

static int ok = 1;
static void check(int cond, const char *what)
{
    if (!cond) {
        ok = 0;
        printf("FAIL %s\n", what);
    }
}

static char json[1 << 16];

static void monta_32(void)
{
    int len = snprintf(json, sizeof json, "{\"id\":\"n\",\"duration\":60,\"seed\":3,\"layers\":[");
    for (int i = 0; i < N; i++) {
        const char *cor = i == N - 1 ? "\"color\":{\"gradient\":[[0,\"#ff0000\"],[1,\"#ff0000\"]]}," : "";
        len += snprintf(json + len, sizeof json - (size_t)len,
                        "%s{\"type\":\"particles\",\"start\":0,%s\"burst\":1,\"life\":{\"min\":100,\"max\":100},"
                        "\"speed\":{\"min\":0,\"max\":0}}", i ? "," : "", cor);
    }
    snprintf(json + len, sizeof json - (size_t)len, "]}");
}

static void test_32_layers(Texture2D sprite)
{
    Color c;
    monta_32();
    check(vfx_load_json(json) == 0, "T-09 32 camadas carregam");
    vfx_seek(1);
    for (int i = 0; i < N; i++) {
        const VfxSim *s = vfx_layer_sim(i);
        check(s && s->count == 1, "T-09 cada uma das 32 camadas simula");
    }
    c = center_pixel(sprite);
    check(c.r == 255 && c.g == 0 && c.b == 0, "T-09 a camada 31 desenha por cima");
}

static unsigned char tira_a[1 << 20], tira_b[1 << 20];

static int captura(const char *texto, unsigned char *dest, Texture2D sprite)
{
    RenderTexture2D rt = LoadRenderTexture(WIDTH, HEIGHT);
    int n;
    check(vfx_load_json(texto) == 0, "T-08 carga");
    BeginTextureMode(rt);
    stage_draw(sprite, WIDTH, HEIGHT);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    n = vfx_capture_strip(EVERY, 0);
    if (n > 0 && n <= (int)sizeof tira_a) memcpy(dest, vfx_strip_png(), (size_t)n);
    UnloadRenderTexture(rt);
    return n;
}

static void test_append_keeps_prefix(Texture2D sprite)
{
    static const char *A =
        "{\"id\":\"a\",\"duration\":48,\"seed\":5,\"layers\":["
        "{\"type\":\"particles\",\"start\":0,\"burst\":3,\"life\":{\"min\":100,\"max\":100},\"speed\":{\"min\":0,\"max\":0}},"
        "{\"type\":\"particles\",\"start\":0,\"burst\":2,\"life\":{\"min\":50,\"max\":50},\"speed\":{\"min\":10,\"max\":30}}]}";
    static const char *B =
        "{\"id\":\"a\",\"duration\":48,\"seed\":5,\"layers\":["
        "{\"type\":\"particles\",\"start\":0,\"burst\":3,\"life\":{\"min\":100,\"max\":100},\"speed\":{\"min\":0,\"max\":0}},"
        "{\"type\":\"particles\",\"start\":0,\"burst\":2,\"life\":{\"min\":50,\"max\":50},\"speed\":{\"min\":10,\"max\":30}},"
        "{\"type\":\"particles\",\"start\":48,\"burst\":5,\"life\":{\"min\":20,\"max\":20}}]}";
    int na = captura(A, tira_a, sprite), nb = captura(B, tira_b, sprite);
    check(na > 0 && na == nb, "T-08 mesmo tamanho de tira");
    check(na > 0 && memcmp(tira_a, tira_b, (size_t)na) == 0, "T-08 tira idêntica byte a byte");
    check(vfx_load_json(B) == 0, "T-08 carga de B");
    vfx_seek(30);
    check(vfx_layer_sim(0)->count == 3 && vfx_layer_sim(1)->count == 2, "T-08 prefixo com o mesmo estado");
}

_Static_assert(VFX_MAX_LAYERS == 32, "Fase 6G: VFX_MAX_LAYERS é 32 (C-13)");

static void test_effect_size(void)
{
    size_t n = sizeof(VfxEffect);
    check(n >= 200000 && n <= 220000, "T-10 sizeof(VfxEffect) na faixa medida com 32 camadas");
}

int main(void)
{
    test_effect_size();
    if (!gpu_open("layers32")) return ok ? SKIP_CODE : 1;
    Texture2D sprite = LoadTexture("sprites/teste.png");
    test_32_layers(sprite);
    test_append_keeps_prefix(sprite);
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
