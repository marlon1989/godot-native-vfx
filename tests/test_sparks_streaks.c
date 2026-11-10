/* S3: regressao estrutural dos rastros de VFX_Sparks01/02.
 * As capturas Godot 4.7.2 sao diagnosticas; a variancia entre seeds impede
 * usa-las como oraculo estatistico pequeno. Aqui cada camada e isolada, com
 * a mesma cena, camera, piso e glow da importacao, com seed fixa 100007. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "harness.h"

#define FIXTURE "tests/fixtures/6g/import_Scenes_VFX_Sparks.json"
#define PIXELS (WIDTH * HEIGHT)
#define SEED 100007

enum { BASE, EMPTY, NO_ALIGN, FLAT_Y, VARIANTS };
static const int frames[] = {25, 33, 45};
static const char *names[] = {"VFX_Sparks01", "VFX_Sparks02"};
static Color pictures[VARIANTS][3][PIXELS], replay[PIXELS];
static RenderTexture2D scene, output;

static cJSON *read_fixture(void)
{
    char *text = LoadFileText(FIXTURE);
    if (!text) { printf("FAIL leitura de %s\n", FIXTURE); return NULL; }
    cJSON *effect = cJSON_Parse(text);
    UnloadFileText(text);
    if (!effect) printf("FAIL JSON de %s\n", FIXTURE);
    return effect;
}

static int flatten_y(cJSON *layer)
{
    cJSON *scale = cJSON_GetObjectItem(layer, "scale");
    cJSON *curves = cJSON_GetObjectItem(scale, "curve_xyz");
    if (cJSON_GetArraySize(curves) != 3) return 0;
    cJSON *flat = cJSON_Parse("[[0,1],[1,1]]");
    if (!flat) return 0;
    return cJSON_ReplaceItemInArray(curves, 1, flat);
}

static cJSON *variant_json(const cJSON *original, int layer, int variant)
{
    cJSON *effect = cJSON_Duplicate(original, 1);
    if (!effect) return NULL;
    cJSON *layers = cJSON_GetObjectItem(effect, "layers");
    if (cJSON_GetArraySize(layers) != 2) { cJSON_Delete(effect); return NULL; }
    cJSON_DeleteItemFromArray(layers, 1 - layer);
    cJSON *active = cJSON_GetArrayItem(layers, 0);
    int changed = cJSON_ReplaceItemInObject(effect, "seed", cJSON_CreateNumber(SEED));
    if (variant == EMPTY) cJSON_DeleteItemFromArray(layers, 0);
    if (variant == NO_ALIGN)
        changed &= cJSON_ReplaceItemInObject(active, "align_y", cJSON_CreateFalse());
    if (variant == FLAT_Y) changed &= flatten_y(active);
    if (changed) return effect;
    cJSON_Delete(effect);
    return NULL;
}

static int load_variant(const cJSON *original, int layer, int variant)
{
    cJSON *effect = variant_json(original, layer, variant);
    if (!effect) { printf("FAIL variante %d de %s\n", variant, names[layer]); return 0; }
    char *text = cJSON_PrintUnformatted(effect);
    int ok = text && vfx_load_json(text) == 0;
    if (!ok) printf("FAIL carga variante %d de %s: %s\n", variant, names[layer], vfx_last_error());
    cJSON_free(text);
    cJSON_Delete(effect);
    if (ok) vfx_seek(0);
    return ok;
}

static int capture(int frame, Color *pixels)
{
    Texture2D empty = {0};
    vfx_seek(frame);
    BeginTextureMode(scene);
    stage_draw(empty, WIDTH, HEIGHT);
    vfx_draw(empty, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene, output);
    Image image = LoadImageFromTexture(output.texture);
    if (image.data) ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    int ok = image.data && image.width == WIDTH && image.height == HEIGHT;
    if (ok) memcpy(pixels, image.data, sizeof(Color) * PIXELS);
    UnloadImage(image);
    if (!ok) printf("FAIL captura q%d\n", frame);
    return ok;
}

static int capture_variant(const cJSON *effect, int layer, int variant)
{
    if (!load_variant(effect, layer, variant)) return 0;
    for (int i = 0; i < 3; i++)
        if (!capture(frames[i], pictures[variant][i])) return 0;
    return 1;
}

static int changed_pixels(const Color *a, const Color *b)
{
    int count = 0;
    for (int i = 0; i < PIXELS; i++) {
        int difference = abs(a[i].r - b[i].r) + abs(a[i].g - b[i].g) + abs(a[i].b - b[i].b);
        if (difference >= 16) count++;
    }
    return count;
}

static int check_replay(const cJSON *effect, int layer)
{
    if (!load_variant(effect, layer, BASE)) return 0;
    for (int i = 0; i < 3; i++) {
        if (!capture(frames[i], replay)) return 0;
        if (memcmp(pictures[BASE][i], replay, sizeof replay) != 0) {
            printf("FAIL %s q%d nao deterministico\n", names[layer], frames[i]);
            return 0;
        }
    }
    return 1;
}

static int check_difference(int layer, int variant, const char *reason)
{
    int changed = 0;
    for (int i = 0; i < 3; i++)
        changed += changed_pixels(pictures[BASE][i], pictures[variant][i]);
    printf("%s %s: %s altera %d pixels em q25/33/45\n",
           changed ? "PASS" : "FAIL", names[layer], reason, changed);
    return changed > 0;
}

static int test_layer(const cJSON *effect, int layer)
{
    for (int variant = 0; variant < VARIANTS; variant++)
        if (!capture_variant(effect, layer, variant)) return 0;
    int ok = check_replay(effect, layer);
    ok &= check_difference(layer, EMPTY, "remover camada");
    ok &= check_difference(layer, NO_ALIGN, "desligar align_y");
    ok &= check_difference(layer, FLAT_Y, "achatar escala Y");
    return ok;
}

int main(void)
{
    cJSON *effect = read_fixture();
    if (!effect) return 1;
    if (!gpu_open("sparks_streaks")) { cJSON_Delete(effect); return SKIP_CODE; }
    scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    output = LoadRenderTexture(WIDTH, HEIGHT);
    int ok = scene.id && output.id;
    if (ok) for (int layer = 0; layer < 2; layer++) ok &= test_layer(effect, layer);
    if (scene.id) UnloadRenderTexture(scene);
    if (output.id) UnloadRenderTexture(output);
    CloseWindow();
    cJSON_Delete(effect);
    return ok ? 0 : 1;
}
