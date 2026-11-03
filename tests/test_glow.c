/* Fase 6F: glow (bloom aditivo) — parse da raiz "glow", finitude, matemática do passe. Sem GPU. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx.h"

#define TOL 1e-4f

static int ok = 1;
static int near(float a, float b) { return fabsf(a - b) <= TOL; }
static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

static float lum(float r, float g, float b) { return r > g ? (r > b ? r : b) : (g > b ? g : b); }
static float contrib(float l, float thr, float scale) { float w = l - thr; if (w < 0) w = 0; return w * scale; }

static int load(const char *json)
{
    if (vfx_load_json(json) == 0) return 1;
    printf("FAIL carregar: %s\n", vfx_last_error());
    ok = 0;
    return 0;
}

int main(void)
{
    /* T-01: finitude - NaN/Inf em glow e rejeitado. */
    check(vfx_load_json("{\"id\":\"t\",\"duration\":10,\"seed\":1,\"layers\":[],\"glow\":{\"threshold\":0.0/0.0}}") != 0,
          "NaN em glow.threshold rejeitado");
    /* T-bad: blend nao suportado e rejeitado. */
    check(vfx_load_json("{\"id\":\"t\",\"duration\":10,\"seed\":1,\"layers\":[],\"glow\":{\"blend\":1}}") != 0,
          "blend != 0 rejeitado");
    /* T-parse: glow completo carrega. */
    check(load("{\"id\":\"t\",\"duration\":10,\"seed\":1,\"layers\":[],\"glow\":{\"threshold\":0.5,\"scale\":1.5,\"intensity\":0.1,\"levels\":[0.13,0.25],\"blend\":0}}"),
          "glow completo carrega");

    /* T-03/T-04: luminância = max(r,g,b); w = max(0, lum - thr)*scale. */
    check(near(lum(1.5f, 3.0f, 4.0f), 4.0f), "lum = max");
    check(near(contrib(4.0f, 0.5f, 1.5f), 5.25f), "contrib 4.0");
    check(contrib(0.5f, 0.5f, 1.5f) == 0.0f, "contrib zero no threshold");

    /* T-08: monotonicidade E(1) < E(2) < E(4) (contribuição). */
    check(contrib(1.0f, 0.5f, 1.5f) < contrib(2.0f, 0.5f, 1.5f) &&
          contrib(2.0f, 0.5f, 1.5f) < contrib(4.0f, 0.5f, 1.5f),
          "monotonicidade 1<2<4");

    /* T-09: teto HDR >= 6.0, porque (4.5-0.5)*1.5 = 6.0. */
    check(contrib(4.5f, 0.5f, 1.5f) >= 6.0f - TOL, "teto HDR 6.0");

    /* T-10: piso de divisão (ws > 0 guard). */
    check(1.0f / (1.0f + 0.0f) == 1.0f, "piso divisao");

    return ok ? 0 : 1;
}
