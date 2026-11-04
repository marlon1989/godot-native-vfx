/* Fase 6H-H2: "glow.levels" (7 níveis do Godot; 2 números = níveis 6 e 7). Parser sem GPU; o esperado é escrito à mão. */
#include <stdio.h>
#include <string.h>
#include "vfx.h"

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

/* Efeito sem camadas com "glow" = o objeto dado (texto JSON). */
static int parse_glow(const char *glow, VfxEffect *e, char *err)
{
    char json[400];
    snprintf(json, sizeof json, "{\"id\":\"g\",\"duration\":60,\"seed\":1,\"layers\":[],\"glow\":%s}", glow);
    return vfx_parse(json, e, err, VFX_ERR_LEN);
}

/* Sem "levels": o padrão do Godot 4.7.2 que o demo grava, nos níveis 6 e 7 (índices 5 e 6). */
static int test_padrao(void)
{
    static VfxEffect e;
    char err[VFX_ERR_LEN];
    int ok = ck(parse_glow("{\"enabled\":true}", &e, err) == 0, "glow sem levels carrega");
    ok &= ck(e.glow.levels[0] == 0 && e.glow.levels[1] == 0 && e.glow.levels[2] == 0 && e.glow.levels[3] == 0 &&
                 e.glow.levels[4] == 0, "padrão: níveis 1 a 5 valem 0");
    return ok & ck(e.glow.levels[5] == 0.13f && e.glow.levels[6] == 0.25f, "padrão: níveis 6 e 7 valem 0,13 e 0,25");
}

/* Sete números: cada nível no seu índice, sem deslocamento. */
static int test_sete(void)
{
    static VfxEffect e;
    char err[VFX_ERR_LEN];
    int rc = parse_glow("{\"enabled\":true,\"levels\":[0,0.8,0.4,0.1,0,0.13,0.25]}", &e, err);
    int ok = ck(rc == 0, "7 números carregam");
    ok &= ck(e.glow.levels[0] == 0.0f && e.glow.levels[1] == 0.8f && e.glow.levels[2] == 0.4f && e.glow.levels[3] == 0.1f &&
                 e.glow.levels[4] == 0.0f, "7 números: níveis 1 a 5 no seu índice");
    return ok & ck(e.glow.levels[5] == 0.13f && e.glow.levels[6] == 0.25f, "7 números: níveis 6 e 7 no seu índice");
}

/* Dois números: são os níveis 6 e 7 (índices 5 e 6), e os outros ficam 0. */
static int test_dois(void)
{
    static VfxEffect e;
    char err[VFX_ERR_LEN];
    int ok = ck(parse_glow("{\"enabled\":true,\"levels\":[0.3,0.4]}", &e, err) == 0, "2 números carregam");
    for (int i = 0; i < 5; i++) ok &= ck(e.glow.levels[i] == 0.0f, "2 números: níveis 1 a 5 valem 0");
    return ok & ck(e.glow.levels[5] == 0.3f && e.glow.levels[6] == 0.4f, "2 números: [a,b] = níveis 6 e 7");
}

/* Recusa citando o campo. */
static int rejeita(const char *glow, const char *campo)
{
    static VfxEffect e;
    char err[VFX_ERR_LEN] = "";
    int rc = parse_glow(glow, &e, err);
    if (rc == 0 || !strstr(err, campo)) printf("  recusa esperada de %s: rc=%d err=\"%s\"\n", glow, rc, err);
    return rc != 0 && strstr(err, campo) != NULL;
}

static int test_recusas(void)
{
    int ok = ck(rejeita("{\"levels\":[1,2,3]}", "glow.levels"), "levels com 3 números");
    ok &= ck(rejeita("{\"levels\":[]}", "glow.levels"), "levels vazio");
    ok &= ck(rejeita("{\"levels\":[0,0,0,0,0,0]}", "glow.levels"), "levels com 6 números");
    ok &= ck(rejeita("{\"levels\":[0,0,0,0,0,0,0,0]}", "glow.levels"), "levels com 8 números");
    ok &= ck(rejeita("{\"levels\":[-0.1,0]}", "glow.levels"), "levels com peso negativo");
    ok &= ck(rejeita("{\"levels\":[0,0,0,0,0,0,-0.1]}", "glow.levels"), "levels de 7 com peso negativo");
    ok &= ck(rejeita("{\"levels\":\"0.1,0.2\"}", "glow.levels"), "levels em texto");
    ok &= ck(rejeita("{\"levels\":null}", "glow.levels"), "levels null");
    return ok & ck(rejeita("{\"levels\":[1e999,1]}", "glow.levels"), "levels com infinito");
}

/* VfxEffect com 7 níveis: cresce 44 B por VfxGlow; o teto é o do repositório (test_layers32: 220000). */
static int test_tamanho(void)
{
    size_t n = sizeof(VfxEffect);
    return ck(n >= 200000 && n <= 217100, "sizeof(VfxEffect) entre 200000 e 217100");
}

int main(void)
{
    int ok = test_padrao() & test_sete() & test_dois();
    ok &= test_recusas() & test_tamanho();
    return ok ? 0 : 1;
}
