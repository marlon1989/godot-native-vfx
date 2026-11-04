/* T4: AoE01 e AoE02 (prefabs importados, tests/fixtures/6g) com a câmera e o glow da VFX_AoE, a 640x360, contra as
 * medidas do Godot 4.7.2 real em tests/fixtures/godot_ref/aoe.json (ver o LEIAME). A métrica é reimplementada aqui,
 * independente de tools/godot_ref/medir.py: luma 0,299R+0,587G+0,114B; S = luma >= máx-2; centroide de S (y de cima);
 * pico = média 7x7 no centroide arredondado. Tolerâncias fixadas antes de medir: ±6 por canal, ±2 px. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "cJSON.h"
#include "harness.h"
#include "rlgl.h"

#define REF "tests/fixtures/godot_ref/aoe.json"
#define CENA "tests/fixtures/6g/import_Scenes_VFX_AoE.json"
#define TOL_COR 6
#define TOL_POS 2.0
#define MIN_MEDIDAS 4 /* AoE01 e AoE02, quadros 70 e 90 */

typedef struct { int r, g, b; double cx, cy; } Medida;

static int ok = 1;
static RenderTexture2D cena, saida;
static Texture2D sprite;

static void ck(int cond, const char *what, const char *efeito, int quadro)
{
    if (cond) return;
    ok = 0;
    printf("FAIL %s em %s quadro %d\n", what, efeito, quadro);
}

static cJSON *ler_json(const char *path)
{
    char *t = LoadFileText(path);
    cJSON *j = t ? cJSON_Parse(t) : NULL;
    UnloadFileText(t);
    if (!j) printf("FAIL não leu %s\n", path);
    return j;
}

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

/* Prefab importado + camera e glow da cena VFX_AoE, carregado no runtime. 0 = ok. */
static int carregar_efeito(const char *efeito, const cJSON *aoe)
{
    char path[128];
    snprintf(path, sizeof path, "tests/fixtures/6g/import_Prefabs_%s.json", efeito);
    cJSON *e = ler_json(path);
    if (!e) return 1;
    cJSON_AddItemToObject(e, "camera", cJSON_Duplicate(cJSON_GetObjectItem(aoe, "camera"), 1));
    cJSON_AddItemToObject(e, "glow", cJSON_Duplicate(cJSON_GetObjectItem(aoe, "glow"), 1));
    char *texto = cJSON_PrintUnformatted(e);
    int r = vfx_load_json(texto);
    if (r) printf("FAIL carga de %s: %s\n", efeito, vfx_last_error());
    cJSON_free(texto);
    cJSON_Delete(e);
    return r;
}

static double luma(Color c) { return 0.299 * c.r + 0.587 * c.g + 0.114 * c.b; }

/* Pixel (x, y) com y de cima para baixo; a imagem da render texture vem invertida. */
static Color px(Image img, int x, int y) { return ((Color *)img.data)[(img.height - 1 - y) * img.width + x]; }

static void centroide(Image img, Medida *m)
{
    double mx = 0, sx = 0, sy = 0;
    int n = 0;
    for (int y = 0; y < img.height; y++)
        for (int x = 0; x < img.width; x++) mx = fmax(mx, luma(px(img, x, y)));
    for (int y = 0; y < img.height; y++)
        for (int x = 0; x < img.width; x++) {
            if (luma(px(img, x, y)) < mx - 2) continue;
            sx += x;
            sy += y;
            n++;
        }
    m->cx = sx / n;
    m->cy = sy / n;
}

static void pico(Image img, Medida *m)
{
    int x0 = (int)lround(m->cx), y0 = (int)lround(m->cy), n = 0;
    double s[3] = {0, 0, 0};
    for (int y = y0 - 3; y <= y0 + 3; y++)
        for (int x = x0 - 3; x <= x0 + 3; x++) {
            if (x < 0 || y < 0 || x >= img.width || y >= img.height) continue;
            Color c = px(img, x, y);
            s[0] += c.r;
            s[1] += c.g;
            s[2] += c.b;
            n++;
        }
    m->r = (int)lround(s[0] / n);
    m->g = (int)lround(s[1] / n);
    m->b = (int)lround(s[2] / n);
}

/* Quadro q como o main.c desenha: palco + efeito na cena half float, pós (glow, encode sRGB) na saída. */
static Medida medir_quadro(int q)
{
    Medida m;
    vfx_seek(q);
    BeginTextureMode(cena);
    stage_draw(sprite, WIDTH, HEIGHT);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(cena, saida);
    Image img = LoadImageFromTexture(saida.texture);
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    centroide(img, &m);
    pico(img, &m);
    UnloadImage(img);
    return m;
}

static int perto(double a, double b, double tol) { return fabs(a - b) <= tol; }

static void comparar(const cJSON *ref, const cJSON *aoe)
{
    const char *efeito = cJSON_GetObjectItem(ref, "efeito")->valuestring;
    int q = cJSON_GetObjectItem(ref, "quadro")->valueint;
    const cJSON *p = cJSON_GetObjectItem(ref, "pico"), *c = cJSON_GetObjectItem(ref, "centroide");
    if (carregar_efeito(efeito, aoe)) {
        ok = 0;
        return;
    }
    Medida m = medir_quadro(q);
    printf("%s q%d: nosso (%d,%d,%d) (%.2f,%.2f) | Godot (%d,%d,%d) (%.2f,%.2f)\n", efeito, q, m.r, m.g, m.b, m.cx, m.cy,
           cJSON_GetArrayItem(p, 0)->valueint, cJSON_GetArrayItem(p, 1)->valueint, cJSON_GetArrayItem(p, 2)->valueint,
           cJSON_GetArrayItem(c, 0)->valuedouble, cJSON_GetArrayItem(c, 1)->valuedouble);
    ck(perto(m.r, cJSON_GetArrayItem(p, 0)->valueint, TOL_COR), "pico R", efeito, q);
    ck(perto(m.g, cJSON_GetArrayItem(p, 1)->valueint, TOL_COR), "pico G", efeito, q);
    ck(perto(m.b, cJSON_GetArrayItem(p, 2)->valueint, TOL_COR), "pico B", efeito, q);
    ck(perto(m.cx, cJSON_GetArrayItem(c, 0)->valuedouble, TOL_POS), "centroide x", efeito, q);
    ck(perto(m.cy, cJSON_GetArrayItem(c, 1)->valuedouble, TOL_POS), "centroide y", efeito, q);
}

static void comparar_todas(const cJSON *ref, const cJSON *aoe)
{
    const cJSON *medidas = cJSON_GetObjectItem(ref, "medidas"), *m;
    int n = 0;
    cJSON_ArrayForEach(m, medidas) {
        comparar(m, aoe);
        n++;
    }
    ck(n >= MIN_MEDIDAS, "aoe.json tem as 4 medidas", "aoe.json", n);
}

int main(void)
{
    cJSON *ref = ler_json(REF), *aoe = ler_json(CENA);
    if (!ref || !aoe) return 1;
    if (!gpu_open("godot_ref")) return SKIP_CODE;
    sprite = LoadTexture("sprites/teste.png");
    cena = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    saida = LoadRenderTexture(WIDTH, HEIGHT);
    carregar_shaders();
    comparar_todas(ref, aoe);
    UnloadRenderTexture(cena);
    UnloadRenderTexture(saida);
    UnloadTexture(sprite);
    CloseWindow();
    cJSON_Delete(ref);
    cJSON_Delete(aoe);
    return ok ? 0 : 1;
}
