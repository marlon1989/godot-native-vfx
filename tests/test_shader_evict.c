#include <string.h>
#include "harness.h"
#include "vfx_shader.h"

#define HEAD "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\n"

static const char *RED_FS = HEAD "void main() { finalColor = vec4(1.0, 0.0, 0.0, 1.0); }\n";
static const char *GREEN_FS = HEAD "void main() { finalColor = vec4(0.0, 1.0, 0.0, 1.0); }\n";
static const char *BLUE_FS = HEAD "void main() { finalColor = vec4(0.0, 0.0, 1.0, 1.0); }\n";
static const char *TINT_POST_FS =
    HEAD "uniform sampler2D texture0;\nvoid main() { vec4 c = texture(texture0, fragTexCoord); finalColor = vec4(c.r, c.g, 0.5, 1.0); }\n";
static const char *BROKEN_FS = HEAD "void main() { finalColor = vec4(1.0) }\n";
static const char *EMPTY_JSON = "{\"id\":\"empty\",\"duration\":10,\"seed\":1,\"layers\":[]}";

static Texture2D sprite;

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

static int load_one_shader(const char *name)
{
    char json[256];
    snprintf(json, sizeof json,
             "{\"id\":\"s\",\"duration\":10,\"seed\":1,\"layers\":[{\"type\":\"shader\",\"shader\":\"%s\"}]}",
             name);
    return ck(vfx_load_json(json) == 0, "carregar efeito de shader");
}

static int fill_batch(const char *prefix, int count, const char *src)
{
    char name[VFX_NAME_LEN];
    for (int i = 0; i < count; i++) {
        snprintf(name, sizeof name, "%s_%d", prefix, i);
        if (!ck(vfx_load_shader(name, src) == 0, name)) return 0;
    }
    return 1;
}

static int check_32_resident(const char *prefix)
{
    char name[VFX_NAME_LEN];
    for (int i = 0; i < VFX_MAX_LAYERS; i++) {
        snprintf(name, sizeof name, "%s_%d", prefix, i);
        if (!ck(vfx_shader_source(name) != NULL, name)) return 0;
    }
    return 1;
}

static int test_internal_and_sequence(void)
{
    char err[VFX_ERR_LEN];
    int ok = ck(vfx_shader_store("__evict_keep", RED_FS, err, sizeof err) == 0, "guardar slot interno");
    ok = ok && fill_batch("seq", VFX_MAX_LAYERS + 8, RED_FS);
    ok = ok && ck(vfx_shader_source("__evict_keep") != NULL, "slot interno nunca evictado");
    ok = ok && ck(vfx_shader_source("seq_0") == NULL, "mais antigo evictado");
    return ok && ck(vfx_shader_source("seq_39") != NULL, "mais recente mantido");
}

static int test_lru_by_source_and_draw(void)
{
    int ok = ck(vfx_load_json(EMPTY_JSON) == 0, "efeito vazio");
    ok = ok && fill_batch("lru", VFX_MAX_LAYERS, RED_FS);
    ok = ok && ck(vfx_shader_source("lru_0") != NULL, "tocar lru_0 renova LRU");
    ok = ok && ck(vfx_load_shader("lru_32", GREEN_FS) == 0, "carregar lru_32");
    ok = ok && ck(vfx_shader_source("lru_0") != NULL && vfx_shader_source("lru_1") == NULL, "lru_1 era LRU");
    ok = ok && load_one_shader("lru_2");
    vfx_seek(0);
    center_pixel(sprite);
    ok = ok && ck(vfx_load_json(EMPTY_JSON) == 0, "limpar efeito apos draw");
    ok = ok && ck(vfx_load_shader("lru_33", BLUE_FS) == 0, "carregar lru_33");
    return ok && ck(vfx_shader_source("lru_2") != NULL && vfx_shader_source("lru_3") == NULL, "lru_3 evictado");
}

static Color post_center_color(void)
{
    RenderTexture2D scene = LoadRenderTexture(WIDTH, HEIGHT), out = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(scene);
    stage_draw(sprite, WIDTH, HEIGHT);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene, out);
    Image img = LoadImageFromTexture(out.texture);
    Color c = GetImageColor(img, WIDTH / 2, HEIGHT / 2);
    UnloadImage(img);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return c;
}

static int load_pinned_effect(void)
{
    const char *json =
        "{\"id\":\"pins\",\"duration\":30,\"seed\":1,"
        "\"camera\":{\"position\":[0,0,6],\"target\":[0,0,0],\"fov\":50},\"layers\":["
        "{\"type\":\"shader\",\"shader\":\"pin_2d\"},"
        "{\"type\":\"screen\",\"amplitude\":0,\"shader\":\"pin_post\"},"
        "{\"type\":\"particles3d\",\"start\":5,\"life\":20,\"amount\":1,\"one_shot\":true,"
        "\"billboard\":\"enabled\",\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"draw\":{\"mesh\":\"quad\",\"size\":[4,4]},\"material\":{\"shader\":\"pin_3d\",\"cull\":\"disabled\"}}]}";
    if (!ck(vfx_load_shader("pin_2d", GREEN_FS) == 0, "pin_2d")) return 0;
    if (!ck(vfx_load_shader("pin_post", TINT_POST_FS) == 0, "pin_post")) return 0;
    if (!ck(vfx_load_shader("pin_3d", BLUE_FS) == 0, "pin_3d")) return 0;
    return ck(vfx_load_json(json) == 0, "carregar efeito com 3 tipos");
}

static int check_pinned_pixels(void)
{
    vfx_seek(0);
    if (!same_rgb(center_pixel(sprite), (Color){0, 255, 0, 255}, "pin_2d desenha verde")) return 0;
    if (!same_rgb(post_center_color(), (Color){0, 255, 128, 255}, "pin_post aplica tint azul")) return 0;
    vfx_seek(7);
    if (!same_rgb(center_pixel(sprite), (Color){0, 0, 255, 255}, "pin_3d desenha azul")) return 0;
    return ck(vfx_last_error()[0] == '\0', "sem erro apos eviccao com ativos");
}

static int test_active_pinned_all_types(void)
{
    if (!load_pinned_effect()) return 0;
    if (!fill_batch("churn", VFX_MAX_LAYERS + 4, RED_FS)) return 0;
    if (!ck(vfx_shader_source("pin_2d") != NULL, "pin_2d protegido")) return 0;
    if (!ck(vfx_shader_source("pin_post") != NULL, "pin_post protegido")) return 0;
    if (!ck(vfx_shader_source("pin_3d") != NULL, "pin_3d protegido")) return 0;
    return check_pinned_pixels();
}

static int prep_dirty_slot(const char *name)
{
    int ok = ck(vfx_load_shader(name, RED_FS) == 0, "carregar dirty valido");
    ok = ok && load_one_shader(name);
    vfx_seek(0);
    ok = ok && same_rgb(center_pixel(sprite), (Color){255, 0, 0, 255}, "dirty desenha vermelho");
    ok = ok && ck(vfx_load_shader(name, BROKEN_FS) == 0, "quebrar dirty");
    center_pixel(sprite);
    ok = ok && ck(vfx_last_error()[0] != '\0', "dirty gera erro");
    return ok && ck(vfx_load_json(EMPTY_JSON) == 0, "desafixar dirty");
}

static int test_evict_resets_compiled(void)
{
    int ok = prep_dirty_slot("dirty_a") && fill_batch("pad_a", VFX_MAX_LAYERS - 1, RED_FS);
    ok = ok && ck(vfx_load_shader("fresh_blue", BLUE_FS) == 0, "evictar dirty_a com fresh_blue");
    ok = ok && ck(vfx_shader_source("dirty_a") == NULL, "dirty_a removido");
    ok = ok && load_one_shader("fresh_blue");
    vfx_seek(0);
    ok = ok && same_rgb(center_pixel(sprite), (Color){0, 0, 255, 255}, "fresh_blue desenha azul");
    return ok && ck(vfx_last_error()[0] == '\0', "fresh_blue sem erro herdado");
}

static int test_evict_resets_error(void)
{
    int ok = prep_dirty_slot("dirty_b") && fill_batch("pad_b", VFX_MAX_LAYERS - 1, RED_FS);
    ok = ok && ck(vfx_load_shader("fresh_bad", BROKEN_FS) == 0, "evictar dirty_b com fresh_bad");
    ok = ok && load_one_shader("fresh_bad");
    vfx_seek(0);
    ok = ok && same_rgb(pixel_at(sprite, 10, 10), (Color){24, 24, 32, 255}, "fresh_bad nao herda shader antigo");
    return ok && ck(strstr(vfx_last_error(), "fresh_bad.fs") != NULL, "erro cita fresh_bad");
}

static int load_32_active_effect(const char *prefix)
{
    char json[4096];
    int pos = snprintf(json, sizeof json, "{\"id\":\"full\",\"duration\":10,\"seed\":1,\"layers\":[");
    for (int i = 0; i < VFX_MAX_LAYERS; i++)
        pos += snprintf(json + pos, sizeof json - (size_t)pos,
                        "%s{\"type\":\"shader\",\"shader\":\"%s_%d\"}", i ? "," : "", prefix, i);
    snprintf(json + pos, sizeof json - (size_t)pos, "]}");
    return ck(vfx_load_json(json) == 0, "carregar efeito com 32 shaders");
}

static int test_all_32_pinned_and_invalid(void)
{
    if (!ck(vfx_load_json(EMPTY_JSON) == 0, "limpar antes dos 32")) return 0;
    if (!fill_batch("all", VFX_MAX_LAYERS, RED_FS) || !load_32_active_effect("all")) return 0;
    if (!ck(vfx_load_shader("overflow_33", BLUE_FS) != 0, "33o recusado com 32 ativos")) return 0;
    if (!ck(vfx_last_error()[0] != '\0', "erro explicito na saturacao 32/32")) return 0;
    if (!ck(vfx_shader_source("overflow_33") == NULL, "overflow_33 nao entrou")) return 0;
    if (!check_32_resident("all")) return 0;
    if (!ck(vfx_load_json(EMPTY_JSON) == 0, "liberar 32 ativos")) return 0;
    if (!ck(vfx_load_shader("bad-name", BLUE_FS) != 0, "nome invalido recusado")) return 0;
    if (!ck(vfx_shader_source("all_0") != NULL, "nome invalido nao evicta all_0")) return 0;
    return ck(vfx_load_shader("overflow_33", BLUE_FS) == 0, "destrava apos trocar efeito");
}

static int test_source_aliasing_no_uaf(void)
{
    char name[VFX_NAME_LEN];
    if (!ck(vfx_load_json(EMPTY_JSON) == 0, "limpar antes do alias")) return 0;
    if (!ck(vfx_load_shader("av_0", GREEN_FS) == 0, "carregar av_0")) return 0;
    const char *victim_src = vfx_shader_source("av_0");
    if (!ck(victim_src != NULL, "fonte de av_0")) return 0;
    for (int i = 1; i < VFX_MAX_LAYERS; i++) {
        snprintf(name, sizeof name, "av_%d", i);
        if (!ck(vfx_load_shader(name, RED_FS) == 0, name)) return 0;
    }
    if (!ck(vfx_load_shader("alias_evict", victim_src) == 0, "evictar usando fonte da vitima")) return 0;
    const char *copied = vfx_shader_source("alias_evict");
    if (!ck(copied != NULL && strcmp(copied, GREEN_FS) == 0, "conteudo copiado antes da eviccao")) return 0;
    if (!ck(vfx_load_shader("alias_evict", copied) == 0, "auto-atualizar usando proprio ponteiro")) return 0;
    if (!load_one_shader("alias_evict")) return 0;
    vfx_seek(0);
    return same_rgb(center_pixel(sprite), (Color){0, 255, 0, 255}, "alias_evict desenha verde");
}

static int test_bad_meta_no_evict(void)
{
    const char *bad_meta = HEAD "uniform float x; // @range 5 1\nvoid main() { finalColor = vec4(1.0); }\n";
    if (!ck(vfx_load_json(EMPTY_JSON) == 0, "limpar antes do bad_meta")) return 0;
    if (!fill_batch("meta", VFX_MAX_LAYERS, RED_FS)) return 0;
    if (!ck(vfx_load_shader("bad_meta", bad_meta) != 0, "bad_meta recusado")) return 0;
    if (!ck(strstr(vfx_last_error(), "bad_meta.fs") != NULL, "erro cita bad_meta.fs")) return 0;
    if (!ck(vfx_shader_source("bad_meta") == NULL, "bad_meta nao ocupa slot")) return 0;
    if (!check_32_resident("meta")) return 0;
    if (!ck(vfx_load_shader("meta_32", GREEN_FS) == 0, "carregar meta_32")) return 0;
    return ck(vfx_shader_source("meta_0") == NULL && vfx_shader_source("meta_1") != NULL, "LRU preservado");
}

static int test_missing_helpers(void)
{
    if (!ck(vfx_load_json(EMPTY_JSON) == 0, "limpar antes de missing")) return 0;
    if (!fill_batch("mh", VFX_MAX_LAYERS, RED_FS)) return 0;
    if (!ck(vfx_shader_missing("mh_0") == 0 && vfx_shader_active_missing("mh_0") == 0, "mh_0 residente")) return 0;
    if (!ck(vfx_load_shader("mh_extra", GREEN_FS) == 0, "evictar mh_1")) return 0;
    if (!ck(vfx_shader_missing("mh_1") == 1 && vfx_shader_active_missing("mh_1") == 0, "mh_1 ausente inativo")) return 0;
    if (!load_one_shader("mh_1")) return 0;
    if (!ck(vfx_shader_missing("mh_1") == 1 && vfx_shader_active_missing("mh_1") == 1, "mh_1 ausente ativo")) return 0;
    if (!ck(vfx_load_shader("mh_1", GREEN_FS) == 0, "recarregar mh_1")) return 0;
    return ck(vfx_shader_missing("mh_1") == 0 && vfx_shader_active_missing("mh_1") == 0, "mh_1 restaurado");
}

static int run_evict_suite(void)
{
    if (!test_internal_and_sequence() || !test_lru_by_source_and_draw()) return 0;
    if (!test_active_pinned_all_types()) return 0;
    return test_evict_resets_compiled() && test_evict_resets_error();
}

static int run_safety_suite(void)
{
    if (!test_all_32_pinned_and_invalid() || !test_source_aliasing_no_uaf()) return 0;
    return test_bad_meta_no_evict() && test_missing_helpers();
}

int main(void)
{
    if (!gpu_open("test_shader_evict")) return SKIP_CODE;
    sprite = LoadTexture("sprites/teste.png");
    int ok = sprite.id != 0 && run_evict_suite() && run_safety_suite();
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
