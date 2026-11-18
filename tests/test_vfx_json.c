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
    char err[VFX_ERR_LEN] = "";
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
        "\"scale\":1.5,\"rotation\":90,\"blend\":\"add\",\"x\":-1000000,\"y\":1000000},"
        "{\"type\":\"flash\",\"color\":\"#11223344\",\"intensity\":2,\"frames\":3}]}";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse válido");
    check(strcmp(e.id, "teste") == 0 && e.duration == 24 && e.seed == 1337, "id/duration/seed");
    check(e.layer_count == 2, "layer_count");
    VfxFlipbook *f = &e.layers[0].as.flipbook;
    check(f->x == -VFX_LIMIT && f->y == VFX_LIMIT, "posição flipbook nos limites");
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
        "\"x\":1000000,\"y\":-1000000,\"blend\":\"add\","
        "\"life\":{\"min\":8,\"max\":16},\"speed\":{\"min\":120,\"max\":260},"
        "\"angle\":{\"min\":10,\"max\":20},\"gravity\":{\"min\":-5,\"max\":5},"
        "\"scale\":{\"min\":0.8,\"max\":1.2,\"curve\":[[0,1],[1,0]]},"
        "\"color\":{\"gradient\":[[0,\"#fff6c0\"],[1,\"#ff6a0000\"]]}},"
        "{\"type\":\"particles\",\"life\":{\"min\":1,\"max\":1}}]}";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse particles válido");
    const VfxParticles *p = &e.layers[0].as.particles;
    check(p->x == VFX_LIMIT && p->y == -VFX_LIMIT && p->blend == VFX_BLEND_ADD, "posição e blend de particles");
    check(e.layers[0].type == VFX_LAYER_PARTICLES && e.layers[0].start == 2, "tipo/start particles");
    check(p->max_particles == 100 && p->rate == 12.5f && p->burst == 30, "max_particles/rate/burst");
    check(p->life.min == 8 && p->life.max == 16 && p->speed.min == 120 && p->speed.max == 260, "life/speed");
    check(p->angle.min == 10 && p->angle.max == 20 && p->gravity.min == -5 && p->gravity.max == 5, "angle/gravity");
    check(p->scale.min == 0.8f && p->scale.max == 1.2f && p->scale.has_curve, "scale com curva");
    check(p->color.has_gradient && p->color.samples[0].r == 0xff && p->color.samples[63].a == 0, "gradiente");
    p = &e.layers[1].as.particles; /* padrões */
    check(p->x == 0 && p->y == 0 && p->blend == VFX_BLEND_ALPHA, "padrões posição e blend de particles");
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
    check_particles("\"start\":600000,\"life\":{\"min\":1,\"max\":600000}", life);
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

static void test_trail_valid(void)
{
    const char *json =
        "{\"id\":\"t\",\"duration\":24,\"seed\":1,\"layers\":["
        "{\"type\":\"trail\",\"start\":3,\"width\":6.5,\"duration\":40,\"velocity\":{\"x\":180,\"y\":-120},"
        "\"gravity\":240,\"x\":-0.5,\"y\":1.25,\"texture\":\"fx_teste\",\"gradient\":[[0,\"#ff0000\"],[1,\"#0000ff80\"]]},"
        "{\"type\":\"trail\",\"width\":2,\"duration\":1}]}";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse trail válido");
    const VfxTrail *t = &e.layers[0].as.trail;
    check(t->x == -0.5f && t->y == 1.25f, "posição fracionária do rastro");
    check(e.layers[0].type == VFX_LAYER_TRAIL && e.layers[0].start == 3, "tipo/start trail");
    check(t->width == 6.5f && t->duration == 40, "width/duration");
    check(t->vx == 180.0f && t->vy == -120.0f && t->gravity == 240.0f, "velocity/gravity");
    check(strcmp(t->texture, "fx_teste") == 0, "texture");
    check(t->gradient.has_gradient && t->gradient.samples[0].r == 255 && t->gradient.samples[0].b == 0, "gradient início");
    check(t->gradient.samples[63].b == 255 && t->gradient.samples[63].a == 0x80, "gradient fim (alfa de 8 dígitos)");
    t = &e.layers[1].as.trail;
    check(t->vx == 0 && t->vy == 0 && t->gravity == 0, "padrões velocity/gravity");
    check(t->texture[0] == '\0' && !t->gradient.has_gradient && e.layers[1].start == 0, "padrões texture/gradient/start");
}

/* Camada trail na linha 2; `fields` completa ou quebra a camada. */
static void check_trail(const char *fields, const char *want)
{
    char json[600];
    snprintf(json, sizeof json, "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
             "{\"type\":\"trail\",%s}]}", fields);
    check_error(json, want);
}

static void test_position_errors(void)
{
    const char *x = "linha 2: campo \"layers[0].x\" ausente ou inválido";
    const char *y = "linha 2: campo \"layers[0].y\" ausente ou inválido";
    check_layer("\"fps\":1,\"x\":1000001", x);
    check_layer("\"fps\":1,\"y\":-1000001", y);
    check_particles(LIFE "\"x\":-1000001", x);
    check_particles(LIFE "\"y\":1000001", y);
    check_trail("\"width\":4,\"duration\":5,\"x\":1000001", x);
    check_trail("\"width\":4,\"duration\":5,\"y\":-1000001", y);
    check_particles(LIFE "\"blend\":\"screen\"", "linha 2: layers[0].blend \"screen\" inválido");
    check_particles(LIFE "\"blend\":null", "linha 2: campo \"layers[0].blend\" ausente ou inválido");
}

static void test_trail_errors(void)
{
    const char *width = "linha 2: campo \"layers[0].width\" ausente ou inválido";
    const char *duration = "linha 2: campo \"layers[0].duration\" ausente ou inválido";
    const char *velocity = "linha 2: campo \"layers[0].velocity\" ausente ou inválido";
    check_trail("\"duration\":5", width);
    check_trail("\"width\":0,\"duration\":5", width);
    check_trail("\"width\":1001,\"duration\":5", width);
    check_trail("\"width\":4", duration);
    check_trail("\"width\":4,\"duration\":0", duration);
    check_trail("\"width\":4,\"duration\":601", duration);
    check_trail("\"width\":4,\"duration\":2.5", duration);
    check_trail("\"width\":4,\"duration\":5,\"velocity\":5", velocity);
    check_trail("\"width\":4,\"duration\":5,\"velocity\":{\"x\":\"a\"}", "linha 2: campo \"layers[0].velocity.x\" ausente ou inválido");
    check_trail("\"width\":4,\"duration\":5,\"velocity\":{\"y\":2000000}", "linha 2: campo \"layers[0].velocity.y\" ausente ou inválido");
    check_trail("\"width\":4,\"duration\":5,\"gravity\":2000000", "linha 2: campo \"layers[0].gravity\" ausente ou inválido");
    check_trail("\"width\":4,\"duration\":5,\"texture\":\"../x\"", "linha 2: campo \"layers[0].texture\" ausente ou inválido");
    check_trail("\"width\":4,\"duration\":5,\"texture\":5", "linha 2: campo \"layers[0].texture\" ausente ou inválido");
    check_trail("\"width\":4,\"duration\":5,\"gradient\":[[0,\"vermelho\"]]", "linha 2: campo \"layers[0].gradient\" ausente ou inválido");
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

/* Erro de campo da raiz cita a linha do token-chave no nível 1; campo ausente cita a linha do '{'. Linhas à mão. */
static void check_root_lines(void)
{
    check_error("{\n\"id\":\"a\",\n\"duration\":5,\n\"seed\":-1,\n\"layers\":[]\n}",
                "linha 4: campo \"seed\" ausente ou inválido");
    check_error("{\n\"id\":\"a\",\n\"duration\":5.5,\n\"seed\":1,\n\"layers\":[]}",
                "linha 3: campo \"duration\" ausente ou inválido");
    check_error("{\n\"id\":\"a\",\n\"duration\":5,\n\"seed\":1,\n\"layers\":5}",
                "linha 5: campo \"layers\" ausente ou inválido");
    check_error("{\n\"id\":\"a\",\n\"duration\":5,\n\"glow\":{\"levels\":[1]},\n\"seed\":1,\n\"layers\":[]}",
                "linha 4: campo \"glow.levels\" ausente ou inválido");
    check_error("{\n\"id\":\"a\",\n\"duration\":5,\n\"seed\":1,\n\"motion\":{\"velocity\":[1,2]},\n\"layers\":[]}",
                "linha 5: campo \"motion.velocity\" ausente ou inválido");
    check_error("\n\n{\"id\":\"a\",\"duration\":5,\"layers\":[]}", "linha 3: campo \"seed\" ausente ou inválido");
    check_error("{\r\n\"id\":\"a\",\r\n\"duration\":5,\r\n\"seed\":-1,\r\n\"layers\":[]}",
                "linha 4: campo \"seed\" ausente ou inválido");
}

/* Decoys: a mesma chave em outro nível ou dentro de string não pode enganar a busca. */
static void check_root_decoys(void)
{
    check_error("{\n\"layers\":[\n{\"type\":\"trail\",\"width\":4,\"duration\":40}],\n\"id\":\"a\",\n\"duration\":5.5,\n\"seed\":1}",
                "linha 5: campo \"duration\" ausente ou inválido");
    check_error("{\n\"id\":\"seed\",\n\"duration\":5,\n\"seed\":-1,\n\"layers\":[]}",
                "linha 4: campo \"seed\" ausente ou inválido");
    check_error("{\n\"id\":\"x\\\"seed\\\":1\",\n\"duration\":5,\n\"seed\":-1,\n\"layers\":[]}",
                "linha 4: campo \"seed\" ausente ou inválido");
    /* uma aspa escapada sozinha troca a paridade das aspas: sem tratar \" a chave some. */
    check_error("{\n\"id\":\"a\\\"b\",\n\"duration\":5,\n\"seed\":-1,\n\"layers\":[]}",
                "linha 4: campo \"seed\" ausente ou inválido");
}

/* Mais de VFX_MAX_LAYERS camadas: a linha citada é a do "layers" (linha 5). */
static void check_too_many_layers(void)
{
    static char json[4096];
    int n = snprintf(json, sizeof json, "{\n\"id\":\"a\",\n\"duration\":5,\n\"seed\":1,\n\"layers\":[");
    for (int i = 0; i < 33; i++)
        n += snprintf(json + n, sizeof json - (size_t)n, "%s{\"type\":\"flash\",\"color\":\"#ffffff\",\"frames\":1}", i ? "," : "");
    snprintf(json + n, sizeof json - (size_t)n, "]}");
    check_error(json, "linha 5: layers tem mais de 32 camadas");
}

/* errsz 16 com erro de raiz na linha 4: NUL dentro de 16 bytes, prefixo preservado, nada escrito além de errsz. */
static void check_root_truncated(void)
{
    const char *json = "{\n\"id\":\"a\",\n\"duration\":5,\n\"seed\":-1,\n\"layers\":[]}";
    char buf[64];
    VfxEffect e;
    memset(buf, 'S', sizeof buf);
    int rc = vfx_parse(json, &e, buf, 16);
    check(rc != 0 && memchr(buf, '\0', 16) != NULL, "erro truncado termina em NUL dentro de errsz");
    check(strncmp(buf, "linha 4: ", 9) == 0, "prefixo \"linha 4: \" com errsz 16");
    check(buf[16] == 'S', "vfx_parse não escreve além de errsz");
}

int main(void)
{
    test_valid();
    test_position_errors();
    test_shader_valid();
    test_shader_errors();
    test_particles_valid();
    test_particles_errors();
    test_trail_valid();
    test_trail_errors();
    check_error("{\n  \"id\": \"a\"\n  \"duration\": 5\n}", "linha 3: JSON inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"layers\":[]}", "linha 1: campo \"seed\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"flash\",\"color\":\"#ffffff\",\"frames\":2},\n"
                "{\"type\":\"trail\"}]}",
                "linha 3: campo \"layers[1].width\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"flash\",\"color\":\"vermelho\",\"frames\":2}]}",
                "linha 2: layers[0].color \"vermelho\" inválida");
    check_range_errors();
    check_root_lines();
    check_root_decoys();
    check_too_many_layers();
    check_root_truncated();
    return ok ? 0 : 1;
}
