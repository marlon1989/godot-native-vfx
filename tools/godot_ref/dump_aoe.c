/* MF1: grava os quadros q0..q1 do AoE01 (prefab importado, tests/fixtures/6g) inteiro (ALL) ou com uma camada só, com a
 * seed pedida ("seed" no JSON do efeito, como tests/test_godot_faiscas.c) e a câmera e o glow da VFX_AoE, a 640x360,
 * como o main.c desenha (palco sem sprite, fundo 24,24,32), para comparar com o filme do Godot (RunRef.gd) em
 * tools/godot_ref/comparar_aoe.py. Arquivos <pasta>/f%08d.png, o mesmo nome do --write-movie <pasta>/f.png do Godot;
 * a pasta tem de existir. Não é teste (fora do ctest) e só existe no preset desktop.
 * Uso, na raiz do repositório: build/desktop/dump_aoe <camada|ALL> <seed> <q0> <q1> <pasta> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "harness.h"

#define CENA "tests/fixtures/6g/import_Scenes_VFX_AoE.json"
#define PREFAB "tests/fixtures/6g/import_Prefabs_AoE01.json"

static RenderTexture2D cena, saida;
static Texture2D sprite; /* vazio (id 0): a cena do Godot não tem o sprite do palco, só o fundo 24,24,32 */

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

/* Remove do prefab toda camada que não seja `camada` (ALL mantém todas); devolve quantas ficaram. */
static int so_camada(cJSON *e, const char *camada)
{
    cJSON *layers = cJSON_GetObjectItem(e, "layers");
    if (!strcmp(camada, "ALL")) return cJSON_GetArraySize(layers);
    for (int i = cJSON_GetArraySize(layers) - 1; i >= 0; i--) {
        const cJSON *nome = cJSON_GetObjectItem(cJSON_GetArrayItem(layers, i), "name");
        if (!cJSON_IsString(nome) || strcmp(nome->valuestring, camada)) cJSON_DeleteItemFromArray(layers, i);
    }
    return cJSON_GetArraySize(layers);
}

/* Prefab `e` reduzido a `camada`, com a seed e a câmera e o glow da cena `aoe`, carregado no runtime. 0 = ok. */
static int montar(cJSON *e, const cJSON *aoe, const char *camada, int seed)
{
    int n = so_camada(e, camada);
    int trocou = cJSON_ReplaceItemInObject(e, "seed", cJSON_CreateNumber(seed));
    cJSON_AddItemToObject(e, "camera", cJSON_Duplicate(cJSON_GetObjectItem(aoe, "camera"), 1));
    cJSON_AddItemToObject(e, "glow", cJSON_Duplicate(cJSON_GetObjectItem(aoe, "glow"), 1));
    char *texto = cJSON_PrintUnformatted(e);
    int camadas_ok = strcmp(camada, "ALL") ? n == 1 : n > 0;
    int r = camadas_ok && trocou ? vfx_load_json(texto) : 1;
    if (r) printf("FAIL carga de %s seed %d (%d camadas, seed trocada %d): %s\n", camada, seed, n, trocou,
                  vfx_last_error());
    cJSON_free(texto);
    if (!r) vfx_seek(0); /* vfx_load_json mantém o frame (gotcha load-json-mantem-frame) */
    return r;
}

static int carregar(const char *camada, int seed)
{
    cJSON *aoe = ler_json(CENA), *e = ler_json(PREFAB);
    int r = aoe && e ? montar(e, aoe, camada, seed) : 1;
    cJSON_Delete(aoe);
    cJSON_Delete(e);
    return r;
}

/* Grava o quadro q como o main.c desenha: palco + efeito na cena half float, pós (glow, encode sRGB) na saída. 0 = ok. */
static int gravar(int q, const char *pasta)
{
    char nome[1024];
    vfx_seek(q);
    BeginTextureMode(cena);
    stage_draw(sprite, WIDTH, HEIGHT);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(cena, saida);
    Image img = LoadImageFromTexture(saida.texture);
    ImageFlipVertical(&img); /* a imagem de uma render texture vem de cabeça para baixo */
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8);
    snprintf(nome, sizeof nome, "%s/f%08d.png", pasta, q);
    int r = !ExportImage(img, nome);
    if (r) printf("FAIL não gravou %s\n", nome);
    UnloadImage(img);
    return r;
}

int main(int argc, char **argv)
{
    if (argc != 6) {
        printf("uso: dump_aoe <camada|ALL> <seed> <q0> <q1> <pasta>  (na raiz do repositório)\n");
        return 2;
    }
    int seed = atoi(argv[2]), q0 = atoi(argv[3]), q1 = atoi(argv[4]);
    if (!gpu_open("dump_aoe")) return 1;
    cena = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    saida = LoadRenderTexture(WIDTH, HEIGHT);
    carregar_shaders();
    int r = carregar(argv[1], seed);
    for (int q = q0; !r && q <= q1; q++) r = gravar(q, argv[5]);
    UnloadRenderTexture(cena);
    UnloadRenderTexture(saida);
    CloseWindow();
    return r;
}
