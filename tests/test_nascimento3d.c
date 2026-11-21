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

static int near(float a, float b) { return fabsf(a - b) <= TOL; }

static int load(const char *camada)
{
    char json[512];
    snprintf(json, sizeof json, "{\"id\":\"t\",\"duration\":100,\"seed\":1,\"layers\":[%s]}", camada);
    if (vfx_load_json(json) == 0) return 1;
    printf("FAIL carregar: %s\n", vfx_last_error());
    ok = 0;
    return 0;
}

static const VfxSim3d *sim0(void) { return vfx_layer_sim3d(0); }

static void test_idade_fracionaria(void)
{
    if (!load("{\"type\":\"particles3d\",\"amount\":3,\"life\":10,\"explosiveness\":0}")) return;
    vfx_seek(3);
    check(sim0()->count == 1, "F1a: só a primeira até o quadro 3");
    vfx_seek(4);
    check(sim0()->count == 2 && near(sim0()->p[1].age, 4.0f - 10.0f / 3.0f), "F1a: a segunda nasce no 4 com 2/3");
    vfx_seek(7);
    check(sim0()->count == 3, "F1a: três no quadro 7");
    check(near(sim0()->p[0].age, 7.0f), "F1a: a primeira tem idade 7 no quadro 7");
    check(near(sim0()->p[1].age, 7.0f - 10.0f / 3.0f), "F1a: a segunda tem idade 11/3 no quadro 7");
    check(near(sim0()->p[2].age, 7.0f - 20.0f / 3.0f), "F1a: a terceira tem idade 1/3 no quadro 7");
}

static void test_one_shot_ultimo_quadro(void)
{
    if (!load("{\"type\":\"particles3d\",\"amount\":10,\"life\":10,\"one_shot\":true}")) return;
    vfx_seek(9);
    check(sim0()->count == 9, "F1b: one_shot não emite t = 9 (life − 1)");
    vfx_seek(10);
    check(sim0()->count == 8, "F1b: one_shot tampouco emite t = 9 na virada do ciclo");
    if (!load("{\"type\":\"particles3d\",\"amount\":10,\"life\":10}")) return;
    vfx_seek(9);
    check(sim0()->count == 10, "F1b: sem one_shot, t = 9 nasce");
}

static void test_one_shot_faiscas(void)
{
    if (!load("{\"type\":\"particles3d\",\"amount\":30,\"life\":24,\"one_shot\":true}")) return;
    vfx_seek(23);
    check(sim0()->count == 29, "F1b: 29 vivas no quadro 23 (t_28 = 22,4 nasce)");
    vfx_seek(24);
    check(sim0()->count == 28, "F1b: 28 no quadro 24 (t_29 = 23,2 não nasce)");
}

static void test_one_shot_janela_com_duas(void)
{
    if (!load("{\"type\":\"particles3d\",\"amount\":25,\"life\":10,\"one_shot\":true}")) return;
    vfx_seek(10);
    check(sim0()->count == 22, "F1b: t = 9,2 e 9,6 não nascem; 22 vivas no quadro 10");
}

static void test_one_shot_t_zero(void)
{
    if (!load("{\"type\":\"particles3d\",\"amount\":5,\"life\":1,\"one_shot\":true,\"explosiveness\":1}")) return;
    vfx_seek(0);
    check(sim0()->count == 5, "F1b: t = 0 nasce mesmo com life 1");
}

static void test_vida_menor_que_idade(void)
{
    int sem_mortas = 1;
    if (!load("{\"type\":\"particles3d\",\"amount\":50,\"life\":4,\"life_random\":1,\"explosiveness\":0}")) return;
    for (int f = 0; f < 12; f++) {
        vfx_seek(f);
        for (int i = 0; i < sim0()->count; i++) sem_mortas &= sim0()->p[i].age < sim0()->p[i].life;
    }
    check(sem_mortas, "F1a: partícula com idade >= vida não fica no pool");
}

static void test_aparencia_no_nascimento(void)
{
    if (!load("{\"type\":\"particles3d\",\"amount\":3,\"life\":10,\"explosiveness\":0,"
              "\"scale\":{\"min\":1,\"max\":1,\"curve\":[[0,0],[1,1]]}}")) return;
    vfx_seek(4);
    float esperado = (256.0f / 15.0f - 0.5f) / 255.0f;
    check(sim0()->count == 2 && near(sim0()->p[1].size[0], esperado), "F1a: escala do nascimento na idade 2/3");
}

int main(void)
{
    test_idade_fracionaria();
    test_one_shot_ultimo_quadro();
    test_one_shot_faiscas();
    test_one_shot_janela_com_duas();
    test_one_shot_t_zero();
    test_vida_menor_que_idade();
    test_aparencia_no_nascimento();
    return ok ? 0 : 1;
}
