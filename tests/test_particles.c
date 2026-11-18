/* Fase 2: simulação de partículas (burst, vida, velocidade, gravidade, rate, seed) e
 * re-simulação determinística por tick, seek e volta do loop. Desenho offscreen da posição e do blend. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx_particles.h"
#include "harness.h"

static int ok = 1;
static VfxSim sim, other;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

/* Camada de partículas (seed do efeito = seed) com os campos extras de `extra`. */
static void layer(const char *extra, unsigned int seed, VfxEffect *e)
{
    char json[700], err[VFX_ERR_LEN];
    snprintf(json, sizeof json, "{\"id\":\"p\",\"duration\":20,\"seed\":%u,\"layers\":["
             "{\"type\":\"particles\",%s}]}", seed, extra);
    if (vfx_parse(json, e, err, sizeof err)) printf("FAIL parse: %s\n", err);
}

/* Roda a simulação da camada 0 de elapsed 0 até `last`. */
static void run(VfxSim *s, const VfxEffect *e, int last)
{
    vfx_sim_reset(s, e->seed, 0);
    for (int i = 0; i <= last; i++) vfx_sim_step(s, &e->layers[0].as.particles, i);
}

static int same_state(const VfxSim *a, const VfxSim *b)
{
    return a->count == b->count && memcmp(a->p, b->p, a->count * sizeof a->p[0]) == 0;
}

static void test_burst_and_life(void)
{
    VfxEffect e;
    layer("\"burst\":30,\"life\":{\"min\":8,\"max\":16},\"speed\":{\"min\":120,\"max\":260}", 1, &e);
    run(&sim, &e, 0);
    check(sim.count == 30, "burst 30 -> 30 vivas no frame 0");
    run(&sim, &e, 7);
    check(sim.count == 30, "todas vivas antes de life.min");
    run(&sim, &e, 16);
    check(sim.count == 0, "nenhuma viva depois de life.max");
    layer("\"burst\":30,\"max_particles\":10,\"life\":{\"min\":8,\"max\":16}", 1, &e);
    run(&sim, &e, 0);
    check(sim.count == 10, "max_particles limita o burst");
}

static void test_motion(void)
{
    VfxEffect e;
    /* speed 60 px/s, angle 0: 29 passos depois de nascer, x = 60 * 29/60 = 29. */
    layer("\"burst\":5,\"life\":{\"min\":100,\"max\":100},\"speed\":{\"min\":60,\"max\":60},"
          "\"angle\":{\"min\":0,\"max\":0},\"x\":7,\"y\":-3", 1, &e);
    run(&sim, &e, 29);
    check(sim.count == 5 && fabsf(sim.p[0].x - 29.0f) < 1e-3f && fabsf(sim.p[0].y) < 1e-3f, "velocidade");
    /* gravity 100 px/s² parada: y = 100/3600 * n(n+1)/2, n = 29 -> 12,0833. */
    layer("\"burst\":5,\"life\":{\"min\":100,\"max\":100},\"gravity\":{\"min\":100,\"max\":100}", 1, &e);
    run(&sim, &e, 29);
    check(sim.count == 5 && fabsf(sim.p[0].y - 12.0833f) < 1e-3f, "gravidade positiva aumenta y");
    check(fabsf(sim.p[0].x) < 1e-3f, "gravidade não mexe em x");
}

static void test_curves(void)
{
    VfxEffect e;
    /* speed 60 com curva [[0,1],[1,0]], life 100: x = soma de (1 - i/63), i = (int)(k/100*63 + 0,5),
     * k = 1..29 -> 24,6508 (sem curva seria 29). */
    layer("\"burst\":1,\"life\":{\"min\":100,\"max\":100},\"angle\":{\"min\":0,\"max\":0},"
          "\"speed\":{\"min\":60,\"max\":60,\"curve\":[[0,1],[1,0]]}", 1, &e);
    run(&sim, &e, 29);
    check(sim.count == 1 && fabsf(sim.p[0].x - 24.6508f) < 1e-3f, "curva de speed multiplica a velocidade");
    /* curva de gravity zerada: a gravidade não age (sem curva, y seria 12,0833). */
    layer("\"burst\":1,\"life\":{\"min\":100,\"max\":100},"
          "\"gravity\":{\"min\":100,\"max\":100,\"curve\":[[0,0]]}", 1, &e);
    run(&sim, &e, 29);
    check(sim.count == 1 && fabsf(sim.p[0].y) < 1e-6f, "curva de gravity multiplica a gravidade");
}

static void test_rate(void)
{
    VfxEffect e;
    layer("\"rate\":60,\"life\":{\"min\":100,\"max\":100}", 1, &e);
    run(&sim, &e, 9);
    check(sim.count == 10, "rate 60 -> 1 por frame (10 em 10 frames)");
    layer("\"rate\":30,\"life\":{\"min\":100,\"max\":100}", 1, &e);
    run(&sim, &e, 9);
    check(sim.count == 5, "rate 30 -> 1 a cada 2 frames (5 em 10 frames)");
}

static void test_seed(void)
{
    VfxEffect a, b, c;
    const char *f = "\"burst\":30,\"life\":{\"min\":8,\"max\":16},\"speed\":{\"min\":120,\"max\":260}";
    layer(f, 1, &a);
    layer(f, 1, &b);
    layer(f, 2, &c);
    run(&sim, &a, 5);
    run(&other, &b, 5);
    check(same_state(&sim, &other), "mesma seed -> posições idênticas");
    run(&other, &c, 5);
    check(!same_state(&sim, &other), "seed diferente -> posições diferentes");
}

static const char *EFFECT =
    "{\"id\":\"p\",\"duration\":20,\"seed\":9,\"layers\":["
    "{\"type\":\"particles\",\"start\":2,\"burst\":30,\"rate\":20,\"life\":{\"min\":8,\"max\":16},"
    "\"speed\":{\"min\":120,\"max\":260},\"gravity\":{\"min\":50,\"max\":90}}]}";

static void test_replay(void)
{
    static VfxSim at5;
    check(vfx_load_json(EFFECT) == 0, "carregar efeito");
    vfx_play(1);
    for (int i = 0; i < 5; i++) vfx_tick();
    at5 = *vfx_layer_sim(0);
    check(at5.count > 30, "tick: burst + rate vivos no frame 5");
    for (int i = 0; i < 15; i++) vfx_tick();
    check(vfx_frame() == 0 && vfx_layer_sim(0)->count == 0, "volta do loop: camada com start 2 ainda vazia");
    for (int i = 0; i < 5; i++) vfx_tick();
    check(same_state(&at5, vfx_layer_sim(0)), "cada volta do loop é igual");
    vfx_seek(0);
    check(vfx_layer_sim(0)->count == 0, "seek(0): nada nascido ainda");
    vfx_seek(5);
    check(same_state(&at5, vfx_layer_sim(0)), "seek(5) = 5 ticks");
    vfx_seek(7);
    check(!same_state(&at5, vfx_layer_sim(0)), "seek(7) difere do frame 5");
    vfx_seek(5);
    check(same_state(&at5, vfx_layer_sim(0)), "seek para trás re-simula");
}

/* Duas partículas opacas sobrepostas por camada. Com add, fundo + 2 * cor; com alpha, só a cor. */
static int test_blend(void)
{
    const char *particles = "\"type\":\"particles\",\"burst\":2,\"life\":{\"min\":8,\"max\":8},"
                            "\"color\":{\"gradient\":[[0,\"#204060\"]]}";
    char json[600];
    snprintf(json, sizeof json, "{\"id\":\"blend\",\"duration\":8,\"seed\":2,\"layers\":["
             "{%s,\"x\":-12,\"blend\":\"add\"},{%s,\"x\":12}]}", particles, particles);
    if (vfx_load_json(json)) {
        printf("FAIL blend: %s\n", vfx_last_error());
        return 0;
    }
    vfx_seek(0);
    RenderTexture2D rt = LoadRenderTexture(64, 32);
    Image img = frame_2d(rt, (Color){16, 24, 32, 255});
    int added = same_rgb(GetImageColor(img, 20, 16), (Color){80, 152, 224, 255}, "particles add");
    int restored = same_rgb(GetImageColor(img, 44, 16), (Color){32, 64, 96, 255}, "particles após add");
    UnloadImage(img);
    UnloadRenderTexture(rt);
    return added && restored;
}

int main(void)
{
    if (!gpu_open("test_particles")) return SKIP_CODE;
    int rendered = test_position_2d(PARTICLES_2D, ",\"x\":0,\"y\":0,\"blend\":\"alpha\"") && test_blend();
    CloseWindow();
    if (!rendered) return 1;
    test_burst_and_life();
    test_motion();
    test_curves();
    test_rate();
    test_seed();
    test_replay();
    return ok ? 0 : 1;
}
