/* Fase 5: fundo do palco. Modos 0 escuro, 1 claro, 2 xadrez; modo fora disso volta ao escuro. Não usa GPU. */
#include <stdio.h>
#include "stage.h"

static int ok = 1;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

int main(void)
{
    check(stage_get_background() == 0, "começa escuro");
    stage_set_background(1);
    check(stage_get_background() == 1, "claro");
    stage_set_background(2);
    check(stage_get_background() == 2, "xadrez");
    stage_set_background(3);
    check(stage_get_background() == 0, "modo 3 não existe: volta ao escuro");
    stage_set_background(-1);
    check(stage_get_background() == 0, "modo negativo volta ao escuro");
    return ok ? 0 : 1;
}
