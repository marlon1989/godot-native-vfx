/* Fase 1: texto JSON -> VfxEffect, com erros que citam linha e campo. Não usa GPU. */
#include <stdio.h>
#include <string.h>
#include "vfx.h"

static int ok = 1;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

static void check_error(const char *json, const char *want)
{
    VfxEffect e;
    char err[VFX_ERR_LEN];
    int rc = vfx_parse(json, &e, err, sizeof err);
    if (rc != 0 && strcmp(err, want) == 0) return;
    printf("FAIL erro: esperado \"%s\", obtido rc=%d \"%s\"\n", want, rc, err);
    ok = 0;
}

static void test_valid(void)
{
    const char *json =
        "{\"id\":\"teste\",\"duration\":24,\"seed\":1337,\"layers\":["
        "{\"type\":\"flipbook\",\"start\":2,\"sheet\":\"fx_teste\",\"frames\":8,\"fps\":30,"
        "\"scale\":1.5,\"rotation\":90,\"blend\":\"add\"},"
        "{\"type\":\"flash\",\"color\":\"#11223344\",\"intensity\":2,\"frames\":3}]}";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse válido");
    check(strcmp(e.id, "teste") == 0 && e.duration == 24 && e.seed == 1337, "id/duration/seed");
    check(e.layer_count == 2, "layer_count");
    VfxFlipbook *f = &e.layers[0].as.flipbook;
    check(e.layers[0].type == VFX_LAYER_FLIPBOOK && e.layers[0].start == 2, "tipo/start flipbook");
    check(strcmp(f->sheet, "fx_teste") == 0 && f->frames == 8 && f->fps == 30.0f, "sheet/frames/fps");
    check(f->scale == 1.5f && f->rotation == 90.0f && f->blend == VFX_BLEND_ADD, "scale/rotation/blend");
    VfxFlash *h = &e.layers[1].as.flash;
    check(e.layers[1].type == VFX_LAYER_FLASH && e.layers[1].start == 0, "tipo/start flash");
    check(h->color.r == 0x11 && h->color.g == 0x22 && h->color.b == 0x33 && h->color.a == 0x44, "cor #rrggbbaa");
    check(h->intensity == 2.0f && h->frames == 3, "intensity/frames");
}

/* Camada flipbook com um campo trocado, na linha 2. */
static void check_layer(const char *fields, const char *want)
{
    char json[400];
    snprintf(json, sizeof json, "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
             "{\"type\":\"flipbook\",\"sheet\":\"s\",\"frames\":2,%s}]}", fields);
    check_error(json, want);
}

static void check_range_errors(void)
{
    check_layer("\"fps\":0", "linha 2: campo \"layers[0].fps\" ausente ou inválido");
    check_layer("\"fps\":1001", "linha 2: campo \"layers[0].fps\" ausente ou inválido");
    check_layer("\"fps\":30,\"scale\":0", "linha 2: campo \"layers[0].scale\" ausente ou inválido");
    check_layer("\"fps\":30,\"start\":-1", "linha 2: campo \"layers[0].start\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"flash\",\"color\":\"#ffffff\",\"frames\":2,\"intensity\":-1}]}",
                "linha 2: campo \"layers[0].intensity\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5.5,\"seed\":1,\"layers\":[]}",
                "linha 1: campo \"duration\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"flipbook\",\"sheet\":\"../x\",\"frames\":2,\"fps\":30}]}",
                "linha 2: campo \"layers[0].sheet\" ausente ou inválido");
}

int main(void)
{
    test_valid();
    check_error("{\n  \"id\": \"a\"\n  \"duration\": 5\n}", "linha 3: JSON inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"layers\":[]}", "linha 1: campo \"seed\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"flash\",\"color\":\"#ffffff\",\"frames\":2},\n"
                "{\"type\":\"particles\"}]}",
                "linha 3: layers[1].type \"particles\" ainda não suportado");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"flash\",\"color\":\"vermelho\",\"frames\":2}]}",
                "linha 2: layers[0].color \"vermelho\" inválida");
    check_range_errors();
    return ok ? 0 : 1;
}
