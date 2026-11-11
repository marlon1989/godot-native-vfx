/* Paridade do Projectile com o ParticleProcessMaterial do Godot (scene/resources/particle_process_material.cpp), sem GPU.
 * Valores esperados calculados à mão pelas fórmulas do fonte do Godot, não pela simulação:
 * - esfera de emissão: pos = mix(0, ponto da superfície, p), p uniforme; o raio é R · p, de média R / 2;
 * - turbulência: a cada passo v = mix(v, n · |v| · (1 + (1 − i) · 0,2), i), com n a direção unitária do ruído e i a
 *   influência; a mistura fica na velocidade. Qualquer que seja n, |v' − (1 − i) · v| = i · |v| · (1 + (1 − i) · 0,2);
 * - frequência do ruído: pow(scale, 0,25) · 4 / pow(10, 0,25) − 4, que é 0 em scale = 10 (mesma direção em todo ponto). */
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

/* 1000 partículas paradas em esfera de raio 2: a média do raio é R / 2 = 1 (desvio de R · p: 0,577; erro-padrão 0,018).
 * Com raiz cúbica (volume uniforme) a média seria 3R / 4 = 1,5. */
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

/* Uma partícula a 6 m/s em x, influência 0,1. Depois de um passo, v1 − 0,9 · v0 tem módulo 0,1 · 6 · 1,18 = 0,708 e a
 * posição é v1 · dt (a turbulência entra na velocidade). No passo seguinte a mistura parte de v1 (acumula). */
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

/* scale 10 zera a frequência do ruído: duas partículas em pontos diferentes da esfera, com a mesma velocidade inicial,
 * recebem a mesma direção e seguem com a mesma velocidade. */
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

int main(void)
{
    test_raio_da_esfera();
    test_mistura_na_velocidade();
    test_frequencia_zero_em_scale_10();
    return ok ? 0 : 1;
}
