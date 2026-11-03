/* Fase 2: xorshift32 (13, 17, 5) e semente por camada. Não usa GPU. */
#include <stdio.h>
#include "vfx_particles.h"

static int ok = 1;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

int main(void)
{
    /* Referência externa (xorshift32 de Marsaglia com seed 1), não calculada por vfx_rng_next. */
    unsigned int s = 1;
    check(vfx_rng_next(&s) == 270369u, "1a saída da seed 1");
    check(vfx_rng_next(&s) == 67634689u, "2a saída da seed 1");
    check(vfx_rng_next(&s) == 2647435461u, "3a saída da seed 1");

    check(vfx_layer_seed(0, 0) != 0, "seed 0 não vira estado 0");
    check(vfx_layer_seed(0xFFFFFFFFu, 0) != 0, "seed máxima não vira estado 0");
    check(vfx_layer_seed(7, 0) != vfx_layer_seed(7, 1), "camadas diferentes, seeds diferentes");
    check(vfx_layer_seed(7, 1) != vfx_layer_seed(8, 1), "efeitos diferentes, seeds diferentes");
    check(vfx_layer_seed(7, 2) == vfx_layer_seed(7, 2), "mesma entrada, mesma seed");

    s = vfx_layer_seed(0, 0);
    for (int i = 0; i < 100; i++) check(vfx_rng_next(&s) != 0, "xorshift não trava em 0");
    return ok ? 0 : 1;
}
