/* S3: area do runtime nas duas camadas de VFX_Sparks, seed 100000k+7.
 * Mesmo fundo, camera, glow, chao e mascara da referencia Godot (RunSparks.gd); saida CSV.
 * Uso: build/desktop/medir_sparks_runtime <k_inicio> <k_fim> [pasta_png] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "harness.h"
#include "external/glad.h"

#define SCENE "tests/fixtures/6g/import_Scenes_VFX_Sparks.json"

static const char *names[] = {"VFX_Sparks01", "VFX_Sparks02"};
static const int frames[2][3] = {{36, 38, 40}, {16, 32, 38}};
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

/* A referencia (RunSparks.gd) libera o outro no VFX_SparksNN e fixa a seed do GPUParticles3D que sobra
 * (use_fixed_seed + seed). Aqui a outra camada sai do JSON e a que fica recebe a mesma "seed" fixa;
 * camera, glow e chao da cena ficam como estao. */
static int load_effect(const cJSON *scene, int index, unsigned int seed)
{
    cJSON *effect = cJSON_Duplicate(scene, 1);
    if (!effect) return 0;
    cJSON *layers = cJSON_GetObjectItem(effect, "layers");
    int ok = cJSON_GetArraySize(layers) == 2;
    if (ok) cJSON_DeleteItemFromArray(layers, 1 - index);
    ok = ok && cJSON_ReplaceItemInObject(effect, "seed", cJSON_CreateNumber((double)seed));
    ok = ok && cJSON_AddNumberToObject(cJSON_GetArrayItem(layers, 0), "seed", (double)seed);
    char *text = ok ? cJSON_PrintUnformatted(effect) : NULL;
    ok = ok && text && vfx_load_json(text) == 0;
    if (!ok) printf("FAIL carga %s seed %u: %s\n", names[index], seed, vfx_last_error());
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

static int measure_layer(const cJSON *scene, int index, int first, int last)
{
    for (int k = first; k <= last; k++) {
        unsigned int seed = 100000u * (unsigned int)k + 7u;
        int values[3];
        if (k > first) vfx_reseed(seed); /* a carga (texturas e malhas) so na primeira seed */
        else if (!load_effect(scene, index, seed)) return 0;
        for (int i = 0; i < 3; i++) values[i] = measure_frame(frames[index][i], names[index], seed);
        if (values[0] < 0 || values[1] < 0 || values[2] < 0) return 0;
        printf("%s,%u,%d,%d,%d\n", names[index], seed, values[0], values[1], values[2]);
    }
    return 1;
}

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) {
        printf("uso: medir_sparks_runtime k_inicio k_fim [pasta_png]\n");
        return 2;
    }
    int first = atoi(argv[1]), last = atoi(argv[2]);
    dump_dir = argc == 4 ? argv[3] : NULL;
    if (first < 1 || last < first || last > 144) return 2;
    if (!gpu_open("medir_sparks_runtime")) return 1;
    scene_rt = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    output_rt = LoadRenderTexture(WIDTH, HEIGHT);
    load_shaders();
    cJSON *scene = read_json(SCENE);
    int ok = scene && scene_rt.id && output_rt.id;
    if (ok) for (int i = 0; i < 2; i++) ok &= measure_layer(scene, i, first, last);
    cJSON_Delete(scene);
    if (scene_rt.id) UnloadRenderTexture(scene_rt);
    if (output_rt.id) UnloadRenderTexture(output_rt);
    CloseWindow();
    return ok ? 0 : 1;
}
