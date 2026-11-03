/* Fase 2: curva e gradiente viram 64 amostras ao carregar. Valores calculados à mão. Não usa GPU. */
#include <math.h>
#include <stdio.h>
#include "vfx_particles.h"

static int ok = 1;

static void near(float got, float want, const char *what)
{
    if (fabsf(got - want) <= 1e-4f) return;
    printf("FAIL %s: esperado %f, obtido %f\n", what, want, got);
    ok = 0;
}

static void is(int got, int want, const char *what)
{
    if (got == want) return;
    printf("FAIL %s: esperado %d, obtido %d\n", what, want, got);
    ok = 0;
}

/* Efeito com uma camada de partículas e os trechos extras (curva, cor) em `extra`. */
static int load(const char *extra, VfxEffect *e)
{
    char json[600], err[VFX_ERR_LEN];
    snprintf(json, sizeof json, "{\"id\":\"c\",\"duration\":10,\"seed\":1,\"layers\":["
             "{\"type\":\"particles\",\"life\":{\"min\":5,\"max\":5},%s}]}", extra);
    int rc = vfx_parse(json, e, err, sizeof err);
    if (rc) printf("FAIL parse: %s\n", err);
    return rc;
}

static int test_curves(void)
{
    VfxEffect e;
    if (load("\"scale\":{\"min\":1,\"max\":1,\"curve\":[[0,1],[1,0]]}", &e)) return 1;
    const VfxParam *s = &e.layers[0].as.particles.scale;
    is(s->has_curve, 1, "has_curve");
    near(s->curve[0], 1.0f, "[[0,1],[1,0]] amostra 0");
    near(s->curve[63], 0.0f, "[[0,1],[1,0]] amostra 63");
    near(s->curve[21], 2.0f / 3.0f, "[[0,1],[1,0]] amostra 21 (t = 1/3)");

    /* Valores fixos fora dos pontos: t < 0,25 -> 1; t > 0,75 -> 0,5; amostra 32 (t = 32/63) = 0,742063. */
    if (load("\"scale\":{\"min\":1,\"max\":1,\"curve\":[[0.25,1],[0.75,0.5]]}", &e)) return 1;
    s = &e.layers[0].as.particles.scale;
    near(s->curve[0], 1.0f, "pontas: antes do 1o ponto");
    near(s->curve[63], 0.5f, "pontas: depois do último ponto");
    near(s->curve[32], 0.742063f, "meio do trecho");

    if (load("\"scale\":{\"min\":1,\"max\":1,\"curve\":[[0.5,2]]}", &e)) return 1;
    near(e.layers[0].as.particles.scale.curve[0], 2.0f, "1 ponto: constante (início)");
    near(e.layers[0].as.particles.scale.curve[63], 2.0f, "1 ponto: constante (fim)");

    return 0;
}

static int test_defaults_and_gradient(void)
{
    VfxEffect e;
    if (load("\"speed\":{\"min\":1,\"max\":1}", &e)) return 1;
    is(e.layers[0].as.particles.speed.has_curve, 0, "sem curva");
    is(e.layers[0].as.particles.color.has_gradient, 0, "sem gradiente");

    if (load("\"color\":{\"gradient\":[[0,\"#ff000000\"],[1,\"#ff0000ff\"]]}", &e)) return 1;
    const VfxGradient *g = &e.layers[0].as.particles.color;
    is(g->has_gradient, 1, "has_gradient");
    is(g->samples[0].a, 0, "gradiente amostra 0: alfa");
    is(g->samples[21].a, 85, "gradiente amostra 21: alfa 255*21/63");
    is(g->samples[63].a, 255, "gradiente amostra 63: alfa");
    is(g->samples[21].r, 255, "gradiente: vermelho constante");
    is(g->samples[21].g, 0, "gradiente: verde constante");
    return 0;
}

int main(void)
{
    if (test_curves() || test_defaults_and_gradient()) return 1;
    return ok ? 0 : 1;
}
