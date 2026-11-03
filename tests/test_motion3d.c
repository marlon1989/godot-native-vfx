/* Fase 6E: movimento do efeito (raiz "motion") nas partículas 3D. O emissor anda 6 m/s em x; passo de 1/60 s.
 * Sem GPU. Os valores esperados são contas à mão: em 60 quadros o emissor anda 6, em 50 quadros anda 5. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx.h"
#include "vfx_particles3d.h"

#define TOL 1e-4f /* tolerância de float para posições e velocidades */

static int ok = 1;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

static int near(float a, float b) { return fabsf(a - b) <= TOL; }

/* Efeito de duração 100 com velocity [6,0,0] na raiz e a camada dada. Erro de carga é falha do teste. */
static int load(const char *camada)
{
    char json[1024];
    snprintf(json, sizeof json,
             "{\"id\":\"t\",\"duration\":100,\"seed\":1,\"motion\":{\"velocity\":[6,0,0]},\"layers\":[%s]}", camada);
    if (vfx_load_json(json) == 0) return 1;
    printf("FAIL carregar: %s\n", vfx_last_error());
    ok = 0;
    return 0;
}

/* Duas partículas paradas e sem gravidade: a primeira nasce no quadro 0 e a segunda no 50 (explosiveness 0). */
static const char *LOCAL =
    "{\"type\":\"particles3d\",\"life\":100,\"amount\":2,\"explosiveness\":0,\"local_coords\":true,"
    "\"speed\":{\"min\":0,\"max\":0},\"gravity\":[0,0,0]}";
static const char *MUNDO =
    "{\"type\":\"particles3d\",\"life\":100,\"amount\":2,\"explosiveness\":0,\"local_coords\":false,"
    "\"speed\":{\"min\":0,\"max\":0},\"gravity\":[0,0,0]}";

/* local_coords: as duas acompanham o emissor. No quadro 60, a de 0 e a de 50 estão em x = 6. */
static void test_local(void)
{
    const VfxSim3d *s;
    if (!load(LOCAL)) return;
    vfx_seek(60);
    s = vfx_layer_sim3d(0);
    check(s->count == 2, "local: duas partículas no quadro 60");
    check(near(s->p[0].pos[0], 6.0f) && near(s->p[1].pos[0], 6.0f), "local_coords: x = 6 nas duas");
    check(near(s->p[0].pos[1], 0.0f) && near(s->p[0].pos[2], 0.0f), "local_coords: y e z continuam 0");
}

/* Sem local_coords: a de 0 fica em x = 0 (ficou para trás); a de 50 nasceu em x = 5 e fica lá. */
static void test_mundo(void)
{
    const VfxSim3d *s;
    if (!load(MUNDO)) return;
    vfx_seek(60);
    s = vfx_layer_sim3d(0);
    check(s->count == 2, "mundo: duas partículas no quadro 60");
    check(near(s->p[0].pos[0], 0.0f), "sem local_coords: a de 0 fica em x = 0");
    check(near(s->p[1].pos[0], 5.0f), "sem local_coords: a de 50 nasce em x = 5 e não acompanha");
}

/* Aceleração radial a partir da origem atual: no quadro 1 o emissor está em x = 0,1, então a partícula (em x = 0)
 * é puxada para -x: v = -60 · (1/60) = -1. Com a origem parada na do efeito, a velocidade seria 0. */
static void test_radial(void)
{
    const VfxSim3d *s;
    if (!load("{\"type\":\"particles3d\",\"life\":100,\"amount\":1,\"speed\":{\"min\":0,\"max\":0},"
              "\"gravity\":[0,0,0],\"radial_accel\":{\"min\":60,\"max\":60}}"))
        return;
    vfx_seek(1);
    s = vfx_layer_sim3d(0);
    check(s->count == 1, "radial: uma partícula no quadro 1");
    check(near(s->p[0].vel[0], -1.0f), "radial: v.x = -1 pela origem atual do emissor");
}

/* Seek e tick dão o mesmo estado com movimento, local_coords, radial e emissão espaçada. */
static void test_determinismo(void)
{
    static VfxSim3d a, b;
    const char *mista =
        "{\"type\":\"particles3d\",\"life\":25,\"amount\":3,\"explosiveness\":0.5,\"local_coords\":true,"
        "\"speed\":{\"min\":1,\"max\":3},\"radial_accel\":{\"min\":-2,\"max\":2},\"gravity\":[0,-1,0]}";
    if (!load(mista)) return;
    vfx_seek(40);
    a = *vfx_layer_sim3d(0);
    vfx_seek(0);
    vfx_play(0);
    for (int i = 0; i < 40; i++) vfx_tick();
    b = *vfx_layer_sim3d(0);
    check(a.count > 0, "determinismo: há partículas no quadro 40");
    check(a.count == b.count && memcmp(a.p, b.p, (size_t)a.count * sizeof a.p[0]) == 0,
          "determinismo: seek(40) = 40 ticks");
}

int main(void)
{
    test_local();
    test_mundo();
    test_radial();
    test_determinismo();
    return ok ? 0 : 1;
}
