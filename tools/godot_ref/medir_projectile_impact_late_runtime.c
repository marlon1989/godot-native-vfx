/* Area tardia do runtime nos impactos Projectile, seed 100000k+7.
 * Camera, glow, fundo e mascara iguais ao oraculo Godot; saida CSV.
 * Uso: medir_projectile_impact_late_runtime <k_inicio> <k_fim> [pasta_png] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "harness.h"
#include "external/glad.h"

#define SCENE "tests/fixtures/6g/import_Scenes_VFX_Projectile.json"
#define PREFAB_DIR "tests/fixtures/6g/import_Prefabs_"

static const char *names[] = {"vfx_Projectile01_Impact", "vfx_Projectile02_Impact"};
static const int frames[] = {20, 25, 30};
static RenderTexture2D scene_rt, output_rt;
static Color pixels[WIDTH * HEIGHT];
static const char *dump_dir;

static cJSON *read_json(const char *path)
{
    char *text = LoadFileText(path);
    if (!text) { printf("FAIL leitura %s\n", path); return NULL; }
    cJSON *json = cJSON_Parse(text);
    UnloadFileText(text);
    if (!json) printf("FAIL JSON %s\n", path);
    return json;
}

static cJSON *read_prefab(const char *name)
{
    char path[256];
    snprintf(path, sizeof path, PREFAB_DIR "%s.json", name);
    return read_json(path);
}

static void load_shaders(void)
{
    FilePathList files = LoadDirectoryFilesEx("shaders", ".fs", false);
    for (unsigned i = 0; i < files.count; i++) {
        char *source = LoadFileText(files.paths[i]);
        if (source && vfx_load_shader(GetFileNameWithoutExt(files.paths[i]), source))
            printf("FAIL shader %s: %s\n", files.paths[i], vfx_last_error());
        if (source) UnloadFileText(source);
    }
    UnloadDirectoryFiles(files);
}

static int load_effect(const cJSON *prefab, const cJSON *scene, unsigned int seed)
{
    cJSON *effect = cJSON_Duplicate(prefab, 1), *layer;
    if (!effect) return 0;
    int ok = cJSON_ReplaceItemInObject(effect, "seed", cJSON_CreateNumber(seed));
    cJSON_ArrayForEach(layer, cJSON_GetObjectItem(effect, "layers"))
        cJSON_AddNumberToObject(layer, "seed", seed);
    cJSON_AddItemToObject(effect, "camera", cJSON_Duplicate(cJSON_GetObjectItem(scene, "camera"), 1));
    cJSON_AddItemToObject(effect, "glow", cJSON_Duplicate(cJSON_GetObjectItem(scene, "glow"), 1));
    char *text = cJSON_PrintUnformatted(effect);
    ok = ok && text && vfx_load_json(text) == 0;
    if (!ok) printf("FAIL carga seed %u: %s\n", seed, vfx_last_error());
    cJSON_free(text);
    cJSON_Delete(effect);
    if (ok) vfx_seek(0);
    return ok;
}

static int area(void)
{
    int count = 0;
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        Color c = pixels[i];
        count += 299 * c.r + 587 * c.g + 114 * c.b >= 84912;
    }
    return count;
}

static void flip_pixels(void)
{
    Color row[WIDTH];
    for (int y = 0; y < HEIGHT / 2; y++) {
        Color *top = pixels + y * WIDTH;
        Color *bottom = pixels + (HEIGHT - 1 - y) * WIDTH;
        memcpy(row, top, sizeof row);
        memcpy(top, bottom, sizeof row);
        memcpy(bottom, row, sizeof row);
    }
}

static int measure_frame(int frame, const char *name, unsigned int seed)
{
    Texture2D empty = {0};
    vfx_seek(frame);
    BeginTextureMode(scene_rt);
    stage_draw(empty, WIDTH, HEIGHT);
    vfx_draw(empty, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene_rt, output_rt);
    BeginTextureMode(output_rt);
    glReadPixels(0, 0, WIDTH, HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    EndTextureMode();
    int count = area();
    if (dump_dir) {
        char path[1024];
        Image image = {pixels, WIDTH, HEIGHT, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
        snprintf(path, sizeof path, "%s/%s_%u_q%d.png", dump_dir, name, seed, frame);
        flip_pixels();
        if (!ExportImage(image, path)) return -1;
    }
    return count;
}

static int measure_prefab(const cJSON *scene, const char *name, int first, int last)
{
    cJSON *prefab = read_prefab(name);
    if (!prefab) return 0;
    for (int k = first; k <= last; k++) {
        unsigned int seed = 100000u * (unsigned int)k + 7u;
        int values[3];
        if (k > first) vfx_reseed(seed); /* a carga (texturas e malhas) so na primeira seed */
        else if (!load_effect(prefab, scene, seed)) { cJSON_Delete(prefab); return 0; }
        for (int i = 0; i < 3; i++) values[i] = measure_frame(frames[i], name, seed);
        if (values[0] < 0 || values[1] < 0 || values[2] < 0) { cJSON_Delete(prefab); return 0; }
        printf("%s,%u,%d,%d,%d\n", name, seed, values[0], values[1], values[2]);
    }
    cJSON_Delete(prefab);
    return 1;
}

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) {
        printf("uso: medir_projectile_impact_late_runtime k_inicio k_fim [pasta_png]\n");
        return 2;
    }
    int first = atoi(argv[1]), last = atoi(argv[2]);
    dump_dir = argc == 4 ? argv[3] : NULL;
    if (first < 1 || last < first || last > 144) return 2;
    if (!gpu_open("medir_projectile_impact_late_runtime")) return 1;
    stage_set_background(0);
    scene_rt = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    output_rt = LoadRenderTexture(WIDTH, HEIGHT);
    load_shaders();
    cJSON *scene = read_json(SCENE);
    int ok = scene && scene_rt.id && output_rt.id;
    if (ok) for (int i = 0; i < 2; i++) ok &= measure_prefab(scene, names[i], first, last);
    cJSON_Delete(scene);
    if (scene_rt.id) UnloadRenderTexture(scene_rt);
    if (output_rt.id) UnloadRenderTexture(output_rt);
    CloseWindow();
    return ok ? 0 : 1;
}
