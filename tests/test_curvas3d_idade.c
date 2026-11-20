#include <math.h>
#include <stdio.h>
#include "vfx.h"
#include "vfx_particles3d.h"

#define TOL 1e-5f

static int ok = 1;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

static int near(float a, float b, float tol) { return fabsf(a - b) <= tol; }

static int load(const char *camada)
{
    char json[2048];
    snprintf(json, sizeof json, "{\"id\":\"t\",\"duration\":100,\"seed\":1,\"layers\":[%s]}", camada);
    if (vfx_load_json(json) == 0) return 1;
    printf("FAIL carregar: %s\n", vfx_last_error());
    ok = 0;
    return 0;
}

static const VfxSim3d *sim0(void) { return vfx_layer_sim3d(0); }

static void test_rampa_quatro_canais(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":64,\"speed\":{\"min\":0,\"max\":0},"
                         "\"gravity\":[0,0,0],\"color\":[1,1,1,1],"
                         "\"color_ramp\":[[0,\"#00fc00fc\"],[1,\"#fc00fc00\"]]}";
    const float f = (32.0f - 0.5f) / 255.0f * 63.0f - 7.0f;
    if (!load(CAMADA)) return;
    vfx_seek(8);
    check(near(sim0()->p[0].rgba[0], (28.0f + 4.0f * f) / 255.0f, TOL), "rampa 4 canais: R interpola");
    check(near(sim0()->p[0].rgba[1], (224.0f - 4.0f * f) / 255.0f, TOL), "rampa 4 canais: G interpola");
    check(near(sim0()->p[0].rgba[2], (28.0f + 4.0f * f) / 255.0f, TOL), "rampa 4 canais: B interpola");
    check(near(sim0()->p[0].rgba[3], (224.0f - 4.0f * f) / 255.0f, TOL), "rampa 4 canais: A interpola");
}

static void test_curve_xyz_idade(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":64,\"speed\":{\"min\":0,\"max\":0},"
                         "\"scale\":{\"min\":1,\"max\":1,\"curve_xyz\":[[[0,1],[1,1]],[[0,0],[1,1]],[[0,0],[1,2]]]}}";
    if (!load(CAMADA)) return;
    vfx_seek(8);
    check(near(sim0()->p[0].size[0], 1.0f, TOL), "curve_xyz idade: x plano");
    check(near(sim0()->p[0].size[1], 31.5f / 255.0f, TOL), "curve_xyz idade: y interpolado");
    check(near(sim0()->p[0].size[2], 2.0f * 31.5f / 255.0f, TOL), "curve_xyz idade: z interpolado");
}

int main(void)
{
    test_rampa_quatro_canais();
    test_curve_xyz_idade();
    return ok ? 0 : 1;
}
