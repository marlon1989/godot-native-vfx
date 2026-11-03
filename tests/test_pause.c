/* Fase 4: vfx_pause congela o frame; vfx_play depois de pause continua dele; sem pause, play recomeça do 0.
 * Não usa GPU. */
#include <stdio.h>
#include "vfx.h"

static int expect(int got, int want, const char *where)
{
    if (got == want) return 1;
    printf("FAIL %s: esperado %d, obtido %d\n", where, want, got);
    return 0;
}

static void ticks(int n)
{
    for (int i = 0; i < n; i++) vfx_tick();
}

int main(void)
{
    int ok = expect(vfx_load_json("{\"id\":\"p\",\"duration\":10,\"seed\":1,\"layers\":["
                                  "{\"type\":\"flash\",\"start\":0,\"color\":\"#ffffff\",\"frames\":3}]}"), 0, "carregar");
    vfx_play(1);
    ticks(5);
    ok &= expect(vfx_frame(), 5, "5 ticks tocando");
    vfx_pause();
    ticks(5);
    ok &= expect(vfx_frame(), 5, "pausado: ticks não avançam");
    vfx_play(1);
    ok &= expect(vfx_frame(), 5, "play depois de pause continua do mesmo frame");
    vfx_tick();
    ok &= expect(vfx_frame(), 6, "e volta a avançar");
    vfx_play(1);
    ok &= expect(vfx_frame(), 0, "play sem pause (já tocando) recomeça do 0");
    ticks(6);

    vfx_pause();
    vfx_seek(2);
    vfx_play(1);
    ok &= expect(vfx_frame(), 2, "seek pausado, play continua do frame buscado");

    vfx_play(0);
    ticks(30);
    ok &= expect(vfx_frame(), 10, "sem loop para no fim");
    vfx_play(0);
    ok &= expect(vfx_frame(), 0, "play depois de parar no fim recomeça do 0");
    return ok ? 0 : 1;
}
