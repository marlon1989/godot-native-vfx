#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx.h"
#include "vfx_particles3d.h"

#define TOL 1e-5f
#define TOL_V 1e-4f

static int ok = 1;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

static int near(float a, float b, float tol) { return fabsf(a - b) <= tol; }
static float dot3(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static float len3(const float *a) { return sqrtf(dot3(a, a)); }

static int load(unsigned seed, const char *raiz, const char *camada)
{
    char json[2048];
    snprintf(json, sizeof json, "{\"id\":\"t\",\"duration\":100,\"seed\":%u,%s\"layers\":[%s]}", seed, raiz, camada);
    if (vfx_load_json(json) == 0) return 1;
    printf("FAIL carregar: %s\n", vfx_last_error());
    ok = 0;
    return 0;
}

static const VfxSim3d *sim0(void) { return vfx_layer_sim3d(0); }

static void test_explosao(void)
{
    if (!load(1, "", "{\"type\":\"particles3d\",\"amount\":4,\"life\":40,\"explosiveness\":1}")) return;
    vfx_seek(0);
    check(sim0()->count == 4, "explosiveness 1: as 4 partículas nascem no quadro 0");
    for (int i = 0; i < 4; i++) check(sim0()->p[i].age == 0.0f, "explosiveness 1: nascem com idade 0");
}

static void test_emissao_espacada(void)
{
    if (!load(1, "", "{\"type\":\"particles3d\",\"amount\":4,\"life\":40,\"explosiveness\":0}")) return;
    vfx_seek(9);
    check(sim0()->count == 1, "espaçada: só a primeira até o quadro 9");
    vfx_seek(30);
    check(sim0()->count == 4, "espaçada: as quatro no quadro 30");
    check(sim0()->p[0].age == 30.0f && sim0()->p[1].age == 20.0f, "espaçada: idades 30 e 20 (quadros 0 e 10)");
    check(sim0()->p[2].age == 10.0f && sim0()->p[3].age == 0.0f, "espaçada: idades 10 e 0 (quadros 20 e 30)");
}

static void test_prewarm(void)
{
    if (!load(1, "", "{\"type\":\"particles3d\",\"amount\":4,\"life\":40,\"start\":3,\"prewarm\":30}")) return;
    vfx_seek(2);
    check(sim0()->count == 0, "prewarm respeita start");
    vfx_seek(3);
    check(sim0()->count == 4 && sim0()->p[0].age == 30, "emissor cheio no primeiro quadro");
    vfx_seek(4);
    check(sim0()->p[0].age == 31, "prewarm aplicado uma vez");
    vfx_seek(3);
    check(sim0()->count == 4 && sim0()->p[0].age == 30, "prewarm ao retroceder");
}

static void test_one_shot(void)
{
    if (!load(1, "", "{\"type\":\"particles3d\",\"amount\":1,\"life\":10,\"one_shot\":true}")) return;
    vfx_seek(10);
    check(sim0()->count == 0, "one_shot: nenhum segundo ciclo");
    if (!load(1, "", "{\"type\":\"particles3d\",\"amount\":1,\"life\":10}")) return;
    vfx_seek(10);
    check(sim0()->count == 1 && sim0()->p[0].age == 0.0f, "sem one_shot: segundo ciclo nasce no quadro 10");
}

static const char *ESFERA =
    "{\"type\":\"particles3d\",\"amount\":8,\"life\":40,\"emission\":{\"shape\":\"sphere\",\"radius\":2},"
    "\"speed\":{\"min\":5,\"max\":10}}";

static void test_determinismo(void)
{
    float a[8][3];
    int n, same = 1, differs = 0;
    if (!load(7, "", ESFERA)) return;
    vfx_seek(30);
    n = sim0()->count;
    for (int i = 0; i < n; i++) memcpy(a[i], sim0()->p[i].pos, sizeof a[i]);
    if (!load(7, "", ESFERA)) return;
    vfx_seek(30);
    check(sim0()->count == n, "mesma seed: mesmo número de partículas");
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 3; k++)
            if (a[i][k] != sim0()->p[i].pos[k]) same = 0;
    check(same, "mesma seed: posições idênticas");
    if (!load(8, "", ESFERA)) return;
    vfx_seek(30);
    for (int i = 0; i < n; i++)
        if (a[i][0] != sim0()->p[i].pos[0]) differs = 1;
    check(differs, "seed diferente: posições mudam");
}

static void test_formas(void)
{
    const char *SURF = "{\"type\":\"particles3d\",\"amount\":8,\"life\":40,\"explosiveness\":1,\"gravity\":[0,0,0],"
                       "\"speed\":{\"min\":0,\"max\":0},\"emission\":{\"shape\":\"sphere_surface\",\"radius\":2}}";
    const char *BOLA = "{\"type\":\"particles3d\",\"amount\":8,\"life\":40,\"explosiveness\":1,\"gravity\":[0,0,0],"
                       "\"speed\":{\"min\":0,\"max\":0},\"emission\":{\"shape\":\"sphere\",\"radius\":2}}";
    const char *CAIXA = "{\"type\":\"particles3d\",\"amount\":8,\"life\":40,\"explosiveness\":1,\"gravity\":[0,0,0],"
                        "\"speed\":{\"min\":0,\"max\":0},\"emission\":{\"shape\":\"box\",\"extents\":[1,2,3]}}";
    if (!load(3, "", SURF)) return;
    vfx_seek(0);
    for (int i = 0; i < sim0()->count; i++)
        check(near(len3(sim0()->p[i].pos), 2.0f, TOL), "sphere_surface: a radius da origem");
    if (!load(3, "", BOLA)) return;
    vfx_seek(0);
    for (int i = 0; i < sim0()->count; i++)
        check(len3(sim0()->p[i].pos) <= 2.0f + TOL, "sphere: dentro do raio");
    if (!load(3, "", CAIXA)) return;
    vfx_seek(0);
    for (int i = 0; i < sim0()->count; i++) {
        const float *p = sim0()->p[i].pos;
        check(fabsf(p[0]) <= 1.0f + TOL && fabsf(p[1]) <= 2.0f + TOL && fabsf(p[2]) <= 3.0f + TOL,
              "box: dentro dos extents");
    }
}

static void test_transform_emissao(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":8,\"life\":40,\"explosiveness\":1,\"gravity\":[0,0,0],"
                         "\"speed\":{\"min\":0,\"max\":0},\"transform\":[0,-1,0,1,0,0,0,0,1,1,2,3],"
                         "\"emission\":{\"shape\":\"box\",\"extents\":[2,0,0]}}";
    int espalhou = 0;
    if (!load(5, "", CAMADA)) return;
    vfx_seek(0);
    for (int i = 0; i < sim0()->count; i++) {
        const float *p = sim0()->p[i].pos;
        check(near(p[0], 1.0f, TOL) && near(p[2], 3.0f, TOL), "transform: a origem (1,2,3) e a base giram a caixa");
        check(p[1] >= 0.0f - TOL && p[1] <= 4.0f + TOL, "transform: y em [0, 4]");
        if (!near(p[1], 2.0f, 0.01f)) espalhou = 1;
    }
    check(espalhou, "transform: a caixa espalha ao longo de y");
}

static void test_direcao_e_velocidade(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":40,\"spread\":0,\"direction\":[1,0,0],"
                         "\"speed\":{\"min\":10,\"max\":10},\"gravity\":[0,0,0],"
                         "\"transform\":[0,-1,0,1,0,0,0,0,1,1,2,3]}";
    if (!load(1, "", CAMADA)) return;
    vfx_seek(0);
    check(sim0()->count == 1, "direção: uma partícula");
    check(near(sim0()->p[0].vel[0], 0.0f, TOL_V) && near(sim0()->p[0].vel[1], 10.0f, TOL_V) &&
              near(sim0()->p[0].vel[2], 0.0f, TOL_V),
          "spread 0: v = (0,10,0)");
}

static void test_gravidade(void)
{
    if (!load(1, "", "{\"type\":\"particles3d\",\"amount\":1,\"life\":100,\"speed\":{\"min\":0,\"max\":0},"
                     "\"gravity\":[0,-10,0]}"))
        return;
    vfx_seek(6);
    check(near(sim0()->p[0].vel[1], -1.0f, TOL_V), "gravidade: v.y = -1 depois de 6 quadros");
    check(near(sim0()->p[0].pos[1], -10.0f * 21.0f / 3600.0f, TOL), "gravidade: y integrado (v antes de p)");
}

static void test_damping(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":100,\"spread\":0,\"direction\":[1,0,0],"
                         "\"speed\":{\"min\":10,\"max\":10},\"gravity\":[0,0,0],\"damping\":{\"min\":60,\"max\":60}}";
    if (!load(1, "", CAMADA)) return;
    vfx_seek(5);
    check(near(len3(sim0()->p[0].vel), 5.0f, TOL_V), "damping: |v| = 5 no quadro 5");
    vfx_seek(12);
    check(sim0()->count == 1 && near(len3(sim0()->p[0].vel), 0.0f, TOL_V), "damping: |v| = 0 depois de 10 quadros");
    check(sim0()->p[0].vel[0] >= -TOL_V, "damping: não inverte a velocidade");
}

static void test_radial(void)
{
    VfxP3d p0;
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":100,\"emission\":{\"shape\":\"sphere_surface\","
                         "\"radius\":1},\"speed\":{\"min\":0,\"max\":0},\"gravity\":[0,0,0],"
                         "\"radial_accel\":{\"min\":60,\"max\":60}}";
    if (!load(1, "", CAMADA)) return;
    vfx_seek(0);
    p0 = sim0()->p[0];
    vfx_seek(1);
    check(near(len3(sim0()->p[0].vel), 1.0f, TOL_V), "radial: |v| = 1 no quadro 1");
    check(dot3(sim0()->p[0].vel, p0.pos) > 0.0f, "radial: v aponta da origem para fora");
    vfx_seek(10);
    check(len3(sim0()->p[0].pos) > 1.0f, "radial: a partícula se afasta da origem");
}

static void test_curvas_e_cor(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":64,\"speed\":{\"min\":0,\"max\":0},"
                         "\"gravity\":[0,0,0],\"scale\":{\"min\":2,\"max\":2,\"curve\":[[0,1],[1,0]]},"
                         "\"alpha_curve\":[[0,0],[1,1]],\"color\":[1.5,3,4,1],"
                         "\"color_ramp\":[[0,\"#808080\"],[1,\"#808080\"]],\"angle\":{\"min\":90,\"max\":90}}";
    if (!load(1, "", CAMADA)) return;
    vfx_seek(0);
    check(near(sim0()->p[0].size[0], 2.0f, TOL), "escala: 2 no nascimento");
    check(near(sim0()->p[0].angle, 90.0f, TOL), "ângulo: 90 graus");
    check(near(sim0()->p[0].rgba[0], 1.5f * 128.0f / 255.0f, TOL), "cor HDR x rampa: r = 1.5 · 128/255");
    check(near(sim0()->p[0].rgba[1], 3.0f * 128.0f / 255.0f, TOL), "cor HDR x rampa: g = 3 · 128/255");
    check(near(sim0()->p[0].rgba[2], 4.0f * 128.0f / 255.0f, TOL), "cor HDR x rampa: b = 4 · 128/255");
    check(near(sim0()->p[0].rgba[3], 0.0f, TOL), "alfa: 0 no nascimento (curva 0)");
    vfx_seek(32);
    check(near(sim0()->p[0].size[0], 1.0f, TOL), "escala: interpola a curva na idade 32");
    check(near(sim0()->p[0].size[1], 1.0f, TOL), "altura sem curve_xyz segue a escala");
    check(near(sim0()->p[0].rgba[3], 0.5f, TOL), "alfa: interpola a curva na idade 32");
}

static void test_rampa_interpolada(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":64,\"speed\":{\"min\":0,\"max\":0},"
                         "\"gravity\":[0,0,0],\"color_ramp\":[[0,\"#000000\"],[1,\"#ffffff\"]]}";
    if (!load(1, "", CAMADA)) return;
    vfx_seek(32);
    check(near(sim0()->p[0].rgba[0], 127.5f / 255.0f, TOL), "rampa: interpola entre as amostras 31 e 32");
}

static void test_curve_xyz(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":40,\"speed\":{\"min\":0,\"max\":0},"
                         "\"scale\":{\"min\":1,\"max\":1,\"curve_xyz\":[[[0,1],[1,1]],[[0,2],[1,2]],[[0,1],[1,1]]]}}";
    if (!load(1, "", CAMADA)) return;
    vfx_seek(0);
    check(near(sim0()->p[0].size[0], 1.0f, TOL) && near(sim0()->p[0].size[1], 2.0f, TOL),
          "curve_xyz: tamanho (1, 2) no nascimento");
}

static void test_formas_espalham(void)
{
    const char *ESFERA_C = "{\"type\":\"particles3d\",\"amount\":8,\"life\":40,\"explosiveness\":1,\"gravity\":[0,0,0],"
                           "\"speed\":{\"min\":0,\"max\":0},\"emission\":{\"shape\":\"sphere\",\"radius\":2}}";
    const char *CAIXA = "{\"type\":\"particles3d\",\"amount\":8,\"life\":40,\"explosiveness\":1,\"gravity\":[0,0,0],"
                        "\"speed\":{\"min\":0,\"max\":0},\"emission\":{\"shape\":\"box\",\"extents\":[1,2,3]}}";
    int longe_esfera = 0, longe_caixa = 0;
    if (load(3, "", ESFERA_C)) {
        vfx_seek(0);
        for (int i = 0; i < sim0()->count; i++)
            if (len3(sim0()->p[i].pos) > 0.5f) longe_esfera = 1;
        check(longe_esfera, "sphere: alguma partícula longe da origem");
    }
    if (load(3, "", CAIXA)) {
        vfx_seek(0);
        for (int i = 0; i < sim0()->count; i++)
            if (fabsf(sim0()->p[i].pos[2]) > 0.5f) longe_caixa = 1;
        check(longe_caixa, "box: alguma partícula longe da origem");
    }
}

static void test_cone_spread(void)
{
    const char *FMT = "{\"type\":\"particles3d\",\"amount\":800,\"life\":40,\"explosiveness\":1,\"gravity\":[0,0,0],"
                      "\"direction\":%s,\"spread\":%d,\"speed\":{\"min\":10,\"max\":10}}";
    char c[256];
    float maior = 0, xz = 0, yz = 0, xy = 0, r = 180.0f / 3.14159265f;
    int fora_xz = 0;
    snprintf(c, sizeof c, FMT, "[1,0,0]", 30);
    if (!load(4, "", c)) return;
    vfx_seek(0);
    for (int i = 0; i < sim0()->count; i++) {
        maior = fmaxf(maior, acosf(sim0()->p[i].vel[0] / len3(sim0()->p[i].vel)) * r);
        xz = fmaxf(xz, atan2f(fabsf(sim0()->p[i].vel[2]), sim0()->p[i].vel[0]) * r);
    }
    snprintf(c, sizeof c, FMT, "[0,1,0]", 30);
    if (!load(4, "", c)) return;
    vfx_seek(0);
    for (int i = 0; i < sim0()->count; i++) {
        yz = fmaxf(yz, atan2f(fabsf(sim0()->p[i].vel[2]), sim0()->p[i].vel[1]) * r);
        xy = fmaxf(xy, atan2f(fabsf(sim0()->p[i].vel[0]), sim0()->p[i].vel[1]) * r);
    }
    snprintf(c, sizeof c, FMT, "[1,0,0]", 180);
    if (!load(4, "", c)) return;
    vfx_seek(0);
    for (int i = 0; i < sim0()->count; i++) fora_xz += fabsf(sim0()->p[i].vel[1]) > 0.5f;
    check(xz <= 30.001f && maior > 31.0f && maior <= 40.3f, "cone x: xz <= 30° e diagonal em (31°, 40.3°]");
    check(yz <= 30.001f && xy > 30.2f && fora_xz > 720, "cone y e spread 180: fallback b=(0,0,1) e fabsf(c2)");
}

static void test_life_random(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":50,\"life\":40,\"life_random\":0.5,\"explosiveness\":1}";
    int menor = 0;
    if (!load(6, "", CAMADA)) return;
    vfx_seek(0);
    check(sim0()->count == 50, "life_random: 50 partículas no quadro 0");
    for (int i = 0; i < sim0()->count; i++) {
        float life = sim0()->p[i].life;
        check(life >= 20.0f - TOL && life <= 40.0f + TOL, "life_random: vida em [20, 40]");
        if (life < 39.9f) menor = 1;
    }
    check(menor, "life_random: alguma vida menor que 40");
}

static void test_curvas_radial_damping(void)
{
    const char *RADIAL = "{\"type\":\"particles3d\",\"amount\":1,\"life\":64,\"emission\":{\"shape\":\"sphere_surface\","
                         "\"radius\":1},\"speed\":{\"min\":0,\"max\":0},\"gravity\":[0,0,0],"
                         "\"radial_accel\":{\"min\":60,\"max\":60,\"curve\":[[0,0],[1,1]]}}";
    const char *DAMP = "{\"type\":\"particles3d\",\"amount\":1,\"life\":64,\"spread\":0,\"direction\":[1,0,0],"
                       "\"speed\":{\"min\":10,\"max\":10},\"gravity\":[0,0,0],"
                       "\"damping\":{\"min\":60,\"max\":60,\"curve\":[[0,0],[1,1]]}}";
    if (load(1, "", RADIAL)) {
        vfx_seek(1);
        check(near(len3(sim0()->p[0].vel), 1.0f / 64.0f, TOL_V), "radial com curva: |v| = 1/64 no quadro 1");
    }
    if (load(1, "", DAMP)) {
        vfx_seek(1);
        check(near(sim0()->p[0].vel[0], 10.0f - 1.0f / 64.0f, TOL_V), "damping com curva: v.x = 10 - 1/64");
    }
}

static void test_explosiveness_meio(void)
{
    if (!load(1, "", "{\"type\":\"particles3d\",\"amount\":4,\"life\":40,\"explosiveness\":0.5}")) return;
    vfx_seek(15);
    check(sim0()->count == 4, "explosiveness 0.5: quatro partículas no quadro 15");
    check(sim0()->p[0].age == 15.0f && sim0()->p[1].age == 10.0f, "explosiveness 0.5: idades 15 e 10");
    check(sim0()->p[2].age == 5.0f && sim0()->p[3].age == 0.0f, "explosiveness 0.5: idades 5 e 0");
}

static void test_randomness_emissao(void)
{
    const float instantes[2][5] = {{0, 3.95983f, 7.80591f, 9.90007f, 13.11816f},
                                   {0.22411f, 3.22684f, 7.20253f, 10.72487f, 12.30509f}};
    if (!load(100007, "", "{\"type\":\"particles3d\",\"amount\":5,\"life\":30,\"explosiveness\":0.5,\"randomness\":0.7}"))
        return;
    vfx_seek(12);
    check(sim0()->count == 4, "randomness: o quinto anel ainda nao nasceu no quadro 12");
    vfx_seek(43);
    check(sim0()->count == 5, "randomness: o quinto anel reinicia no quadro 43");
    for (int ciclo = 0; ciclo < 2; ciclo++) {
        vfx_seek(30 * ciclo + 15);
        int confere = sim0()->count == 5;
        for (int i = 0; confere && i < 5; i++)
            confere = near(sim0()->p[i].age, 15 - instantes[ciclo][i], TOL) && sim0()->p[i].life == 30;
        check(confere, ciclo ? "randomness: idades do Godot no quadro 45" : "randomness: idades do Godot no quadro 15");
    }
}

static void test_gravidade_com_transform(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":100,\"speed\":{\"min\":0,\"max\":0},"
                         "\"gravity\":[0,-10,0],\"transform\":[0,-1,0,1,0,0,0,0,1,0,0,0]}";
    if (!load(1, "", CAMADA)) return;
    vfx_seek(6);
    check(near(sim0()->p[0].vel[1], -1.0f, TOL_V) && near(sim0()->p[0].vel[0], 0.0f, TOL_V),
          "gravidade no mundo: v = (0, -1, 0) com a base girada");
}

static void test_sinal_da_rotacao(void)
{
    const char *MAIS = "{\"type\":\"particles3d\",\"amount\":1,\"life\":40,\"spread\":0,\"direction\":[1,0,0],"
                       "\"speed\":{\"min\":10,\"max\":10},\"gravity\":[0,0,0],\"transform\":[0,-1,0,1,0,0,0,0,1,0,0,0]}";
    const char *MENOS = "{\"type\":\"particles3d\",\"amount\":1,\"life\":40,\"spread\":0,\"direction\":[1,0,0],"
                        "\"speed\":{\"min\":10,\"max\":10},\"gravity\":[0,0,0],\"transform\":[0,1,0,-1,0,0,0,0,1,0,0,0]}";
    if (load(1, "", MAIS)) {
        vfx_seek(0);
        check(near(sim0()->p[0].vel[1], 10.0f, TOL_V) && near(sim0()->p[0].vel[0], 0.0f, TOL_V),
              "+90 em z: v = (0, 10, 0)");
    }
    if (load(1, "", MENOS)) {
        vfx_seek(0);
        check(near(sim0()->p[0].vel[1], -10.0f, TOL_V) && near(sim0()->p[0].vel[0], 0.0f, TOL_V),
              "-90 em z: v = (0, -10, 0)");
    }
}

static void test_tick_igual_ao_seek(void)
{
    float a[8][3];
    int n;
    if (!load(9, "", ESFERA)) return;
    vfx_play(0);
    for (int i = 0; i < 30; i++) vfx_tick();
    check(vfx_frame() == 30, "tick: quadro 30 depois de 30 ticks");
    n = sim0()->count;
    for (int i = 0; i < n; i++) memcpy(a[i], sim0()->p[i].pos, sizeof a[i]);
    if (!load(9, "", ESFERA)) return;
    vfx_seek(30);
    check(sim0()->count == n, "tick: mesmo número de partículas que o seek");
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 3; k++)
            if (a[i][k] != sim0()->p[i].pos[k]) check(0, "tick: posições diferem do seek");
}

static void test_escala_velocidade(void)
{
    const char *BASE = "{\"type\":\"particles3d\",\"amount\":1,\"life\":40,\"spread\":0,\"direction\":[5,0,0],"
                       "\"speed\":{\"min\":10,\"max\":10},\"gravity\":[0,0,0],\"transform\":[2,0,0,0,2,0,0,0,2,0,0,0]}";
    if (!load(1, "", BASE)) return;
    vfx_seek(0);
    check(near(sim0()->p[0].vel[0], 20.0f, TOL_V) && near(sim0()->p[0].vel[1], 0.0f, TOL_V) &&
              near(sim0()->p[0].vel[2], 0.0f, TOL_V),
          "base 2·I: v = (20,0,0)");
    check(near(len3(sim0()->p[0].vel), 20.0f, TOL_V), "base 2·I: |v| = 2·speed");
}

static void test_escala_forma(void)
{
    const char *DISCO = "{\"type\":\"particles3d\",\"amount\":8,\"life\":40,\"explosiveness\":1,\"gravity\":[0,0,0],"
                        "\"speed\":{\"min\":0,\"max\":0},\"emission\":{\"shape\":\"sphere\",\"radius\":2,\"scale\":[1,0,1]}}";
    if (!load(3, "", DISCO)) return;
    vfx_seek(0);
    for (int i = 0; i < sim0()->count; i++) {
        const float *p = sim0()->p[i].pos;
        check(near(p[1], 0.0f, TOL) && len3(p) <= 2.0f + TOL, "sphere com scale [1,0,1]: disco plano em y=0");
    }
}

int main(void)
{
    test_escala_forma();
    test_escala_velocidade();
    test_formas_espalham();
    test_cone_spread();
    test_life_random();
    test_curvas_radial_damping();
    test_explosiveness_meio();
    test_randomness_emissao();
    test_gravidade_com_transform();
    test_sinal_da_rotacao();
    test_tick_igual_ao_seek();
    test_explosao();
    test_emissao_espacada();
    test_one_shot();
    test_prewarm();
    test_determinismo();
    test_formas();
    test_transform_emissao();
    test_direcao_e_velocidade();
    test_gravidade();
    test_damping();
    test_radial();
    test_curvas_e_cor();
    test_rampa_interpolada();
    test_curve_xyz();
    return ok ? 0 : 1;
}
