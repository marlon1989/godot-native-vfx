#include <math.h>
#include <stdio.h>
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

static int load(const char *raiz, const char *camada)
{
    char json[1024];
    snprintf(json, sizeof json, "{\"id\":\"t\",\"duration\":100,\"seed\":1,%s\"layers\":[%s]}", raiz, camada);
    if (vfx_load_json(json) == 0) return 1;
    printf("FAIL carregar: %s\n", vfx_last_error());
    ok = 0;
    return 0;
}

static const VfxSim3d *sim0(void) { return vfx_layer_sim3d(0); }

static void test_colisao(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":100,\"spread\":0,\"direction\":[1,-1,0],"
                         "\"speed\":{\"min\":60,\"max\":60},\"gravity\":[0,0,0],"
                         "\"transform\":[1,0,0,0,1,0,0,0,1,0,0.5,0],\"scale\":{\"min\":2,\"max\":2},"
                         "\"collision\":{\"bounce\":0.5,\"friction\":0.25}}";
    const float raiz2 = 0.70710678f;
    if (!load("\"floor\":0,", CAMADA)) return;
    vfx_seek(1);
    check(near(sim0()->p[0].pos[1], 0.0f, TOL), "colisão: não fica abaixo do chão");
    check(near(sim0()->p[0].vel[1], 0.5f * 60.0f * raiz2, TOL_V), "colisão: v.y = bounce·|v.y| = 21.2132");
    check(near(sim0()->p[0].vel[0], 0.75f * 60.0f * raiz2, TOL_V), "colisão: atrito 0.25 no x = 31.8198");
    check(near(sim0()->p[0].size[0], 1.40f, TOL), "colisão: base *= 0.70 reduz escala 2 para 1.40");
    if (!load("", CAMADA)) return;
    vfx_seek(2);
    check(sim0()->p[0].pos[1] < 0.0f, "sem chão: atravessa");
    check(near(sim0()->p[0].vel[1], -60.0f * raiz2, TOL_V), "sem chão: velocidade mantida");
    check(near(sim0()->p[0].size[0], 2.0f, TOL), "sem chão: escala 2 preservada");
}

static void test_chao_nao_zero(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":100,\"spread\":0,\"direction\":[1,-1,0],"
                         "\"speed\":{\"min\":60,\"max\":60},\"gravity\":[0,0,0],"
                         "\"transform\":[1,0,0,0,1,0,0,0,1,0,-1.5,0],\"collision\":{\"bounce\":0.5,\"friction\":0}}";
    const float raiz2 = 0.70710678f;
    if (!load("\"floor\":-2,", CAMADA)) return;
    vfx_seek(1);
    check(near(sim0()->p[0].pos[1], -2.0f, TOL), "chão -2: a partícula volta para -2");
    check(near(sim0()->p[0].vel[1], 0.5f * 60.0f * raiz2, TOL_V), "chão -2: quica com bounce 0.5");
}

static void test_chao_sem_collision(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":100,\"spread\":0,\"direction\":[0,-1,0],"
                         "\"speed\":{\"min\":60,\"max\":60},\"gravity\":[0,0,0],"
                         "\"transform\":[1,0,0,0,1,0,0,0,1,0,0.5,0]}";
    if (!load("\"floor\":0,", CAMADA)) return;
    vfx_seek(2);
    check(near(sim0()->p[0].pos[1], -1.5f, TOL), "chão sem collision: atravessa");
    check(near(sim0()->p[0].vel[1], -60.0f, TOL_V), "chão sem collision: velocidade mantida");
}

static void test_colisao_subindo_abaixo_do_chao(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":100,\"spread\":0,\"direction\":[0,1,0],"
                         "\"speed\":{\"min\":6,\"max\":6},\"gravity\":[0,0,0],\"scale\":{\"min\":2,\"max\":2},"
                         "\"transform\":[1,0,0,0,1,0,0,0,1,0,-0.5,0],\"collision\":{\"bounce\":0.5,\"friction\":0.25}}";
    if (!load("\"floor\":0,", CAMADA)) return;
    vfx_seek(1);
    check(near(sim0()->p[0].pos[1], 0.0f, TOL), "subindo abaixo do chão: corrige y para 0");
    check(near(sim0()->p[0].vel[1], 6.0f, TOL_V), "subindo abaixo do chão: mantém v.y = 6");
    check(near(sim0()->p[0].size[0], 2.0f, TOL), "subindo abaixo do chão: preserva escala 2");
}

static void test_colisao_deslizante_abaixo_do_chao(void)
{
    const char *CAMADA = "{\"type\":\"particles3d\",\"amount\":1,\"life\":100,\"spread\":0,\"direction\":[1,0,0],"
                         "\"speed\":{\"min\":6,\"max\":6},\"gravity\":[0,0,0],\"scale\":{\"min\":2,\"max\":2},"
                         "\"transform\":[1,0,0,0,1,0,0,0,1,0,-0.5,0],\"collision\":{\"bounce\":0.5,\"friction\":0.25}}";
    if (!load("\"floor\":0,", CAMADA)) return;
    vfx_seek(1);
    check(near(sim0()->p[0].pos[1], 0.0f, TOL), "fronteira v.y == 0: corrige y para 0");
    check(near(sim0()->p[0].vel[0], 6.0f, TOL_V), "fronteira v.y == 0: mantém v.x = 6 sem atrito");
    check(sim0()->p[0].vel[1] == 0.0f, "fronteira v.y == 0: mantém v.y = 0");
    check(near(sim0()->p[0].size[0], 2.0f, TOL), "fronteira v.y == 0: preserva escala 2");
}

static void test_colisao_limiar_quique(void)
{
    const char *FMT = "{\"type\":\"particles3d\",\"amount\":1,\"life\":100,\"spread\":0,\"direction\":[0,-1,0],"
                      "\"speed\":{\"min\":%.1f,\"max\":%.1f},\"gravity\":[0,0,0],"
                      "\"transform\":[1,0,0,0,1,0,0,0,1,0,-0.01,0],\"collision\":{\"bounce\":%.1f,\"friction\":0}}";
    char c[320];
    snprintf(c, sizeof c, FMT, 1.3, 1.3, 0.5);
    if (load("\"floor\":0,", c)) {
        vfx_seek(1);
        check(sim0()->p[0].vel[1] == 0.0f, "limiar bounce 0.5, |v.y| = 1.3 < 4/3: zera v.y");
    }
    snprintf(c, sizeof c, FMT, 1.4, 1.4, 0.5);
    if (load("\"floor\":0,", c)) {
        vfx_seek(1);
        check(near(sim0()->p[0].vel[1], 0.70f, TOL_V), "limiar bounce 0.5, |v.y| = 1.4 >= 4/3: quica 0.70");
    }
    snprintf(c, sizeof c, FMT, 1.0, 1.0, 1.0);
    if (load("\"floor\":0,", c)) {
        vfx_seek(1);
        check(near(sim0()->p[0].vel[1], 1.0f, TOL_V), "limiar bounce 1.0, |v.y| = 1.0 == th: quica 1.0");
    }
}

int main(void)
{
    test_colisao();
    test_chao_nao_zero();
    test_chao_sem_collision();
    test_colisao_subindo_abaixo_do_chao();
    test_colisao_deslizante_abaixo_do_chao();
    test_colisao_limiar_quique();
    return ok ? 0 : 1;
}
