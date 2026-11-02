/* Fase 1: o efeito repete após `duration` frames; sem loop, para no fim. Não usa GPU. */
#include <stdio.h>
#include <string.h>
#include "vfx.h"

static const char *EFFECT =
    "{\"id\":\"l\",\"duration\":10,\"seed\":1,\"layers\":["
    "{\"type\":\"flash\",\"start\":0,\"color\":\"#ffffff\",\"frames\":3}]}";

static int expect(int got, int want, const char *where)
{
    if (got == want) return 1;
    printf("FAIL %s: esperado %d, obtido %d\n", where, want, got);
    return 0;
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

    /* JSON inválido: erro com linha e efeito antigo (duration 10) continua valendo. */
    ok &= expect(vfx_load_json("{\n\"id\":") != 0, 1, "load inválido falha");
    ok &= expect(strstr(vfx_last_error(), "linha") != NULL, 1, "erro cita a linha");
    vfx_play(1);
    for (int i = 0; i < 9; i++) vfx_tick();
    ok &= expect(vfx_frame(), 9, "efeito antigo mantido (9 ticks sem wrap)");
    vfx_tick();
    ok &= expect(vfx_frame(), 0, "efeito antigo mantido (wrap em 10)");
    return ok ? 0 : 1;
}
