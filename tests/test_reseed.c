#include <string.h>
#include "harness.h"
#include "cJSON.h"

#define SEED_1 100007u
#define SEED_2 200007u
#define BYTES (WIDTH * HEIGHT * 4)
#define MAX_Q 2
#define SCENE_PROJECTILE "tests/fixtures/6g/import_Scenes_VFX_Projectile.json"
#define SCENE_SPARKS "tests/fixtures/6g/import_Scenes_VFX_Sparks.json"
#define PREFABS "tests/fixtures/6g/import_Prefabs_"

typedef char *(*Montar)(const char *name, unsigned int seed);
typedef struct { const char *name; Montar montar; int n, q[MAX_Q]; } Caso;
typedef struct { Image seed1[MAX_Q + 1], reseed[MAX_Q + 1], limpo[MAX_Q + 1]; } Quadros;

static RenderTexture2D scene, shown, final_rt;
static int ok = 1;

static void check(int cond, const char *what, const char *caso)
{
    if (cond) return;
    printf("FAIL %s: %s\n", caso, what);
    ok = 0;
}

static cJSON *read_json(const char *path)
{
    char *text = LoadFileText(path);
    cJSON *json = text ? cJSON_Parse(text) : NULL;
    UnloadFileText(text);
    check(json != NULL, "arquivo não lê ou não é JSON", path);
    return json;
}

static char *print_and_free(cJSON *effect, int montou)
{
    char *text = montou ? cJSON_PrintUnformatted(effect) : NULL;
    cJSON_Delete(effect);
    return text;
}

static char *montar_projectile(const char *name, unsigned int seed)
{
    char path[256];
    snprintf(path, sizeof path, PREFABS "%s.json", name);
    cJSON *effect = read_json(path), *cena = read_json(SCENE_PROJECTILE), *layer;
    int montou = effect && cena && cJSON_ReplaceItemInObject(effect, "seed", cJSON_CreateNumber((double)seed));
    if (montou) {
        cJSON_ArrayForEach(layer, cJSON_GetObjectItem(effect, "layers")) cJSON_AddNumberToObject(layer, "seed", (double)seed);
        cJSON_AddItemToObject(effect, "camera", cJSON_Duplicate(cJSON_GetObjectItem(cena, "camera"), 1));
        cJSON_AddItemToObject(effect, "glow", cJSON_Duplicate(cJSON_GetObjectItem(cena, "glow"), 1));
    }
    cJSON_Delete(cena);
    return print_and_free(effect, montou);
}

static char *montar_sparks(const char *name, unsigned int seed)
{
    (void)name;
    cJSON *effect = read_json(SCENE_SPARKS);
    cJSON *layers = cJSON_GetObjectItem(effect, "layers");
    int montou = cJSON_GetArraySize(layers) == 2;
    if (montou) cJSON_DeleteItemFromArray(layers, 1);
    montou = montou && cJSON_ReplaceItemInObject(effect, "seed", cJSON_CreateNumber((double)seed));
    montou = montou && cJSON_AddNumberToObject(cJSON_GetArrayItem(layers, 0), "seed", (double)seed);
    return print_and_free(effect, montou);
}

static char *montar_2d(const char *name, unsigned int seed)
{
    cJSON *effect = read_json(name);
    int montou = effect && cJSON_ReplaceItemInObject(effect, "seed", cJSON_CreateNumber((double)seed));
    return print_and_free(effect, montou);
}

static Image capture(void)
{
    Texture2D empty = {0};
    BeginTextureMode(scene);
    stage_draw(empty, WIDTH, HEIGHT);
    vfx_draw(empty, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene, shown);
    BeginTextureMode(final_rt);
    ClearBackground(BLACK);
    vfx_present(shown);
    EndTextureMode();
    return LoadImageFromTexture(final_rt.texture);
}

static void capture_all(const Caso *c, Image *imgs)
{
    imgs[0] = capture();
    for (int i = 0; i < c->n; i++) {
        vfx_seek(c->q[i]);
        imgs[i + 1] = capture();
    }
}

static void unload_all(Image *imgs)
{
    for (int i = 0; i <= MAX_Q; i++) UnloadImage(imgs[i]);
}

static int diff_pixels(Image a, Image b)
{
    const unsigned char *pa = a.data, *pb = b.data;
    int n = 0;
    if (!pa || !pb) return WIDTH * HEIGHT;
    if (memcmp(pa, pb, BYTES) == 0) return 0;
    for (int i = 0; i < BYTES; i += 4) n += memcmp(pa + i, pb + i, 4) != 0;
    return n;
}

static int load_text(const char *text, const char *caso)
{
    int rc = text ? vfx_load_json(text) : -1;
    check(rc == 0, text ? vfx_last_error() : "montagem do JSON falhou", caso);
    if (rc == 0) vfx_seek(0);
    return rc == 0;
}

static void compare_all(const Caso *c, const Quadros *q)
{
    for (int i = 0; i <= c->n; i++) {
        int frame = i ? c->q[i - 1] : 0;
        int n = diff_pixels(q->reseed[i], q->limpo[i]);
        check(n == 0, "vfx_reseed e carga limpa dão quadros diferentes", c->name);
        printf("%s %s quadro %d%s: %d pixels diferentes\n", n ? "FAIL" : "ok", c->name, frame, i ? "" : " (sem seek)", n);
        if (i > 0) check(diff_pixels(q->seed1[i], q->limpo[i]) > 0, "SEED_1 e SEED_2 dão o mesmo quadro", c->name);
    }
}

static void reseed_contra_limpo(const Caso *c, const char *t2)
{
    static Quadros q;
    char antes[VFX_ERR_LEN];
    memset(&q, 0, sizeof q);
    capture_all(c, q.seed1);
    snprintf(antes, sizeof antes, "%s", vfx_last_error());
    vfx_set_param(0, "campo_que_nao_existe", 1.0f);
    check(strcmp(vfx_last_error(), antes) != 0, "pré-condição: set_param inválido tem de deixar erro", c->name);
    check(vfx_frame() > 0, "pré-condição: o frame antes do reseed tem de ser > 0", c->name);
    vfx_reseed(SEED_2);
    check(vfx_frame() == 0, "vfx_reseed não voltou ao frame 0", c->name);
    check(strcmp(vfx_last_error(), antes) == 0, "vfx_reseed não limpou o erro pendente", c->name);
    capture_all(c, q.reseed);
    if (load_text(t2, c->name)) {
        capture_all(c, q.limpo);
        compare_all(c, &q);
    }
    unload_all(q.seed1);
    unload_all(q.reseed);
    unload_all(q.limpo);
}

static void check_caso(const Caso *c)
{
    char *t1 = c->montar(c->name, SEED_1), *t2 = c->montar(c->name, SEED_2);
    check(t2 != NULL, "montagem do JSON de SEED_2 falhou", c->name);
    if (t2 && load_text(t1, c->name)) reseed_contra_limpo(c, t2);
    cJSON_free(t1);
    cJSON_free(t2);
}

static void check_sem_efeito(void)
{
    char antes[VFX_ERR_LEN];
    vfx_reseed(123);
    check(vfx_last_error()[0] == '\0', "vfx_reseed sem efeito criou erro", "sem efeito");
    check(vfx_load_json("{") != 0, "pré-condição: JSON inválido tem de falhar", "sem efeito");
    snprintf(antes, sizeof antes, "%s", vfx_last_error());
    check(antes[0] != '\0', "pré-condição: a carga que falhou tem de deixar erro", "sem efeito");
    vfx_reseed(123);
    check(strcmp(vfx_last_error(), antes) == 0, "vfx_reseed sem efeito mudou vfx_last_error", "sem efeito");
    check(vfx_frame() == 0, "vfx_reseed sem efeito mudou o frame", "sem efeito");
}

static void load_shaders(void)
{
    FilePathList files = LoadDirectoryFilesEx("shaders", ".fs", false);
    for (unsigned i = 0; i < files.count; i++) {
        char *text = LoadFileText(files.paths[i]);
        check(text && vfx_load_shader(GetFileNameWithoutExt(files.paths[i]), text) == 0, "shader", files.paths[i]);
        UnloadFileText(text);
    }
    UnloadDirectoryFiles(files);
}

int main(void)
{
    static const Caso casos[] = {
        {"vfx_Projectile01_Impact", montar_projectile, 2, {8, 25}},
        {"vfx_Projectile02_Muzzle", montar_projectile, 1, {8}},
        {"VFX_Sparks01", montar_sparks, 1, {38}},
        {"vfx/impacto.json", montar_2d, 1, {5}},
    };
    if (!gpu_open("test_reseed")) return SKIP_CODE;
    check_sem_efeito();
    scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    shown = LoadRenderTexture(WIDTH, HEIGHT);
    final_rt = LoadRenderTexture(WIDTH, HEIGHT);
    check(scene.id && shown.id && final_rt.id, "render textures não abriram", "alvos");
    load_shaders();
    for (size_t i = 0; i < sizeof casos / sizeof casos[0]; i++) check_caso(&casos[i]);
    CloseWindow();
    printf("%s: %d casos\n", ok ? "PASS" : "FAIL", (int)(sizeof casos / sizeof casos[0]));
    return ok ? 0 : 1;
}
