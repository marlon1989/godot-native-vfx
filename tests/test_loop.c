#include <stdio.h>
#include <string.h>
#include "vfx.h"
#include "vfx_particles3d.h"

static const char *EFFECT =
    "{\"id\":\"l\",\"duration\":10,\"seed\":1,\"layers\":["
    "{\"type\":\"flash\",\"start\":0,\"color\":\"#ffffff\",\"frames\":3}]}";

static int expect(int got, int want, const char *where)
{
    if (got == want) return 1;
    printf("FAIL %s: esperado %d, obtido %d\n", where, want, got);
    return 0;
}

static int test_prewarmed_loop(void)
{
    static const char json[] =
        "{\"id\":\"loop\",\"duration\":90,\"seed\":9031,\"layers\":["
        "{\"type\":\"particles3d\",\"amount\":42,\"life\":45,\"prewarm\":45,"
        "\"life_random\":0.2,\"randomness\":0.15,\"emission\":{\"shape\":\"box\"}},"
        "{\"type\":\"particles3d\",\"amount\":1,\"life\":45,\"prewarm\":45,\"one_shot\":true}]}";
    if (vfx_load_json(json)) return 0;
    vfx_play(1);
    const VfxSim3d *s = vfx_layer_sim3d(0);
    VfxP3d start[42];
    int count = s->count;
    memcpy(start, s->p, count * sizeof *start);
    vfx_seek(45);
    int ok = expect(s->count != count || memcmp(start, s->p, count * sizeof *start) != 0, 1, "dois ciclos distintos");
    vfx_seek(89);
    vfx_tick();
    ok &= expect(vfx_frame(), 0, "volta do emissor");
    ok &= expect(s->count == count && !memcmp(start, s->p, count * sizeof *start), 1, "volta igual à busca");
    vfx_seek(90);
    ok &= expect(s->count == count && !memcmp(start, s->p, count * sizeof *start), 1, "continuidade em 89 → 0");
    ok &= expect(vfx_layer_sim3d(1)->count, 0, "one_shot não renasce");
    return ok;
}

int main(void)
{
    int ok = expect(vfx_load_json(EFFECT), 0, "carregar");
    ok &= expect(vfx_last_error()[0], '\0', "erro vazio após load ok");
    vfx_play(1);
    for (int i = 0; i < 9; i++) vfx_tick();
    ok &= expect(vfx_frame(), 9, "9 ticks");
    vfx_tick();
    ok &= expect(vfx_frame(), 0, "10 ticks voltam a 0");
    vfx_tick();
    ok &= expect(vfx_frame(), 1, "11 ticks");

    vfx_play(0);
    for (int i = 0; i < 30; i++) vfx_tick();
    ok &= expect(vfx_frame(), 10, "sem loop para em duration");

    ok &= expect(vfx_load_json("{\n\"id\":") != 0, 1, "load inválido falha");
    ok &= expect(strstr(vfx_last_error(), "linha") != NULL, 1, "erro cita a linha");
    vfx_play(1);
    for (int i = 0; i < 9; i++) vfx_tick();
    ok &= expect(vfx_frame(), 9, "efeito antigo mantido (9 ticks sem wrap)");
    vfx_tick();
    ok &= expect(vfx_frame(), 0, "efeito antigo mantido (wrap em 10)");
    return ok && test_prewarmed_loop() ? 0 : 1;
}
