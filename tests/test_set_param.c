/* Fase 2: vfx_set_param muda o efeito sem zerar o frame e sem corromper em caso de erro;
 * vfx_schema_json é JSON válido e coerente com os caminhos aceitos. Não usa GPU. */
#include <stdio.h>
#include <string.h>
#include "cJSON.h"
#include "vfx_particles.h"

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

static const char *EFFECTS[] = {
    "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"particles\",\"life\":{\"min\":5,\"max\":10},"
    "\"speed\":{\"min\":100,\"max\":200},\"angle\":{\"min\":0,\"max\":360},\"scale\":{\"min\":1,\"max\":1}}]}",
    "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"flipbook\",\"sheet\":\"x\",\"frames\":2,\"fps\":30}]}",
    "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"flash\",\"color\":\"#ffffff\",\"frames\":3}]}",
    "{\"id\":\"s\",\"duration\":40,\"seed\":5,\"layers\":[{\"type\":\"trail\",\"width\":4,\"duration\":10}]}",
};
static const char *TYPES[] = {"particles", "flipbook", "flash", "trail"};
#define TYPE_COUNT ((int)(sizeof TYPES / sizeof TYPES[0]))

static void test_schema(void)
{
    cJSON *schema = cJSON_Parse(vfx_schema_json());
    check(schema != NULL, "esquema é JSON válido");
    if (!schema) return;
    for (int i = 0; i < TYPE_COUNT; i++) {
        const cJSON *fields = cJSON_GetObjectItem(schema, TYPES[i]);
        check(cJSON_IsArray(fields) && cJSON_GetArraySize(fields) > 0, TYPES[i]);
        check(vfx_load_json(EFFECTS[i]) == 0, "carregar efeito do esquema");
        if (cJSON_IsArray(fields)) check_schema_type(fields);
    }
    cJSON_Delete(schema);
}

int main(void)
{
    test_equivalence();
    test_rejects();
    test_trail_params();
    test_schema();
    return ok ? 0 : 1;
}
