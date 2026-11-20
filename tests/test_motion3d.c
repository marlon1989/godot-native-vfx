#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx.h"
#include "vfx_particles3d.h"

#define TOL 1e-4f

static int ok = 1;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

static int near(float a, float b) { return fabsf(a - b) <= TOL; }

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

static const char *LOCAL =
    "{\"type\":\"particles3d\",\"life\":100,\"amount\":2,\"explosiveness\":0,\"local_coords\":true,"
    "\"speed\":{\"min\":0,\"max\":0},\"gravity\":[0,0,0]}";
static const char *MUNDO =
    "{\"type\":\"particles3d\",\"life\":100,\"amount\":2,\"explosiveness\":0,\"local_coords\":false,"
    "\"speed\":{\"min\":0,\"max\":0},\"gravity\":[0,0,0]}";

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
