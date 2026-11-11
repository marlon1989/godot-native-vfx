/* Seed fixa por camada particles3d ("seed"), como use_fixed_seed + seed do GPUParticles3D do Godot: o sorteio da camada
 * vem só dessa seed, não da seed do efeito nem do índice. Duas camadas com a mesma seed e os mesmos parâmetros nascem nos
 * mesmos pontos (é o que tools/godot_ref/RunProjectile.gd faz com todos os filhos do prefab). Sem GPU. */
#include <stdio.h>
#include <string.h>
#include "vfx.h"
#include "vfx_particles3d.h"

static int ok = 1;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

#define CAMADA(EXTRA) "{\"type\":\"particles3d\",\"amount\":20,\"life\":40,\"explosiveness\":1,\"spread\":90," \
                      "\"speed\":{\"min\":1,\"max\":3},\"emission\":{\"shape\":\"sphere\",\"radius\":2}" EXTRA "}"

/* Carrega um efeito de seed `seed` com as camadas dadas e vai ao quadro 5; 0 = erro de carga. */
static int load(int seed, const char *camadas)
{
    char json[1200];
    snprintf(json, sizeof json, "{\"id\":\"t\",\"duration\":100,\"seed\":%d,\"layers\":[%s]}", seed, camadas);
    if (vfx_load_json(json) != 0) return 0;
    vfx_seek(5);
    return 1;
}

static int same_pool(const VfxSim3d *a, const VfxSim3d *b)
{
    return a->count == b->count && a->count > 0 && memcmp(a->p, b->p, (size_t)a->count * sizeof a->p[0]) == 0;
}

/* Sem "seed", cada camada sorteia pela seed do efeito e pelo índice: as duas diferem. Com a mesma "seed", coincidem. */
static void test_mesma_seed_coincide(void)
{
    check(load(1, CAMADA("") "," CAMADA("")), "carregar duas camadas sem seed");
    check(!same_pool(vfx_layer_sim3d(0), vfx_layer_sim3d(1)), "sem seed: as camadas sorteiam diferente");
    check(load(1, CAMADA(",\"seed\":7") "," CAMADA(",\"seed\":7")), "carregar duas camadas com seed 7");
    check(same_pool(vfx_layer_sim3d(0), vfx_layer_sim3d(1)), "mesma seed: as duas camadas coincidem");
    check(load(1, CAMADA(",\"seed\":7") "," CAMADA(",\"seed\":8")), "carregar camadas com seeds 7 e 8");
    check(!same_pool(vfx_layer_sim3d(0), vfx_layer_sim3d(1)), "seeds diferentes: as camadas diferem");
}

/* A seed da camada não depende da seed do efeito nem do índice da camada. */
static void test_independe_do_efeito_e_do_indice(void)
{
    static VfxSim3d a;
    check(load(1, CAMADA(",\"seed\":7")), "carregar camada com seed 7 no efeito de seed 1");
    a = *vfx_layer_sim3d(0);
    check(load(99, CAMADA("") "," CAMADA(",\"seed\":7")), "carregar a mesma camada no índice 1 do efeito de seed 99");
    check(same_pool(&a, vfx_layer_sim3d(1)), "seed da camada: mesmo sorteio em outro efeito e outro índice");
}

static void test_seed_invalida(void)
{
    check(!load(1, CAMADA(",\"seed\":-1")), "seed negativa é erro");
    check(strstr(vfx_last_error(), "layers[0].seed") != NULL, "o erro aponta layers[0].seed");
    check(!load(1, CAMADA(",\"seed\":1.5")), "seed fracionária é erro");
    check(!load(1, CAMADA(",\"seed\":\"7\"")), "seed texto é erro");
}

int main(void)
{
    test_mesma_seed_coincide();
    test_independe_do_efeito_e_do_indice();
    test_seed_invalida();
    return ok ? 0 : 1;
}
