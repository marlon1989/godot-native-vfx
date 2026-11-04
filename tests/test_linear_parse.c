/* Fase 6H-H1, parser (sem GPU): color_space na raiz, material.vertex_srgb, camadas 2D recusadas em linear, as fixtures
 * de tests/fixtures/6g (regeneradas) e as cópias do srgb em tests/fixtures/6h, e o tamanho de VfxEffect. Os erros são
 * "linha N: ..." com N contado à mão: a camada fica sempre na linha 6 de cada texto montado por monta(). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vfx.h"

_Static_assert(VFX_HDR_SCALE == 8, "H1: VFX_HDR_SCALE é 8 (o teto do tint linear depende dele)");
_Static_assert(VFX_MAX_LAYERS == 32, "H1: VFX_MAX_LAYERS é 32 (test_layers32 e o tamanho de VfxEffect)");

static int ok = 1;
static VfxEffect efeito; /* estático: VfxEffect tem ~217 KB */
static char err[VFX_ERR_LEN];

static void ck(int cond, const char *what)
{
    if (!cond) {
        ok = 0;
        printf("FAIL %s\n", what);
    }
}

/* Texto de um efeito com `cs` (o valor de color_space, já com aspas quando é string) e uma camada na linha 6. */
static void monta(char *buf, size_t n, const char *cs, const char *camada)
{
    snprintf(buf, n, "{\n\"id\":\"t\",\n\"duration\":10,\n\"seed\":1,\n\"color_space\":%s,\n\"layers\":[%s]\n}", cs, camada);
}

/* Espera erro "linha <linha>: " que cita `trecho`. 1 = assim foi. */
static int espera_erro(const char *json, int linha, const char *trecho, const char *what)
{
    char prefixo[32];
    int rc = vfx_parse(json, &efeito, err, sizeof err);
    int passou;
    snprintf(prefixo, sizeof prefixo, "linha %d: ", linha);
    passou = rc != 0 && strncmp(err, prefixo, strlen(prefixo)) == 0 && strstr(err, trecho) != NULL;
    if (!passou) printf("  erro obtido: rc=%d \"%s\" (esperado linha %d, trecho \"%s\")\n", rc, err, linha, trecho);
    ck(passou, what);
    return passou;
}

/* Espera o texto carregar sem erro. */
static int espera_ok(const char *json, const char *what)
{
    int rc = vfx_parse(json, &efeito, err, sizeof err);
    if (rc) printf("  erro: \"%s\"\n", err);
    ck(rc == 0, what);
    return rc == 0;
}

/* color_space: "linear" liga o modo, "srgb" e ausente são o padrão, e qualquer outro valor é erro na linha da chave. */
static void testa_color_space(void)
{
    char json[512];
    monta(json, sizeof json, "\"linear\"", "");
    if (espera_ok(json, "color_space linear carrega")) ck(efeito.linear == 1, "color_space linear liga efeito.linear");
    monta(json, sizeof json, "\"srgb\"", "");
    if (espera_ok(json, "color_space srgb carrega")) ck(efeito.linear == 0, "color_space srgb deixa efeito.linear em 0");
    snprintf(json, sizeof json, "{\n\"id\":\"t\",\n\"duration\":10,\n\"seed\":1,\n\"layers\":[]\n}");
    if (espera_ok(json, "sem color_space carrega")) ck(efeito.linear == 0, "sem color_space é srgb");
    monta(json, sizeof json, "\"LINEAR\"", "");
    espera_erro(json, 5, "color_space", "color_space \"LINEAR\" é recusado");
    monta(json, sizeof json, "\"\"", "");
    espera_erro(json, 5, "color_space", "color_space vazio é recusado");
    monta(json, sizeof json, "\"banana\"", "");
    espera_erro(json, 5, "color_space", "color_space \"banana\" é recusado");
    monta(json, sizeof json, "null", "");
    espera_erro(json, 5, "color_space", "color_space null é recusado");
    monta(json, sizeof json, "1", "");
    espera_erro(json, 5, "color_space", "color_space 1 é recusado");
}

/* A chave pode estar no fim do arquivo: o erro cita a linha dela, e o linear vale para as camadas mesmo assim. */
static void testa_color_space_no_fim(void)
{
    espera_erro("{\n\"id\":\"t\",\n\"duration\":10,\n\"seed\":1,\n\"layers\":[],\n\"color_space\":\"banana\"\n}", 6,
                "color_space", "color_space ruim no fim do arquivo: linha da chave");
    espera_erro("{\n\"id\":\"t\",\n\"duration\":10,\n\"seed\":1,\n\"layers\":[\n"
                "{\"type\":\"flash\",\"color\":\"#ffffff\",\"frames\":5}\n],\n\"color_space\":\"linear\"\n}", 6,
                "não é aceito com color_space", "linear no fim do arquivo recusa flash na camada");
}

/* material.vertex_srgb: bool opcional (padrão false). Não-bool é erro na linha da camada; com srgb não tem efeito. */
static void testa_vertex_srgb(void)
{
    char json[512];
    monta(json, sizeof json, "\"linear\"", "{\"type\":\"particles3d\",\"life\":60,\"material\":{\"vertex_srgb\":true}}");
    if (espera_ok(json, "vertex_srgb true carrega")) ck(efeito.layers[0].as.particles3d.vertex_srgb == 1, "vertex_srgb true");
    monta(json, sizeof json, "\"linear\"", "{\"type\":\"particles3d\",\"life\":60,\"material\":{\"vertex_srgb\":false}}");
    if (espera_ok(json, "vertex_srgb false carrega")) ck(efeito.layers[0].as.particles3d.vertex_srgb == 0, "vertex_srgb false");
    monta(json, sizeof json, "\"linear\"", "{\"type\":\"particles3d\",\"life\":60,\"material\":{\"blend\":\"add\"}}");
    if (espera_ok(json, "vertex_srgb ausente carrega")) ck(efeito.layers[0].as.particles3d.vertex_srgb == 0, "vertex_srgb ausente é false");
    monta(json, sizeof json, "\"srgb\"", "{\"type\":\"particles3d\",\"life\":60,\"material\":{\"vertex_srgb\":true}}");
    if (espera_ok(json, "vertex_srgb em srgb carrega, sem efeito")) ck(efeito.layers[0].as.particles3d.vertex_srgb == 1, "vertex_srgb com srgb");
    monta(json, sizeof json, "\"linear\"", "{\"type\":\"particles3d\",\"life\":60,\"material\":{\"vertex_srgb\":\"yes\"}}");
    espera_erro(json, 6, "vertex_srgb", "vertex_srgb \"yes\" é recusado");
}

/* Camadas 2D escrevem cor sRGB direto na cena: em linear são recusadas com a linha da camada; sem color_space, carregam. */
static void testa_camadas_2d(void)
{
    static const char *const CAMADAS[] = {
        "{\"type\":\"flipbook\",\"sheet\":\"x\",\"frames\":4,\"fps\":10}",
        "{\"type\":\"flash\",\"color\":\"#ffffff\",\"frames\":5}",
        "{\"type\":\"particles\",\"life\":{\"min\":10,\"max\":10}}",
        "{\"type\":\"trail\",\"width\":1,\"duration\":10}",
        "{\"type\":\"shader\",\"shader\":\"x\"}",
    };
    static const char *const NOMES[] = {"flipbook", "flash", "particles", "trail", "shader"};
    char json[512], what[160];
    for (int i = 0; i < 5; i++) {
        monta(json, sizeof json, "\"linear\"", CAMADAS[i]);
        snprintf(what, sizeof what, "camada %s recusada em linear, com a linha 6", NOMES[i]);
        espera_erro(json, 6, "não é aceito com color_space", what);
        monta(json, sizeof json, "\"srgb\"", CAMADAS[i]);
        snprintf(what, sizeof what, "camada %s aceita em srgb", NOMES[i]);
        espera_ok(json, what);
    }
}

/* Em linear, screen, particles3d e trail3d são aceitas (não escrevem cor 2D própria). */
static void testa_camadas_aceitas(void)
{
    static const char *const CAMADAS[] = {
        "{\"type\":\"screen\",\"amplitude\":0}",
        "{\"type\":\"particles3d\",\"life\":60}",
        "{\"type\":\"trail3d\",\"life\":60}",
    };
    char json[512];
    for (int i = 0; i < 3; i++) {
        monta(json, sizeof json, "\"linear\"", CAMADAS[i]);
        espera_ok(json, "camada aceita em linear");
    }
}

/* Fixtures: lê o texto de um arquivo; NULL se não abriu. */
static char *ler(const char *path)
{
    FILE *f = fopen(path, "rb");
    long n;
    char *s;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    s = malloc((size_t)n + 1);
    if (s) {
        n = (long)fread(s, 1, (size_t)n, f);
        s[n] = '\0';
    }
    fclose(f);
    return s;
}

/* Os 9 imports de tests/fixtures/6g carregam no parser real com color_space linear (a regeneração da 6H-H1). */
static void testa_fixtures_6g(void)
{
    static const char *const ARQ[] = {
        "import_Prefabs_AoE01", "import_Prefabs_AoE02", "import_Prefabs_vfx_Projectile01_Impact",
        "import_Prefabs_vfx_Projectile01_Muzzle", "import_Prefabs_vfx_Projectile02_Impact",
        "import_Prefabs_vfx_Projectile02_Muzzle", "import_Scenes_VFX_AoE", "import_Scenes_VFX_Projectile",
        "import_Scenes_VFX_Sparks",
    };
    char path[256], what[200];
    for (int i = 0; i < 9; i++) {
        char *txt;
        snprintf(path, sizeof path, "tests/fixtures/6g/%s.json", ARQ[i]);
        txt = ler(path);
        snprintf(what, sizeof what, "%s carrega com color_space linear", ARQ[i]);
        if (!txt) {
            ck(0, what);
            continue;
        }
        if (espera_ok(txt, what)) ck(efeito.linear == 1, what);
        free(txt);
    }
}

/* As cópias do srgb (tests/fixtures/6h/srgb) carregam como srgb: nenhuma tem color_space. */
static void testa_fixtures_6h_srgb(void)
{
    static const char *const ARQ[] = {"aura", "impacto", "projetil", "teste"};
    char path[256], what[200];
    for (int i = 0; i < 4; i++) {
        char *txt;
        snprintf(path, sizeof path, "tests/fixtures/6h/srgb/%s.json", ARQ[i]);
        txt = ler(path);
        snprintf(what, sizeof what, "%s (srgb) carrega como srgb", ARQ[i]);
        if (!txt) {
            ck(0, what);
            continue;
        }
        if (espera_ok(txt, what)) ck(efeito.linear == 0, what);
        free(txt);
    }
}

/* VfxEffect não pode crescer além de 217100 B: test_layers32 aceita a faixa 200000..220000 (H1 soma ~132 B). */
static void testa_tamanho(void)
{
    printf("sizeof(VfxEffect) = %lu\n", (unsigned long)sizeof(VfxEffect));
    ck(sizeof(VfxEffect) <= 217100, "T-H1-J6 sizeof(VfxEffect) <= 217100");
}

int main(void)
{
    testa_color_space();
    testa_color_space_no_fim();
    testa_vertex_srgb();
    testa_camadas_2d();
    testa_camadas_aceitas();
    testa_fixtures_6g();
    testa_fixtures_6h_srgb();
    testa_tamanho();
    return ok ? 0 : 1;
}
