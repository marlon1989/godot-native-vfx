#include <math.h>
#include <stdio.h>
#include "vfx.h"
#include "vfx_noise3d.h"
#include "vfx_particles.h"
#include "vfx_particles3d.h"

#define TOL 1e-4f
#define DT (1.0f / 60.0f)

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
    char json[1200];
    snprintf(json, sizeof json, "{\"id\":\"t\",\"duration\":100,\"seed\":1,\"layers\":[%s]}", camada);
    if (vfx_load_json(json) == 0) return 1;
    printf("FAIL carregar: %s\n", vfx_last_error());
    ok = 0;
    return 0;
}

static const VfxSim3d *sim0(void) { return vfx_layer_sim3d(0); }

static float dist3(const float *a, const float *b)
{
    float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}

static void test_raio_da_esfera(void)
{
    float soma = 0;
    if (!load("{\"type\":\"particles3d\",\"amount\":1000,\"life\":40,\"explosiveness\":1,\"gravity\":[0,0,0],"
              "\"speed\":{\"min\":0,\"max\":0},\"emission\":{\"shape\":\"sphere\",\"radius\":2}}"))
        return;
    vfx_seek(0);
    check(sim0()->count == 1000, "esfera: 1000 partículas no quadro 0");
    for (int i = 0; i < sim0()->count; i++) soma += dist3(sim0()->p[i].pos, (float[3]){0, 0, 0});
    check(fabsf(soma / 1000.0f - 1.0f) <= 0.06f, "esfera: raio médio R / 2 (raio = R · p, p uniforme)");
}

#define TURB(SCALE) "\"turbulence\":{\"strength\":1,\"scale\":" SCALE ",\"influence\":{\"min\":0.1,\"max\":0.1}}"
#define RETA "\"life\":40,\"explosiveness\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":6,\"max\":6},\"spread\":0,"

static void test_mistura_na_velocidade(void)
{
    float v0[3] = {5.4f, 0, 0}, v1[3], base[3], pos[3];
    if (!load("{\"type\":\"particles3d\",\"amount\":1," RETA TURB("0.1") "}")) return;
    vfx_seek(1);
    for (int i = 0; i < 3; i++) v1[i] = sim0()->p[0].vel[i];
    check(near(dist3(v1, v0), 0.708f), "turbulência: |v1 − 0,9 · v0| = 0,708");
    for (int i = 0; i < 3; i++) pos[i] = v1[i] * DT;
    check(dist3(sim0()->p[0].pos, pos) <= TOL, "turbulência: a posição anda com a velocidade misturada");
    vfx_seek(2);
    for (int i = 0; i < 3; i++) base[i] = 0.9f * v1[i];
    check(near(dist3(sim0()->p[0].vel, base), 0.118f * sqrtf(v1[0] * v1[0] + v1[1] * v1[1] + v1[2] * v1[2])),
          "turbulência: o segundo passo mistura a partir de v1");
}

static void test_frequencia_zero_em_scale_10(void)
{
    if (!load("{\"type\":\"particles3d\",\"amount\":2," RETA "\"emission\":{\"shape\":\"sphere\",\"radius\":2}," TURB("10") "}"))
        return;
    vfx_seek(0);
    check(sim0()->count == 2 && dist3(sim0()->p[0].pos, sim0()->p[1].pos) > 0.1f, "scale 10: nascem em pontos diferentes");
    vfx_seek(1);
    check(dist3(sim0()->p[0].vel, (float[3]){6, 0, 0}) > 0.1f, "scale 10: a turbulência mudou a velocidade");
    check(dist3(sim0()->p[0].vel, sim0()->p[1].vel) <= TOL, "scale 10: mesma direção de ruído nos dois pontos");
}

#define TURBS(STRENGTH) \
    "\"turbulence\":{\"strength\":" STRENGTH ",\"scale\":4,\"influence\":{\"min\":1,\"max\":1}}"
#define ESFERA "\"emission\":{\"shape\":\"sphere\",\"radius\":2},"

static int vel_com_strength(const char *camada, float out[2][3])
{
    if (!load(camada)) return 0;
    vfx_seek(1);
    if (sim0()->count != 2) return 0;
    for (int p = 0; p < 2; p++)
        for (int i = 0; i < 3; i++) out[p][i] = sim0()->p[p].vel[i];
    return 1;
}

static void test_strength_muda_direcao(void)
{
    float um[2][3], tres[2][3];
    if (!vel_com_strength("{\"type\":\"particles3d\",\"amount\":2," RETA ESFERA TURBS("1") "}", um)) return;
    if (!vel_com_strength("{\"type\":\"particles3d\",\"amount\":2," RETA ESFERA TURBS("3") "}", tres)) return;
    check(dist3(um[0], tres[0]) > 0.1f || dist3(um[1], tres[1]) > 0.1f, "strength 3 muda a direção do curl");
}

static void test_strength_ate_1_equivale_a_1(void)
{
    float um[2][3], meio[2][3];
    if (!vel_com_strength("{\"type\":\"particles3d\",\"amount\":2," RETA ESFERA TURBS("1") "}", um)) return;
    if (!vel_com_strength("{\"type\":\"particles3d\",\"amount\":2," RETA ESFERA TURBS("0.5") "}", meio)) return;
    check(dist3(um[0], meio[0]) <= TOL && dist3(um[1], meio[1]) <= TOL, "strength 0,5 equivale a strength 1");
}

static void test_direcao_unitaria_no_curl(void)
{
    float v[2][3];
    if (!vel_com_strength("{\"type\":\"particles3d\",\"amount\":2," RETA ESFERA TURBS("3") "}", v)) return;
    for (int p = 0; p < 2; p++) {
        float n = sqrtf(v[p][0] * v[p][0] + v[p][1] * v[p][1] + v[p][2] * v[p][2]);
        check(n == n && near(n, 6.0f), "influência 1: |v1| = |v0| sem NaN");
    }
}

static unsigned int rng_apos_n(unsigned int seed, int layer, int n)
{
    unsigned int r = vfx_layer_seed(seed, layer);
    for (int i = 0; i < n; i++) vfx_rng_next(&r);
    return r;
}

static void test_speed_random_sem_rng(void)
{
    float p0[2][3];
    unsigned int r0;
    if (!load("{\"type\":\"particles3d\",\"amount\":1," RETA "\"turbulence\":null}")) return;
    vfx_seek(0);
    check(sim0()->rng == rng_apos_n(1, 0, 12), "nascimento 3D consome exatamente 12 sorteios sem speed_mul");
    if (!load("{\"type\":\"particles3d\",\"amount\":2," RETA ESFERA
              "\"turbulence\":{\"strength\":1,\"scale\":4,\"speed\":[0,0,0],\"speed_random\":0,"
              "\"influence\":{\"min\":1,\"max\":1}}}")) return;
    vfx_seek(0);
    r0 = sim0()->rng;
    for (int p = 0; p < 2; p++)
        for (int i = 0; i < 3; i++) p0[p][i] = sim0()->p[p].pos[i];
    if (!load("{\"type\":\"particles3d\",\"amount\":2," RETA ESFERA
              "\"turbulence\":{\"strength\":1,\"scale\":4,\"speed\":[0,0,0],\"speed_random\":1,"
              "\"influence\":{\"min\":1,\"max\":1}}}")) return;
    vfx_seek(0);
    check(sim0()->rng == r0 && r0 == rng_apos_n(1, 0, 24), "speed_random não consome RNG extra no nascimento");
    check(dist3(sim0()->p[0].pos, p0[0]) <= TOL && dist3(sim0()->p[1].pos, p0[1]) <= TOL,
          "speed_random preserva as posições sorteadas");
}

static void test_speed_random_eixo_w(void)
{
    float v0[3], v1[3], n[3], esp[3], len;
    if (!load("{\"type\":\"particles3d\",\"amount\":1," RETA
              "\"turbulence\":{\"strength\":1,\"scale\":4,\"speed\":[0,0,0],\"speed_random\":0,"
              "\"influence\":{\"min\":1,\"max\":1}}}")) return;
    vfx_seek(10);
    for (int i = 0; i < 3; i++) v0[i] = sim0()->p[0].vel[i];
    if (!load("{\"type\":\"particles3d\",\"amount\":1," RETA
              "\"turbulence\":{\"strength\":1,\"scale\":4,\"speed\":[0,0,0],\"speed_random\":1,"
              "\"influence\":{\"min\":1,\"max\":1}}}")) return;
    vfx_seek(1);
    for (int i = 0; i < 3; i++) v1[i] = sim0()->p[0].vel[i];
    vfx_noise_direction((float[4]){0, 0, 0, DT}, 1.0f, n);
    len = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    for (int i = 0; i < 3; i++) esp[i] = n[i] / len * 6.0f;
    check(dist3(v1, esp) <= TOL, "speed_random entra em p[3] = TIME * speed_random");
    vfx_seek(10);
    check(dist3(sim0()->p[0].vel, v0) > 0.05f, "speed_random altera a turbulência mesmo com speed = [0,0,0]");
}

static void check_tempo_global(const char *turb, const char *nome)
{
    char camadas[1000];
    float pos[3], vel11[3];
    snprintf(camadas, sizeof camadas, "{\"type\":\"particles3d\",\"start\":0,\"amount\":1," RETA "%s}", turb);
    if (!load(camadas)) return;
    vfx_seek(10);
    for (int i = 0; i < 3; i++) pos[i] = sim0()->p[0].pos[i];
    snprintf(camadas, sizeof camadas,
             "{\"type\":\"particles3d\",\"start\":0,\"amount\":1," RETA "%s},"
             "{\"type\":\"particles3d\",\"start\":10,\"amount\":1," RETA
             "\"transform\":[1,0,0,0,1,0,0,0,1,%.9g,%.9g,%.9g],%s}",
             turb, pos[0], pos[1], pos[2], turb);
    if (!load(camadas)) return;
    vfx_seek(11);
    const VfxSim3d *s0 = vfx_layer_sim3d(0), *s1 = vfx_layer_sim3d(1);
    check(s0->count == 1 && s1->count == 1 && near(s0->p[0].age, 11.0f) && near(s1->p[0].age, 1.0f), nome);
    check(dist3(s0->p[0].vel, s1->p[0].vel) <= TOL && dist3(s0->p[0].pos, s1->p[0].pos) <= TOL, nome);
    for (int i = 0; i < 3; i++) vel11[i] = s0->p[0].vel[i];
    snprintf(camadas, sizeof camadas,
             "{\"type\":\"particles3d\",\"start\":0,\"amount\":1," RETA
             "\"transform\":[1,0,0,0,1,0,0,0,1,%.9g,%.9g,%.9g],%s}",
             pos[0], pos[1], pos[2], turb);
    if (!load(camadas)) return;
    vfx_seek(1);
    check(dist3(sim0()->p[0].vel, vel11) > 0.05f, nome);
}

static void test_tempo_global_turbulencia(void)
{
    check_tempo_global("\"turbulence\":{\"strength\":1,\"scale\":4,\"speed\":[2,-1,1],\"speed_random\":0,"
                       "\"influence\":{\"min\":1,\"max\":1}}",
                       "TIME global (speed): mesma posição em quadros de nascimento distintos");
    check_tempo_global("\"turbulence\":{\"strength\":1,\"scale\":4,\"speed\":[0,0,0],\"speed_random\":0.8,"
                       "\"influence\":{\"min\":1,\"max\":1}}",
                       "TIME global (speed_random): mesma posição em quadros de nascimento distintos");
}

int main(void)
{
    test_raio_da_esfera();
    test_mistura_na_velocidade();
    test_frequencia_zero_em_scale_10();
    test_strength_muda_direcao();
    test_strength_ate_1_equivale_a_1();
    test_direcao_unitaria_no_curl();
    test_speed_random_sem_rng();
    test_speed_random_eixo_w();
    test_tempo_global_turbulencia();
    return ok ? 0 : 1;
}
