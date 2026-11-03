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

static void test_particles_valid(void)
{
    const char *json =
        "{\"id\":\"p\",\"duration\":24,\"seed\":1,\"layers\":["
        "{\"type\":\"particles\",\"start\":2,\"max_particles\":100,\"rate\":12.5,\"burst\":30,"
        "\"life\":{\"min\":8,\"max\":16},\"speed\":{\"min\":120,\"max\":260},"
        "\"angle\":{\"min\":10,\"max\":20},\"gravity\":{\"min\":-5,\"max\":5},"
        "\"scale\":{\"min\":0.8,\"max\":1.2,\"curve\":[[0,1],[1,0]]},"
        "\"color\":{\"gradient\":[[0,\"#fff6c0\"],[1,\"#ff6a0000\"]]}},"
        "{\"type\":\"particles\",\"life\":{\"min\":1,\"max\":1}}]}";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse particles válido");
    const VfxParticles *p = &e.layers[0].as.particles;
    check(e.layers[0].type == VFX_LAYER_PARTICLES && e.layers[0].start == 2, "tipo/start particles");
    check(p->max_particles == 100 && p->rate == 12.5f && p->burst == 30, "max_particles/rate/burst");
    check(p->life.min == 8 && p->life.max == 16 && p->speed.min == 120 && p->speed.max == 260, "life/speed");
    check(p->angle.min == 10 && p->angle.max == 20 && p->gravity.min == -5 && p->gravity.max == 5, "angle/gravity");
    check(p->scale.min == 0.8f && p->scale.max == 1.2f && p->scale.has_curve, "scale com curva");
    check(p->color.has_gradient && p->color.samples[0].r == 0xff && p->color.samples[63].a == 0, "gradiente");
    p = &e.layers[1].as.particles; /* padrões */
    check(p->max_particles == 256 && p->rate == 0 && p->burst == 0, "padrões max_particles/rate/burst");
    check(p->angle.min == 0 && p->angle.max == 360 && p->scale.min == 1 && p->scale.max == 1, "padrões angle/scale");
    check(p->speed.max == 0 && p->gravity.max == 0 && !p->color.has_gradient, "padrões speed/gravity/cor");
}

/* Camada de partículas na linha 2: `fields` vem depois de uma vida válida (se with_life). */
static void check_particles(const char *fields, const char *want)
{
    char json[500];
    snprintf(json, sizeof json, "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
             "{\"type\":\"particles\",%s}]}", fields);
    check_error(json, want);
}

#define LIFE "\"life\":{\"min\":5,\"max\":9},"

static void test_particles_errors(void)
{
    const char *life = "linha 2: campo \"layers[0].life\" ausente ou inválido";
    check_particles("\"burst\":1", life);
    check_particles("\"life\":{\"min\":0,\"max\":9}", life);
    check_particles("\"life\":{\"min\":9,\"max\":5}", life);
    check_particles("\"life\":{\"min\":5}", life);
    check_particles("\"life\":5", life);
    check_particles("\"life\":{\"min\":5,\"max\":9,\"curve\":[[0,1]]}", life);
    check_particles(LIFE "\"angle\":{\"min\":0,\"max\":9,\"curve\":[[0,1]]}",
                    "linha 2: campo \"layers[0].angle\" ausente ou inválido");
    check_particles(LIFE "\"speed\":{\"min\":3,\"max\":2}", "linha 2: campo \"layers[0].speed\" ausente ou inválido");
    check_particles(LIFE "\"angle\":{\"min\":\"a\",\"max\":2}", "linha 2: campo \"layers[0].angle\" ausente ou inválido");
    check_particles(LIFE "\"scale\":{\"min\":-1,\"max\":2}", "linha 2: campo \"layers[0].scale\" ausente ou inválido");
    check_particles(LIFE "\"max_particles\":0", "linha 2: campo \"layers[0].max_particles\" ausente ou inválido");
    check_particles(LIFE "\"max_particles\":1025", "linha 2: campo \"layers[0].max_particles\" ausente ou inválido");
    check_particles(LIFE "\"max_particles\":2.5", "linha 2: campo \"layers[0].max_particles\" ausente ou inválido");
    check_particles(LIFE "\"rate\":-1", "linha 2: campo \"layers[0].rate\" ausente ou inválido");
    check_particles(LIFE "\"burst\":-1", "linha 2: campo \"layers[0].burst\" ausente ou inválido");
    check_particles(LIFE "\"burst\":1e12", "linha 2: campo \"layers[0].burst\" ausente ou inválido");
    check_particles(LIFE "\"speed\":{\"min\":1,\"max\":2,\"curve\":[]}", "linha 2: campo \"layers[0].speed\" ausente ou inválido");
    check_particles(LIFE "\"speed\":{\"min\":1,\"max\":2,\"curve\":[[0.5,1],[0.5,2]]}", "linha 2: campo \"layers[0].speed\" ausente ou inválido");
    check_particles(LIFE "\"speed\":{\"min\":1,\"max\":2,\"curve\":[[1.5,1]]}", "linha 2: campo \"layers[0].speed\" ausente ou inválido");
    check_particles(LIFE "\"color\":{\"gradient\":[[0,\"vermelho\"]]}", "linha 2: campo \"layers[0].color\" ausente ou inválido");
    check_particles(LIFE "\"color\":{\"gradient\":[]}", "linha 2: campo \"layers[0].color\" ausente ou inválido");
    check_particles(LIFE "\"color\":\"#ffffff\"", "linha 2: campo \"layers[0].color\" ausente ou inválido");
}

/* Camada shader na linha 2. */
static void check_shader(const char *fields, const char *want)
{
    char json[600];
    snprintf(json, sizeof json, "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
             "{\"type\":\"shader\",%s}]}", fields);
    check_error(json, want);
}

static void test_shader_valid(void)
{
    const char *json =
        "{\"id\":\"s\",\"duration\":24,\"seed\":1,\"layers\":["
        "{\"type\":\"shader\",\"start\":3,\"shader\":\"onda_choque\","
        "\"uniforms\":{\"u_intensity\":2.5,\"u_tint\":[1,0.5,0]}},"
        "{\"type\":\"shader\",\"shader\":\"outro\"}]}";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse shader válido");
    const VfxShader *s = &e.layers[0].as.shader;
    check(e.layers[0].type == VFX_LAYER_SHADER && e.layers[0].start == 3, "tipo/start shader");
    check(strcmp(s->shader, "onda_choque") == 0 && s->uniform_count == 2, "nome e contagem de uniforms");
    check(strcmp(s->uniforms[0].name, "u_intensity") == 0 && s->uniforms[0].count == 1 &&
          s->uniforms[0].value[0] == 2.5f, "uniform escalar");
    check(strcmp(s->uniforms[1].name, "u_tint") == 0 && s->uniforms[1].count == 3 &&
          s->uniforms[1].value[0] == 1.0f && s->uniforms[1].value[1] == 0.5f && s->uniforms[1].value[2] == 0.0f,
          "uniform vec3");
    check(e.layers[1].as.shader.uniform_count == 0, "uniforms ausente = nenhum");
}

static void test_shader_errors(void)
{
    const char *name = "linha 2: campo \"layers[0].shader\" ausente ou inválido";
    const char *uniforms = "linha 2: campo \"layers[0].uniforms\" ausente ou inválido";
    check_shader("\"start\":0", name);
    check_shader("\"shader\":\"a/b\"", name);
    check_shader("\"shader\":\"a\\\\b\"", name); /* JSON "a\\b" = a, barra invertida, b */
    check_shader("\"shader\":\"a..b\"", name);
    check_shader("\"shader\":\"a-b\"", name);
    check_shader("\"shader\":\"1a\"", name);
    check_shader("\"shader\":\"\"", name);
    check_shader("\"shader\":\"a\",\"uniforms\":5", uniforms);
    check_shader("\"shader\":\"a\",\"uniforms\":{\"u1\":1,\"u2\":1,\"u3\":1,\"u4\":1,\"u5\":1,"
                 "\"u6\":1,\"u7\":1,\"u8\":1,\"u9\":1}", uniforms);
    const char *one = "linha 2: campo \"layers[0].uniforms.u_x\" ausente ou inválido";
    check_shader("\"shader\":\"a\",\"uniforms\":{\"u_x\":\"a\"}", one);
    check_shader("\"shader\":\"a\",\"uniforms\":{\"u_x\":[]}", one);
    check_shader("\"shader\":\"a\",\"uniforms\":{\"u_x\":[1,2,3,4,5]}", one);
    check_shader("\"shader\":\"a\",\"uniforms\":{\"u_x\":[1,\"a\"]}", one);
    check_shader("\"shader\":\"a\",\"uniforms\":{\"u_x\":1e12}", one);
    check_shader("\"shader\":\"a\",\"uniforms\":{\"1x\":1}",
                 "linha 2: campo \"layers[0].uniforms.1x\" ausente ou inválido");
    check_shader("\"shader\":\"a\",\"uniforms\":{\"a-b\":1}",
                 "linha 2: campo \"layers[0].uniforms.a-b\" ausente ou inválido");
}

int main(void)
{
    test_valid();
    test_shader_valid();
    test_shader_errors();
    test_particles_valid();
    test_particles_errors();
    check_error("{\n  \"id\": \"a\"\n  \"duration\": 5\n}", "linha 3: JSON inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"layers\":[]}", "linha 1: campo \"seed\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"flash\",\"color\":\"#ffffff\",\"frames\":2},\n"
                "{\"type\":\"trail\"}]}",
                "linha 3: layers[1].type \"trail\" ainda não suportado");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"flash\",\"color\":\"vermelho\",\"frames\":2}]}",
                "linha 2: layers[0].color \"vermelho\" inválida");
    check_range_errors();
    return ok ? 0 : 1;
}
