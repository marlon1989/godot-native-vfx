#include <stdio.h>
#include <string.h>
#include "harness.h"
#include "vfx_layer.h"

#define TMP_SHEET "sprites/tmp_desc001_sheet.png"

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

static void write_png(const char *path, Color c)
{
    Image img = GenImageColor(32, 32, c);
    ExportImage(img, path);
    UnloadImage(img);
}

static void cleanup_all(void)
{
    char path[96];
    remove(TMP_SHEET);
    for (int i = 0; i <= VFX_MAX_LAYERS; i++) {
        snprintf(path, sizeof path, "sprites/tmp_desc001_%02d.png", i);
        remove(path);
    }
}

static int test_failed_load_not_cached(Texture2D sprite)
{
    const char *json =
        "{\"id\":\"sc\",\"duration\":12,\"seed\":1,\"layers\":["
        "{\"type\":\"flipbook\",\"start\":0,\"sheet\":\"tmp_desc001_sheet\",\"frames\":1,\"fps\":1}]}";
    remove(TMP_SHEET);
    int ok = ck(vfx_load_json(json) == 0, "carregar flipbook com folha ausente");
    vfx_play(1);
    ok &= same_rgb(center_pixel(sprite), (Color){255, 140, 0, 255}, "ausente desenha palco");
    ok &= ck(vfx_sheet_texture("tmp_desc001_sheet").id == 0, "folha ausente retorna id 0");
    write_png(TMP_SHEET, (Color){255, 0, 0, 255});
    ok &= same_rgb(center_pixel(sprite), (Color){255, 0, 0, 255}, "apos criar arquivo desenha folha");
    remove(TMP_SHEET);
    return ok;
}

static int test_name_too_long_rejected(void)
{
    const char *clean = "{\"id\":\"ok\",\"duration\":4,\"seed\":1,\"layers\":[]}";
    char big[VFX_NAME_LEN + 8];
    int ok = ck(vfx_load_json(clean) == 0, "carregar efeito limpo");
    memset(big, 'a', VFX_NAME_LEN);
    big[VFX_NAME_LEN] = '\0';
    Texture2D t = vfx_sheet_texture(big);
    ok &= ck(t.id == 0, "nome longo retorna id 0");
    ok &= ck(strstr(vfx_last_error(), "sheet:") != NULL, "nome longo registra erro em vfx_last_error");
    return ok;
}

static int fill_and_check_slots(unsigned int *id0, unsigned int *id31)
{
    char name[40];
    int ok = 1;
    for (int i = 0; i < VFX_MAX_LAYERS; i++) {
        snprintf(name, sizeof name, "tmp_desc001_%02d", i);
        Texture2D t = vfx_sheet_texture(name);
        ok &= ck(t.id != 0, "folha valida carrega dentro do limite");
        if (i == 0) *id0 = t.id;
        if (i == VFX_MAX_LAYERS - 1) *id31 = t.id;
    }
    ok &= ck(vfx_last_error()[0] == '\0', "sem erro ate VFX_MAX_LAYERS folhas");
    return ok;
}

static int verify_limit_and_hits(unsigned int id0, unsigned int id31)
{
    int ok = 1;
    ok &= ck(vfx_sheet_texture("tmp_desc001_00").id == id0, "hit na primeira folha com cache cheio");
    ok &= ck(vfx_sheet_texture("tmp_desc001_31").id == id31, "hit na ultima folha com cache cheio");
    ok &= ck(vfx_last_error()[0] == '\0', "cache hit com tabela cheia nao gera erro");
    ok &= ck(vfx_sheet_texture("tmp_desc001_32").id == 0, "33a folha retorna id 0");
    ok &= ck(strstr(vfx_last_error(), "sheet:") != NULL, "33a folha registra erro em vfx_last_error");
    ok &= ck(vfx_sheet_texture("tmp_desc001_00").id == id0, "cache anterior permanece intacto");
    return ok;
}

static int test_limit_and_failed_slots(void)
{
    const char *clean = "{\"id\":\"ok\",\"duration\":4,\"seed\":1,\"layers\":[]}";
    char path[96];
    for (int i = 0; i <= VFX_MAX_LAYERS; i++) {
        snprintf(path, sizeof path, "sprites/tmp_desc001_%02d.png", i);
        write_png(path, (Color){255, 0, 0, 255});
    }
    int ok = ck(vfx_load_json(clean) == 0, "zerar cache de folhas");
    ok &= ck(vfx_sheet_texture("tmp_desc001_missing_a").id == 0, "falha A nao entra no cache");
    ok &= ck(vfx_sheet_texture("tmp_desc001_missing_b").id == 0, "falha B nao entra no cache");
    ok &= ck(vfx_last_error()[0] == '\0', "arquivo ausente nao suja vfx_last_error");
    unsigned int id0 = 0, id31 = 0;
    ok &= fill_and_check_slots(&id0, &id31);
    ok &= verify_limit_and_hits(id0, id31);
    return ok;
}

int main(void)
{
    if (!gpu_open("test_sheet_cache")) return SKIP_CODE;
    Texture2D sprite = LoadTexture("sprites/teste.png");
    int ok = ck(sprite.id != 0, "carregar sprites/teste.png");
    ok &= test_failed_load_not_cached(sprite);
    if (ok) {
        ok &= test_name_too_long_rejected();
        ok &= test_limit_and_failed_slots();
    }
    cleanup_all();
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
