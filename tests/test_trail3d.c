/* Fase 6E: simulação do rastro 3D (segmentos do emissor) e geometria da fita, sem GPU. Emissor com velocity (0,0,-6):
 * 0,1 por quadro em z. Os segmentos e larguras esperados são contas à mão, não saem da simulação. */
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

/* Texto do efeito (duração 100, velocity [0,0,-6]) com a camada dada. */
static void texto(const char *camada, char *json, size_t n)
{
    snprintf(json, n, "{\"id\":\"t\",\"duration\":100,\"seed\":1,\"motion\":{\"velocity\":[0,0,-6]},\"layers\":[%s]}", camada);
}

/* Carrega o efeito no runtime. Erro de carga é falha do teste. */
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

/* 0,16 s = N = 10 quadros. O GPUTrail desenha N − 1 = 9 segmentos: no quadro 10 estão os quadros 2 a 10, com
 * z = -0,2 (o mais velho) até -1,0 (o mais novo). */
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

/* Com um segmento não há fita: a geometria sai vazia. */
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

/* Largura = meio-eixo × curva(u), u = idade/(N-1). Com [[0,1],[1,0]] e N = 10: o mais velho tem idade 8, u = 8/9, e
 * a curva da amostra k = round(8/9 · 63) = 56 vale 1 − 56/63 = 1/9. O mais novo (u = 0) tem a largura cheia. A fita
 * tem 8 faixas de 6 vértices (9 segmentos). */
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
}

/* Mesmo estado pelo seek e pelo tick: os segmentos guardados são iguais bit a bit. */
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
    /* Depois de um estado cheio, seek(4) tem só 5 segmentos: nada da simulação anterior pode sobrar. */
    vfx_seek(4);
    check(vfx_layer_trail3d(0)->count == 5, "seek(4) depois de seek(30): 5 segmentos, sem sobras");
}

int main(void)
{
    test_segmentos();
    test_sem_fita_com_um_segmento();
    test_largura();
    test_determinismo();
    return ok ? 0 : 1;
}
