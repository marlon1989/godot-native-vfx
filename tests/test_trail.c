/* Fase 5 (etapa B): posição do rastro por quadro, x = vx·t e y = vy·t + ½·g·t², com t = quadro/60.
 * Valores esperados calculados à mão e deslocamento da fita medido offscreen. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx.h"
#include "vfx_trail.h"
#include "harness.h"

static int ok = 1;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

/* Efeito de uma camada de rastro com `extra` nos campos; a camada fica em e->layers[0]. */
static void trail(const char *extra, VfxEffect *e)
{
    char json[600], err[VFX_ERR_LEN];
    snprintf(json, sizeof json, "{\"id\":\"t\",\"duration\":60,\"seed\":1,\"layers\":[{\"type\":\"trail\",%s}]}", extra);
    if (vfx_parse(json, e, err, sizeof err)) printf("FAIL parse: %s\n", err);
}

static int near(Vector2 p, float x, float y)
{
    return fabsf(p.x - x) < 1e-3f && fabsf(p.y - y) < 1e-3f;
}

static void test_position(void)
{
    VfxEffect e;
    /* vx 60 px/s, vy -30 px/s, g 120 px/s². Quadro 30 (0,5 s): x = 30; y = -15 + ½·120·0,25 = 0.
     * Quadro 60 (1 s): x = 60; y = -30 + 60 = 30. */
    trail("\"width\":4,\"duration\":10,\"velocity\":{\"x\":60,\"y\":-30},\"gravity\":120,\"x\":7,\"y\":-3", &e);
    const VfxTrail *t = &e.layers[0].as.trail;
    check(near(vfx_trail_point(t, 30), 30, 0), "quadro 30: x = vx·t, y = vy·t + g·t²/2");
    check(near(vfx_trail_point(t, 60), 60, 30), "quadro 60: gravidade acumula em t²");
    check(near(vfx_trail_point(t, 0), 0, 0), "quadro 0 no centro do palco");
    /* sem velocidade nem gravidade: o ponto fica parado no centro. */
    trail("\"width\":4,\"duration\":10", &e);
    check(near(vfx_trail_point(&e.layers[0].as.trail, 45), 0, 0), "sem velocidade e gravidade: parado");
}

/* Normal da fita: unitária no caso normal; (0, 0) e finita quando o segmento tem comprimento zero ou quase. */
static void test_normal(void)
{
    Vector2 zero = vfx_trail_normal((Vector2){0, 0}, (Vector2){0, 0});
    check(isfinite(zero.x) && isfinite(zero.y) && zero.x == 0 && zero.y == 0,
          "segmento de comprimento zero: normal (0, 0), sem NaN");
    Vector2 tiny = vfx_trail_normal((Vector2){0, 0}, (Vector2){1e-7f, 0});
    check(tiny.x == 0 && tiny.y == 0, "abaixo de 1e-6 px a guarda devolve (0, 0), não (0, 1)");
    Vector2 n = vfx_trail_normal((Vector2){0, 0}, (Vector2){3, 4});
    check(near(n, -0.8f, 0.6f), "normal de (3, 4) é (-0,8; 0,6)");
}

int main(void)
{
    if (!gpu_open("test_trail")) return SKIP_CODE;
    int rendered = test_position_2d(TRAIL_2D, ",\"x\":0,\"y\":0");
    CloseWindow();
    if (!rendered) return 1;
    test_position();
    test_normal();
    return ok ? 0 : 1;
}
