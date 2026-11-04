/* Fase 6G: follow:false suprime motion.velocity nas partículas (carry e origem do emissor) e nos rastros 3D (C-16, T-12).
 * Com follow true (padrão), a diferença entre as duas versões é exatamente velocity · t / 60 no quadro t. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx_particles3d.h"
#include "vfx_trail3d.h"

#define T_FRAMES 30
#define VEL_Z (-6.0f)
/* Acumulado de 30 passos de 1/60 em float: a diferença fica a ~1e-7 do valor exato; 1e-4 cobre o arredondamento. */
#define TOL_ACUM 1e-4f
#define TOL_EXATO 1e-6f

static int ok = 1;
static void check(int cond, const char *what)
{
    if (!cond) {
        ok = 0;
        printf("FAIL %s\n", what);
    }
}

static int near(float a, float b, float tol) { return fabsf(a - b) <= tol; }

static char json[1024];

static void load_particles(const char *follow)
{
    snprintf(json, sizeof json,
             "{\"id\":\"f\",\"duration\":120,\"seed\":1,\"motion\":{\"velocity\":[0,0,-6]},\"layers\":["
             "{\"type\":\"particles3d\",\"start\":0,\"follow\":%s,\"amount\":1,\"life\":100,\"local_coords\":true}]}",
             follow);
    check(vfx_load_json(json) == 0, "T-12 carga das partículas");
}

static void load_trail(const char *follow)
{
    snprintf(json, sizeof json,
             "{\"id\":\"t\",\"duration\":120,\"seed\":1,\"motion\":{\"velocity\":[0,0,-6]},\"layers\":["
             "{\"type\":\"trail3d\",\"start\":0,\"follow\":%s,\"life\":100,\"length\":20}]}", follow);
    check(vfx_load_json(json) == 0, "T-12 carga do rastro");
}

/* Partículas: com follow true a partícula anda com o emissor (carry) e fica v · t / 60 à frente da versão parada. */
static void test_particles(void)
{
    VfxP3d com, sem;
    load_particles("true");
    vfx_seek(T_FRAMES);
    check(vfx_layer_sim3d(0)->count == 1, "T-12 uma partícula viva com follow true");
    com = vfx_layer_sim3d(0)->p[0];
    load_particles("false");
    vfx_seek(T_FRAMES);
    check(vfx_layer_sim3d(0)->count == 1, "T-12 uma partícula viva com follow false");
    sem = vfx_layer_sim3d(0)->p[0];
    check(near(com.pos[2] - sem.pos[2], VEL_Z * T_FRAMES / 60.0f, TOL_ACUM), "T-12 partícula: diferença em z = v·t/60");
    check(near(com.pos[0], sem.pos[0], TOL_EXATO) && near(com.pos[1], sem.pos[1], TOL_EXATO),
          "T-12 partícula: x e y iguais");
}

/* Rastro: a origem de cada segmento é a do emissor; com follow false a fita não anda com ele. */
static void test_trail(void)
{
    const VfxTrailSim3d *s;
    VfxSeg com, sem;
    load_trail("true");
    vfx_seek(T_FRAMES);
    s = vfx_layer_trail3d(0);
    check(s && s->count > 1, "T-12 rastro com segmentos e follow true");
    com = s->seg[s->count - 1];
    load_trail("false");
    vfx_seek(T_FRAMES);
    s = vfx_layer_trail3d(0);
    check(s && s->count > 1, "T-12 rastro com segmentos e follow false");
    sem = s->seg[s->count - 1];
    check(near(com.c[2] - sem.c[2], VEL_Z * T_FRAMES / 60.0f, TOL_EXATO), "T-12 rastro: diferença em z = v·t/60");
    check(near(com.c[0], sem.c[0], TOL_EXATO) && near(com.c[1], sem.c[1], TOL_EXATO),
          "T-12 rastro: x e y iguais");
}

int main(void)
{
    test_particles();
    test_trail();
    return ok ? 0 : 1;
}
