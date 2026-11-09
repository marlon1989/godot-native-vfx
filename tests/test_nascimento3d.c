/* Lote AoE-F1: nascimento das particles3d como no Godot 4.7.2. Valores calculados à mão, não pela simulação.
 * F1a: a partícula i nasce no instante t_i = i·life·(1 − explosiveness)/amount (em quadros); aparece no quadro
 *      ceil(t_i) já com idade ceil(t_i) − t_i (fractional_delta do Godot), e envelhece 1 por quadro.
 * F1b: one_shot não emite a partícula com 0 < t_i no último quadro do ciclo (t_i >= life − 1). Regra inferida de medição
 *      em harness de rascunho (24 seeds, 2026-11-09: cauda q38-q44 de 1,4-2,4x para 0,97-1,05, mas q26-q36 cai para
 *      ~0,90); o mecanismo do Godot não foi lido no fonte. O limite inteiro (t_i == life − 1 fica de fora) é convenção. */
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

/* amount 3, life 10: t = 0, 10/3, 20/3. Nascem nos quadros 0, 4 e 7 com idades 0, 2/3 e 1/3. */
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

/* amount 10, life 10: t_i = i. One_shot: a de t = 9 (último quadro do ciclo) não nasce; sem one_shot, nasce. */
static void test_one_shot_ultimo_quadro(void)
{
    if (!load("{\"type\":\"particles3d\",\"amount\":10,\"life\":10,\"one_shot\":true}")) return;
    vfx_seek(9);
    check(sim0()->count == 9, "F1b: one_shot não emite t = 9 (life − 1)");
    if (!load("{\"type\":\"particles3d\",\"amount\":10,\"life\":10}")) return;
    vfx_seek(9);
    check(sim0()->count == 10, "F1b: sem one_shot, t = 9 nasce");
}

/* As faíscas do AoE01 (amount 30, life 24, one_shot): t_28 = 22,4 nasce no 23 e t_29 = 23,2 não nasce. No quadro 23
 * vivem as 29 primeiras; no 24 morre a de t = 0 e sobram 28. */
static void test_one_shot_faiscas(void)
{
    if (!load("{\"type\":\"particles3d\",\"amount\":30,\"life\":24,\"one_shot\":true}")) return;
    vfx_seek(23);
    check(sim0()->count == 29, "F1b: 29 vivas no quadro 23 (t_28 = 22,4 nasce)");
    vfx_seek(24);
    check(sim0()->count == 28, "F1b: 28 no quadro 24 (t_29 = 23,2 não nasce)");
}

/* amount 25, life 10, one_shot: t = 0,4 i; t_23 = 9,2 e t_24 = 9,6 caem os dois no último quadro e não nascem. No
 * quadro 10 a de t = 0 morre (idade 10) e vivem i = 1..22: 22. Separa a regra de "tirar só a última". */
static void test_one_shot_janela_com_duas(void)
{
    if (!load("{\"type\":\"particles3d\",\"amount\":25,\"life\":10,\"one_shot\":true}")) return;
    vfx_seek(10);
    check(sim0()->count == 22, "F1b: t = 9,2 e 9,6 não nascem; 22 vivas no quadro 10");
}

/* explosiveness 1 com life 1: todas têm t = 0, nascem no primeiro quadro, que não é a janela de virada do ciclo. */
static void test_one_shot_t_zero(void)
{
    if (!load("{\"type\":\"particles3d\",\"amount\":5,\"life\":1,\"one_shot\":true,\"explosiveness\":1}")) return;
    vfx_seek(0);
    check(sim0()->count == 5, "F1b: t = 0 nasce mesmo com life 1");
}

/* life_random 1 sorteia vidas menores que a idade fracionária do nascimento: nenhuma pode ficar no pool já morta. */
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

/* A aparência do nascimento usa a idade fracionária: escala linear 0 → 1, idade 2/3 de 10 → t = 1/15, interpolado
 * com o atraso de meio texel da textura de 256 do Godot: (t · 256 − 0,5) / 255. */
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
