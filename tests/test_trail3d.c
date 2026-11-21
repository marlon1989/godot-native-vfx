#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx.h"
#include "vfx_trail3d.h"

#define TOL 1e-4f

static int ok = 1;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

static int near(float a, float b) { return fabsf(a - b) <= TOL; }

static void texto(const char *camada, char *json, size_t n)
{
    snprintf(json, n, "{\"id\":\"t\",\"duration\":100,\"seed\":1,\"motion\":{\"velocity\":[0,0,-6]},\"layers\":[%s]}", camada);
}

static int load(const char *camada)
{
    char json[600];
    texto(camada, json, sizeof json);
    if (vfx_load_json(json) == 0) return 1;
    printf("FAIL carregar: %s\n", vfx_last_error());
    ok = 0;
    return 0;
}

static const char *CURTO = "{\"type\":\"trail3d\",\"length_seconds\":0.16}";
static const char *CURVA = "{\"type\":\"trail3d\",\"length_seconds\":0.16,\"curve\":[[0,1],[1,0]]}";

static void test_segmentos(void)
{
    const VfxTrailSim3d *s;
    if (!load(CURTO)) return;
    vfx_seek(10);
    s = vfx_layer_trail3d(0);
    check(s && s->count == 9, "9 segmentos guardados (N − 1, com N = 10)");
    check(s && near(s->seg[0].c[2], -0.2f) && near(s->seg[8].c[2], -1.0f), "z do mais velho -0,2 e do mais novo -1,0");
    check(s && near(s->seg[0].h[1], 1.0f) && near(s->seg[0].h[0], 0.0f) && near(s->seg[0].h[2], 0.0f),
          "meio-eixo é a coluna y da base (0,1,0)");
    vfx_seek(3);
    check(vfx_layer_trail3d(0)->count == 4, "no quadro 3, 4 segmentos");
}

static void test_sem_fita_com_um_segmento(void)
{
    VfxTrailVtx out[6 * (VFX_TRAIL3D_MAX - 1)];
    VfxEffect e;
    char json[600], err[VFX_ERR_LEN];
    if (!load(CURVA)) return;
    texto(CURVA, json, sizeof json);
    if (vfx_parse(json, &e, err, sizeof err)) {
        printf("FAIL parse: %s\n", err);
        ok = 0;
        return;
    }
    vfx_seek(0);
    VfxTrailView v = {&e.layers[0].as.trail3d, vfx_layer_trail3d(0), (Vector3){0, 0, 5}, 0};
    check(vfx_trail3d_strip(&v, out) == 0, "um segmento: nenhum vértice");
}

static void test_largura(void)
{
    VfxTrailVtx out[6 * (VFX_TRAIL3D_MAX - 1)];
    VfxEffect e;
    char json[600], err[VFX_ERR_LEN];
    const VfxTrailSim3d *s;
    int n;
    if (!load(CURVA)) return;
    texto(CURVA, json, sizeof json);
    if (vfx_parse(json, &e, err, sizeof err)) {
        printf("FAIL parse: %s\n", err);
        ok = 0;
        return;
    }
    vfx_seek(10);
    s = vfx_layer_trail3d(0);
    VfxTrailView v = {&e.layers[0].as.trail3d, s, (Vector3){0, 0, 5}, 10};
    n = vfx_trail3d_strip(&v, out);
    check(n == 48, "48 vértices: 8 faixas de 6 (9 segmentos)");
    check(near(out[0].p.z, s->seg[0].c[2]), "mais velho: a borda esquerda fica no centro em z");
    check(near(out[0].p.y, 1.0f / 9.0f) && near(out[1].p.y, -1.0f / 9.0f),
          "mais velho: largura 1/9 (curva em u = 8/9, amostra 56)");
    check(near(out[44].p.y, 1.0f) && near(out[46].p.y, -1.0f), "mais novo: largura cheia (y = +1 e -1)");
    check(near(out[0].scale, 1.0f / 9.0f) && near(out[44].scale, 1.0f),
          "scale do dewiggle acompanha a curva de largura");
}

static void test_scale_sem_curva(void)
{
    VfxTrailVtx out[6 * (VFX_TRAIL3D_MAX - 1)];
    VfxEffect e;
    char json[600], err[VFX_ERR_LEN];
    if (!load(CURTO)) return;
    texto(CURTO, json, sizeof json);
    if (vfx_parse(json, &e, err, sizeof err)) {
        check(0, err);
        return;
    }
    vfx_seek(4);
    VfxTrailView v = {&e.layers[0].as.trail3d, vfx_layer_trail3d(0), (Vector3){0, 0, 5}, 4};
    int n = vfx_trail3d_strip(&v, out);
    check(n > 0 && near(out[0].scale, 1.0f) && near(out[n - 1].scale, 1.0f),
          "sem curva: scale vale 1 em toda a fita");
}

static void test_determinismo(void)
{
    static VfxTrailSim3d a, b;
    if (!load(CURTO)) return;
    vfx_seek(30);
    a = *vfx_layer_trail3d(0);
    vfx_seek(0);
    vfx_play(0);
    for (int i = 0; i < 30; i++) vfx_tick();
    b = *vfx_layer_trail3d(0);
    check(a.count == 9, "determinismo: 9 segmentos no quadro 30");
    check(a.count == b.count && memcmp(a.seg, b.seg, (size_t)a.count * sizeof a.seg[0]) == 0,
          "determinismo: seek(30) = 30 ticks");
    vfx_seek(4);
    check(vfx_layer_trail3d(0)->count == 5, "seek(4) depois de seek(30): 5 segmentos, sem sobras");
}

int main(void)
{
    test_segmentos();
    test_sem_fita_com_um_segmento();
    test_largura();
    test_scale_sem_curva();
    test_determinismo();
    return ok ? 0 : 1;
}
