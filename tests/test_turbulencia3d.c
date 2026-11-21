#include <math.h>
#include <stdio.h>
#include "vfx.h"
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
    char json[700];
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

int main(void)
{
    test_raio_da_esfera();
    test_mistura_na_velocidade();
    test_frequencia_zero_em_scale_10();
    test_strength_muda_direcao();
    test_strength_ate_1_equivale_a_1();
    test_direcao_unitaria_no_curl();
    return ok ? 0 : 1;
}
