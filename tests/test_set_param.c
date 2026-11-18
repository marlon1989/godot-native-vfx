/* Fase 2: vfx_set_param muda o efeito sem zerar o frame e sem corromper em caso de erro;
 * vfx_schema_json é JSON válido e coerente com os caminhos aceitos. A posição é comparada no desenho. */
#include <stdio.h>
#include <string.h>
#include "cJSON.h"
#include "vfx_particles.h"
#include "vfx_particles3d.h"
#include "vfx_trail3d.h"
#include "harness.h"

static int ok = 1;
static VfxSim before, after, expected;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

static int same_state(const VfxSim *a, const VfxSim *b)
{
    return a->count == b->count && memcmp(a->p, b->p, a->count * sizeof a->p[0]) == 0;
}

/* speed.max configurável; o resto fixo. */
static void load_with_speed_max(int speed_max)
{
    char json[600];
    snprintf(json, sizeof json,
             "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":["
             "{\"type\":\"particles\",\"burst\":30,\"life\":{\"min\":10,\"max\":30},"
             "\"speed\":{\"min\":100,\"max\":%d},\"gravity\":{\"min\":0,\"max\":60}}]}", speed_max);
    check(vfx_load_json(json) == 0, "carregar efeito");
}

static void test_equivalence(void)
{
    load_with_speed_max(100);
    vfx_seek(10);
    before = *vfx_layer_sim(0);
    vfx_set_param(0, "speed.max", 200);
    check(vfx_frame() == 10, "set_param não zera o frame");
    check(vfx_last_error()[0] == '\0', "set_param válido sem erro");
    after = *vfx_layer_sim(0);
    check(!same_state(&before, &after), "set_param mudou a simulação");
    load_with_speed_max(200);
    vfx_seek(10);
    expected = *vfx_layer_sim(0);
    check(same_state(&after, &expected), "set_param = carregar o JSON com o valor novo");
}

static void reject(int layer, const char *path, float value)
{
    vfx_set_param(layer, path, value);
    check(vfx_last_error()[0] != '\0', path);
    check(vfx_frame() == 10, "frame intacto após erro");
    vfx_seek(10);
    check(same_state(&after, vfx_layer_sim(0)), "efeito intacto após erro");
}

static void test_rejects(void)
{
    load_with_speed_max(200);
    vfx_seek(10);
    after = *vfx_layer_sim(0);
    reject(0, "bogus.min", 1);
    reject(0, "speed", 1);
    reject(0, "life.min", 0);        /* life >= 1 */
    reject(0, "speed.min", 300);     /* min > max */
    reject(0, "speed.max", 50);      /* max < min */
    reject(0, "max_particles", 5000);
    reject(0, "rate", -1);
    reject(0, "fps", 10);            /* campo de outro tipo de camada */
    reject(3, "rate", 1);            /* camada inexistente */
    reject(0, "rate", 0.0f / 0.0f);  /* NaN */
}

/* Para cada campo do esquema: aplica o min (se não for .max) e o max (se não for .min). */
static void check_schema_type(const cJSON *fields)
{
    const cJSON *f;
    cJSON_ArrayForEach(f, fields) {
        const char *path = cJSON_GetObjectItem(f, "path")->valuestring;
        double lo = cJSON_GetObjectItem(f, "min")->valuedouble, hi = cJSON_GetObjectItem(f, "max")->valuedouble;
        size_t n = strlen(path);
        int is_max = n > 4 && strcmp(path + n - 4, ".max") == 0, is_min = n > 4 && strcmp(path + n - 4, ".min") == 0;
        check(cJSON_IsNumber(cJSON_GetObjectItem(f, "step")) && lo < hi, path);
        if (!is_max) vfx_set_param(0, path, (float)lo);
        check(vfx_last_error()[0] == '\0', path);
        if (!is_min) vfx_set_param(0, path, (float)hi);
        check(vfx_last_error()[0] == '\0', path);
    }
}

static void check_position_schema(const cJSON *fields, const char *type)
{
    int x = 0, y = 0;
    const cJSON *field;
    cJSON_ArrayForEach(field, fields) {
        const char *path = cJSON_GetStringValue(cJSON_GetObjectItem(field, "path"));
        if (!path || cJSON_GetNumberValue(cJSON_GetObjectItem(field, "def")) != 0) continue;
        x += strcmp(path, "x") == 0;
        y += strcmp(path, "y") == 0;
    }
    check(x == 1 && y == 1, type);
}

/* Rastro: largura, velocidade e gravidade são vivas; duração e textura não (ficam fora do set_param). */
static void test_trail_params(void)
{
    const char *json = "{\"id\":\"r\",\"duration\":40,\"seed\":5,\"layers\":["
                       "{\"type\":\"trail\",\"width\":4,\"duration\":20}]}";
    check(vfx_load_json(json) == 0, "carregar rastro");
    vfx_seek(10);
    vfx_set_param(0, "width", 9);
    check(vfx_last_error()[0] == '\0', "width vivo aceito");
    vfx_set_param(0, "velocity.x", 120);
    check(vfx_last_error()[0] == '\0', "velocity.x vivo aceito");
    vfx_set_param(0, "velocity.y", -60);
    check(vfx_last_error()[0] == '\0', "velocity.y vivo aceito");
    vfx_set_param(0, "gravity", 200);
    check(vfx_last_error()[0] == '\0', "gravity viva aceita");
    check(vfx_frame() == 10, "set_param não zera o frame");
    vfx_set_param(0, "width", 0);
    check(vfx_last_error()[0] != '\0', "width 0 recusado");
    vfx_set_param(0, "velocity.x", 2e6f);
    check(vfx_last_error()[0] != '\0', "velocity.x fora da faixa recusado");
    vfx_set_param(0, "duration", 5);
    check(vfx_last_error()[0] != '\0', "duration é estrutural, não vai pelo set_param");
    check(vfx_frame() == 10, "frame intacto após erro");
}

static const char *P3D = "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"particles3d\",\"life\":20,"
                         "\"amount\":%d,\"speed\":{\"min\":1,\"max\":2}}]}";

static void load_p3d(int amount)
{
    char json[300];
    snprintf(json, sizeof json, P3D, amount);
    check(vfx_load_json(json) == 0, "carregar particles3d");
    vfx_seek(10);
}

static void reject_live(int layer, const char *path, float value)
{
    vfx_set_param(layer, path, value);
    check(vfx_last_error()[0] != '\0', path);
}

/* particles3d: set_param = recarregar o JSON com o valor; min > max e fora de faixa recusados. */
static void test_particles3d_params(void)
{
    load_p3d(8);
    vfx_set_param(0, "amount", 16);
    check(vfx_last_error()[0] == '\0', "amount vivo aceito");
    static VfxSim3d got;
    got = *vfx_layer_sim3d(0);
    load_p3d(16);
    check(got.count == vfx_layer_sim3d(0)->count && got.count > 8, "particles3d: set_param = carregar o JSON");
    vfx_set_param(0, "speed.max", 0.5f);
    check(vfx_last_error()[0] != '\0', "particles3d: speed.max < min recusado");
    vfx_set_param(0, "radial_accel.min", 5);
    check(vfx_last_error()[0] != '\0', "particles3d: radial_accel.min > max recusado");
    vfx_set_param(0, "radial_accel.max", 5);
    vfx_set_param(0, "damping.max", 3);
    reject_live(0, "damping.min", 4);
    reject_live(0, "angle.min", 1);
    reject_live(0, "scale.min", 2);
    reject_live(0, "spread", 181);
    reject_live(0, "explosiveness", 1.5f);
    reject_live(0, "life", 0);
}

/* trail3d: length e life vivos; length acima de VFX_TRAIL3D_MAX recusado. */
static void test_trail3d_params(void)
{
    const char *json = "{\"id\":\"t\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"trail3d\",\"length\":10}]}";
    check(vfx_load_json(json) == 0, "carregar trail3d");
    vfx_seek(30);
    check(vfx_layer_trail3d(0)->count == 9, "trail3d: 10 segmentos guardam 9");
    vfx_set_param(0, "length", 20);
    check(vfx_last_error()[0] == '\0', "length vivo aceito");
    check(vfx_layer_trail3d(0)->count == 19, "trail3d: length 20 guarda 19");
    reject_live(0, "length", 601);
    reject_live(0, "length", 0);
    reject_live(0, "length_seconds", 1);
}

static const char *EFFECTS[] = {
    "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"particles\",\"life\":{\"min\":5,\"max\":10},"
    "\"speed\":{\"min\":100,\"max\":200},\"angle\":{\"min\":0,\"max\":360},\"scale\":{\"min\":1,\"max\":1}}]}",
    "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"flipbook\",\"sheet\":\"x\",\"frames\":2,\"fps\":30}]}",
    "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"flash\",\"color\":\"#ffffff\",\"frames\":3}]}",
    "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"trail\",\"width\":4,\"duration\":10}]}",
    "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"particles3d\",\"life\":20}]}",
    "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"trail3d\",\"length_seconds\":0.5}]}",
    "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"screen\",\"amplitude\":12}]}",
};
static const char *TYPES[] = {"particles", "flipbook", "flash", "trail", "particles3d", "trail3d", "screen"};
#define TYPE_COUNT ((int)(sizeof TYPES / sizeof TYPES[0]))

static int has_type(const char *name)
{
    for (int i = 0; i < TYPE_COUNT; i++)
        if (strcmp(TYPES[i], name) == 0) return 1;
    return 0;
}

static void test_schema(void)
{
    cJSON *schema = cJSON_Parse(vfx_schema_json());
    const cJSON *entry;
    check(sizeof TYPES == sizeof EFFECTS, "TYPES e EFFECTS com mesmo tamanho");
    check(schema != NULL, "esquema é JSON válido");
    if (!schema) return;
    check(cJSON_GetArraySize(schema) == TYPE_COUNT, "schema cobre todos os tipos");
    cJSON_ArrayForEach(entry, schema) check(entry->string && has_type(entry->string), entry->string);
    for (int i = 0; i < TYPE_COUNT; i++) {
        const cJSON *fields = cJSON_GetObjectItem(schema, TYPES[i]);
        if (!strcmp(TYPES[i], "flipbook") || !strcmp(TYPES[i], "particles") || !strcmp(TYPES[i], "trail"))
            check_position_schema(fields, TYPES[i]);
        check(cJSON_IsArray(fields) && cJSON_GetArraySize(fields) > 0, TYPES[i]);
        check(vfx_load_json(EFFECTS[i]) == 0, "carregar efeito do esquema");
        if (cJSON_IsArray(fields)) check_schema_type(fields);
    }
    cJSON_Delete(schema);
}

static void test_position_params(const char *layer, RenderTexture2D rt)
{
    check(load_2d(layer, ""), layer);
    vfx_seek(5);
    Image base = frame_2d(rt, BLANK);
    vfx_set_param(0, "x", 7);
    check(!vfx_last_error()[0], "set_param x");
    vfx_set_param(0, "y", -3);
    check(!vfx_last_error()[0] && vfx_frame() == 5, "set_param y preserva o quadro");
    reject_live(0, "x", VFX_LIMIT + 1);
    reject_live(0, "y", -VFX_LIMIT - 1);
    Image live = frame_2d(rt, BLANK);
    check(load_2d(layer, ",\"x\":7,\"y\":-3"), layer);
    Image loaded = frame_2d(rt, BLANK);
    check(translated_2d(base, live, 7, -3) && translated_2d(loaded, live, 0, 0), layer);
    UnloadImage(loaded);
    UnloadImage(live);
    UnloadImage(base);
}

int main(void)
{
    test_equivalence();
    test_rejects();
    test_trail_params();
    test_particles3d_params();
    test_trail3d_params();
    test_schema();
    if (!gpu_open("test_set_param")) return SKIP_CODE;
    RenderTexture2D rt = LoadRenderTexture(128, 96);
    test_position_params(FLIPBOOK_2D, rt);
    test_position_params(PARTICLES_2D, rt);
    test_position_params(TRAIL_2D, rt);
    UnloadRenderTexture(rt);
    CloseWindow();
    return ok ? 0 : 1;
}
