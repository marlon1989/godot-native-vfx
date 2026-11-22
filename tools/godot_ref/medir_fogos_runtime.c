#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "harness.h"

#define EFFECT "vfx/fogos_artificio_3d.json"

static const int frames[] = {12, 28, 42, 58};
static RenderTexture2D scene_rt, output_rt;
static const char *dump_dir;

typedef struct {
    int area;
    double cx, cy, r, g, b;
} FrameMetrics;

static cJSON *read_json(const char *path)
{
    char *text = LoadFileText(path);
    if (!text) { printf("FAIL leitura %s\n", path); return NULL; }
    cJSON *json = cJSON_Parse(text);
    UnloadFileText(text);
    if (!json) printf("FAIL JSON %s\n", path);
    return json;
}

static int load_effect(const cJSON *scene, unsigned int seed)
{
    cJSON *effect = cJSON_Duplicate(scene, 1);
    if (!effect) return 0;
    int ok = cJSON_ReplaceItemInObject(effect, "seed", cJSON_CreateNumber((double)seed)) != 0;
    char *text = ok ? cJSON_PrintUnformatted(effect) : NULL;
    ok = ok && text && vfx_load_json(text) == 0;
    if (!ok) printf("FAIL carga seed %u: %s\n", seed, vfx_last_error());
    cJSON_free(text);
    cJSON_Delete(effect);
    if (ok) vfx_seek(0);
    return ok;
}

static FrameMetrics compute_metrics(Image image)
{
    const Color *px = image.data;
    FrameMetrics m = {0, 0, 0, 0, 0, 0};
    double sx = 0, sy = 0, sr = 0, sg = 0, sb = 0;
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            Color c = px[y * WIDTH + x];
            if (299 * c.r + 587 * c.g + 114 * c.b >= 84912) {
                m.area++;
                sx += x;
                sy += (HEIGHT - 1 - y);
                sr += c.r;
                sg += c.g;
                sb += c.b;
            }
        }
    }
    if (m.area > 0) {
        m.cx = sx / m.area;
        m.cy = sy / m.area;
        m.r = sr / m.area;
        m.g = sg / m.area;
        m.b = sb / m.area;
    }
    return m;
}

static int measure_frame(int frame, unsigned int seed, FrameMetrics *out)
{
    Texture2D empty = {0};
    vfx_seek(frame);
    BeginTextureMode(scene_rt);
    stage_draw(empty, WIDTH, HEIGHT);
    vfx_draw(empty, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene_rt, output_rt);
    Image image = LoadImageFromTexture(output_rt.texture);
    if (image.data) ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    int ok = image.data && image.width == WIDTH && image.height == HEIGHT;
    if (ok) *out = compute_metrics(image);
    if (ok && dump_dir) {
        char path[1024];
        snprintf(path, sizeof path, "%s/runtime_%u_q%02d.png", dump_dir, seed, frame);
        ImageFlipVertical(&image);
        if (!ExportImage(image, path)) ok = 0;
    }
    UnloadImage(image);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) {
        printf("uso: medir_fogos_runtime k_inicio k_fim [pasta_png]\n");
        return 2;
    }
    int first = atoi(argv[1]), last = atoi(argv[2]);
    dump_dir = argc == 4 ? argv[3] : NULL;
    if (first < 1 || last < first || last > 144) return 2;
    if (!gpu_open("medir_fogos_runtime")) return 1;
    scene_rt = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    output_rt = LoadRenderTexture(WIDTH, HEIGHT);
    cJSON *scene = read_json(EFFECT);
    int ok = scene && scene_rt.id && output_rt.id;
    for (int k = first; ok && k <= last; k++) {
        unsigned int seed = 100000u * (unsigned int)k + 7u;
        if (k > first) vfx_reseed(seed);
        else ok = load_effect(scene, seed);
        for (int i = 0; ok && i < 4; i++) {
            FrameMetrics m;
            ok = measure_frame(frames[i], seed, &m);
            if (ok) {
                printf("fogos_artificio_3d,%u,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f\n",
                       seed, frames[i], m.area, m.cx, m.cy, m.r, m.g, m.b);
            }
        }
    }
    cJSON_Delete(scene);
    if (scene_rt.id) UnloadRenderTexture(scene_rt);
    if (output_rt.id) UnloadRenderTexture(output_rt);
    CloseWindow();
    return ok ? 0 : 1;
}
