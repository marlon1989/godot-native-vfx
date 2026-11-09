/* Faíscas do AoE01 (camada AnticipationParticles do prefab importado, tests/fixtures/6g) sozinhas, com a câmera e o
 * glow da VFX_AoE, a 640x360, contra o Godot 4.7.2 real em tests/fixtures/godot_ref/faiscas.json (ver o LEIAME).
 * Métrica reimplementada aqui, independente de tools/godot_ref/medir_faiscas.py: luma 0,299R+0,587G+0,114B;
 * M = luma >= luma(24,24,32) + 60; A = |M|. Limiar 60 (com 40 o halo do glow entra em M) e quadros 25, 33 e 38 (q38
 * é a cauda; em q45 o Godot já não tem faísca). Revisão 5 (2026-11-09), fixada antes de medir: seeds s_k = 100000 k + 7,
 * k = 1..48, dos dois lados ("seed": s no efeito; use_fixed_seed e seed = s no Godot); por quadro, Ā = média das 48
 * áreas; critério |Ā_nossa/Ā_godot - 1| <= 0,15; pré-condição: erro-padrão relativo do Godot (DP amostral / sqrt(48) /
 * Ā_godot) <= 5%. A revisão 4 (24 seeds) não comportava a cauda: SE do Godot de 5,5% em q38. Seeds espaçadas porque
 * no Godot a partícula n com seed s+1 sorteia o mesmo que a n+1 com seed s, e as seeds 1 a 12 da revisão 3 valiam uma
 * amostra só. Na revisão 2 o critério era |A/A_godot - 1| <= 20% com a seed 1 só. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "cJSON.h"
#include "harness.h"

#define REF "tests/fixtures/godot_ref/faiscas.json"
#define CENA "tests/fixtures/6g/import_Scenes_VFX_AoE.json"
#define PREFAB "tests/fixtures/6g/import_Prefabs_AoE01.json"
#define CAMADA "AnticipationParticles"
#define LIMIAR 60
#define TOL_REL 0.15
#define SE_MAX 0.05
#define N_SEEDS 48  /* seeds 100000 k + 7, k = 1..48 */
#define N_QUADROS 3 /* quadros 25, 33 e 38 */
#define SEED(i) (100000 * ((i) + 1) + 7) /* seed do índice i = k - 1 */

typedef struct {
    int quadro;
    int nossa[N_SEEDS], godot[N_SEEDS]; /* área A por seed (índice i = k - 1) */
} Quadro;

static int ok = 1;
static RenderTexture2D cena, saida;
static Texture2D sprite; /* vazio (id 0): a cena do Godot não tem o sprite do palco, só o fundo 24,24,32 */

static void ck(int cond, const char *what, int quadro)
{
    if (cond) return;
    ok = 0;
    printf("FAIL %s no quadro %d\n", what, quadro);
}

static cJSON *ler_json(const char *path)
{
    char *t = LoadFileText(path);
    cJSON *j = t ? cJSON_Parse(t) : NULL;
    UnloadFileText(t);
    if (!j) printf("FAIL não leu %s\n", path);
    return j;
}

static double num(const cJSON *o, const char *k) { return cJSON_GetNumberValue(cJSON_GetObjectItem(o, k)); }

static void carregar_shaders(void)
{
    FilePathList fs = LoadDirectoryFilesEx("shaders", ".fs", false);
    for (unsigned i = 0; i < fs.count; i++) {
        char *t = LoadFileText(fs.paths[i]);
        if (t && vfx_load_shader(GetFileNameWithoutExt(fs.paths[i]), t)) printf("shader: %s\n", vfx_last_error());
        UnloadFileText(t);
    }
    UnloadDirectoryFiles(fs);
}

/* Remove do prefab toda camada que não seja a das faíscas; devolve quantas ficaram. */
static int so_faiscas(cJSON *e)
{
    cJSON *layers = cJSON_GetObjectItem(e, "layers");
    for (int i = cJSON_GetArraySize(layers) - 1; i >= 0; i--) {
        const cJSON *nome = cJSON_GetObjectItem(cJSON_GetArrayItem(layers, i), "name");
        if (!cJSON_IsString(nome) || strcmp(nome->valuestring, CAMADA)) cJSON_DeleteItemFromArray(layers, i);
    }
    return cJSON_GetArraySize(layers);
}

/* AoE01 só com as faíscas, seed `seed`, + câmera e glow da cena VFX_AoE, carregado no runtime. 0 = ok. */
static int carregar_faiscas(const cJSON *aoe, int seed)
{
    cJSON *e = ler_json(PREFAB);
    if (!e) return 1;
    int n = so_faiscas(e);
    int trocou = cJSON_ReplaceItemInObject(e, "seed", cJSON_CreateNumber(seed));
    cJSON_AddItemToObject(e, "camera", cJSON_Duplicate(cJSON_GetObjectItem(aoe, "camera"), 1));
    cJSON_AddItemToObject(e, "glow", cJSON_Duplicate(cJSON_GetObjectItem(aoe, "glow"), 1));
    char *texto = cJSON_PrintUnformatted(e);
    int r = n == 1 && trocou ? vfx_load_json(texto) : 1;
    if (r) printf("FAIL carga das faíscas seed %d (%d camadas %s): %s\n", seed, n, CAMADA, vfx_last_error());
    cJSON_free(texto);
    cJSON_Delete(e);
    if (!r) vfx_seek(0); /* vfx_load_json mantém o frame (gotcha load-json-mantem-frame) */
    return r;
}

static double luma(Color c) { return 0.299 * c.r + 0.587 * c.g + 0.114 * c.b; }

static int area(Image img)
{
    int a = 0;
    double corte = luma((Color){24, 24, 32, 255}) + LIMIAR;
    for (int i = 0; i < img.width * img.height; i++) a += luma(((Color *)img.data)[i]) >= corte;
    return a;
}

/* Área no quadro q como o main.c desenha: palco + efeito na cena half float, pós (glow, encode sRGB) na saída. */
static int medir_quadro(int q)
{
    vfx_seek(q);
    BeginTextureMode(cena);
    stage_draw(sprite, WIDTH, HEIGHT);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(cena, saida);
    Image img = LoadImageFromTexture(saida.texture);
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    int a = area(img);
    UnloadImage(img);
    return a;
}

static double media(const int v[])
{
    double s = 0.0;
    for (int i = 0; i < N_SEEDS; i++) s += v[i];
    return s / N_SEEDS;
}

/* Erro-padrão relativo da média: DP amostral / sqrt(N) / média. */
static double se_rel(const int v[])
{
    double m = media(v), q = 0.0;
    for (int i = 0; i < N_SEEDS; i++) q += (v[i] - m) * (v[i] - m);
    return sqrt(q / (N_SEEDS - 1)) / sqrt(N_SEEDS) / m;
}

/* Quadro e as 48 áreas do Godot de uma medida do faiscas.json. 0 = ok. */
static int ler_medida(const cJSON *m, Quadro *qd)
{
    const cJSON *areas = cJSON_GetObjectItem(m, "areas");
    if (isnan(num(m, "quadro")) || cJSON_GetArraySize(areas) != N_SEEDS) return 1;
    qd->quadro = (int)num(m, "quadro");
    for (int i = 0; i < N_SEEDS; i++) {
        const cJSON *a = cJSON_GetArrayItem(areas, i);
        if (!cJSON_IsNumber(a)) return 1;
        qd->godot[i] = a->valueint;
    }
    return 0;
}

/* Confere os parâmetros fixados da revisão 5 e lê os quadros; devolve quantos leu. */
static int ler_ref(const cJSON *ref, Quadro qs[])
{
    const cJSON *seeds = cJSON_GetObjectItem(ref, "seeds"), *m;
    int n = 0;
    ck(num(ref, "revisao") == 5, "faiscas.json não é a revisão 5 (média de 48 seeds espaçadas)", 0);
    ck(num(ref, "limiar") == LIMIAR, "limiar do faiscas.json difere do teste", 0);
    ck(fabs(num(ref, "tolerancia") - TOL_REL) < 1e-9, "tolerância do faiscas.json difere do teste", 0);
    ck(fabs(num(ref, "se_max") - SE_MAX) < 1e-9, "se_max do faiscas.json difere do teste", 0);
    ck(cJSON_GetArraySize(seeds) == N_SEEDS, "faiscas.json não tem 48 seeds", 0);
    for (int i = 0; i < cJSON_GetArraySize(seeds); i++)
        ck(cJSON_GetNumberValue(cJSON_GetArrayItem(seeds, i)) == SEED(i), "seeds do faiscas.json não são 100000k+7", 0);
    cJSON_ArrayForEach(m, cJSON_GetObjectItem(ref, "medidas")) {
        int ruim = n == N_QUADROS || ler_medida(m, &qs[n]);
        ck(!ruim, "medida do faiscas.json malformada ou sobrando", n);
        if (ruim) return 0;
        n++;
    }
    ck(n == N_QUADROS, "faiscas.json não tem as 3 medidas", n);
    return n;
}

/* Nosso lado: para cada uma das 48 seeds, carrega as faíscas e mede todos os quadros. 0 = ok. */
static int medir_nossas(const cJSON *aoe, Quadro qs[], int nq)
{
    for (int i = 0; i < N_SEEDS; i++) {
        if (carregar_faiscas(aoe, SEED(i))) return 1;
        for (int k = 0; k < nq; k++) qs[k].nossa[i] = medir_quadro(qs[k].quadro);
    }
    return 0;
}

static void imprimir_areas(const char *lado, const int v[])
{
    printf("  %s:", lado);
    for (int i = 0; i < N_SEEDS; i++) printf(" %d", v[i]);
    printf("\n");
}

static void comparar(const Quadro *qd)
{
    double mn = media(qd->nossa), mg = media(qd->godot), se = se_rel(qd->godot);
    double razao = mn / mg;
    printf("faíscas q%d, áreas por seed 100000k+7, k = 1..48:\n", qd->quadro);
    imprimir_areas("nossa", qd->nossa);
    imprimir_areas("Godot", qd->godot);
    printf("  média nossa %.2f | média Godot %.2f (SE %.2f%%) | razão %.3f (aceita 1 ± %.2f)\n", mn, mg, 100.0 * se,
           razao, TOL_REL);
    ck(mg > 0, "média de A do Godot é zero no faiscas.json", qd->quadro);
    ck(se <= SE_MAX, "erro-padrão do Godot passa de 5% da média", qd->quadro);
    ck(fabs(razao - 1.0) <= TOL_REL, "média da área das faíscas fora de 15% da do Godot", qd->quadro);
}

int main(void)
{
    Quadro qs[N_QUADROS];
    cJSON *ref = ler_json(REF), *aoe = ler_json(CENA);
    if (!ref || !aoe) return 1;
    if (!gpu_open("godot_faiscas")) return SKIP_CODE;
    cena = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    saida = LoadRenderTexture(WIDTH, HEIGHT);
    carregar_shaders();
    int nq = ler_ref(ref, qs);
    if (nq == 0 || medir_nossas(aoe, qs, nq)) ok = 0;
    else
        for (int k = 0; k < nq; k++) comparar(&qs[k]);
    UnloadRenderTexture(cena);
    UnloadRenderTexture(saida);
    CloseWindow();
    cJSON_Delete(ref);
    cJSON_Delete(aoe);
    return ok ? 0 : 1;
}
