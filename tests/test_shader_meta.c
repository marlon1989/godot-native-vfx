/* Fase 3: anotações `@range` e `@color` dos uniforms -> JSON dos controles. Não usa GPU. */
#include <stdio.h>
#include <string.h>
#include "vfx_shader.h"

static int ok = 1;

/* want = JSON esperado, ou a mensagem de erro quando is_err. */
static void check(const char *src, int is_err, const char *want)
{
    char out[VFX_META_LEN];
    int rc = vfx_shader_meta_json(src, out, sizeof out);
    if ((rc != 0) == is_err && strcmp(out, want) == 0) return;
    printf("FAIL fonte \"%s\": esperado \"%s\", obtido rc=%d \"%s\"\n", src, want, rc, out);
    ok = 0;
}

static void test_valid(void)
{
    check("uniform float u_intensity; // @range 0 5\n"
          "uniform float u_radius;    // @range 0.25 1\n"
          "uniform vec3  u_tint;      // @color\n",
          0,
          "[{\"name\":\"u_intensity\",\"type\":\"float\",\"min\":0,\"max\":5},"
          "{\"name\":\"u_radius\",\"type\":\"float\",\"min\":0.25,\"max\":1},"
          "{\"name\":\"u_tint\",\"type\":\"color\"}]");
    /* sem \n no fim e com \r\n */
    check("uniform float a; // @range -1 1", 0, "[{\"name\":\"a\",\"type\":\"float\",\"min\":-1,\"max\":1}]");
    check("uniform float a; // @range 0 2\r\nuniform vec3 b; // @color\r\n", 0,
          "[{\"name\":\"a\",\"type\":\"float\",\"min\":0,\"max\":2},{\"name\":\"b\",\"type\":\"color\"}]");
}

static void test_without_annotation(void)
{
    check("", 0, "[]");
    check("uniform float u_time;\nuniform float a; // comentário comum\nvoid main() {}\n", 0, "[]");
    check("// @range 0 1\nfloat x = 1.0; // @range 0 1\n", 0, "[]"); /* não é declaração de uniform */
    check("uniform vec3 u_dir;\nuniform vec3 u_p; // direção\n", 0, "[]"); /* vec3 sem @color */
}

static void test_malformed(void)
{
    const char *bad = "linha 2: anotação @range/@color inválida";
    check("void main() {}\nuniform float u_x; // @range 0\n", 1, bad);
    check("void main() {}\nuniform float u_x; // @range a b\n", 1, bad);
    check("void main() {}\nuniform float u_x; // @range 5 1\n", 1, bad);
    check("void main() {}\nuniform float u_x; // @range 1 1\n", 1, bad);
    check("void main() {}\nuniform vec3 u_x; // @range 0 1\n", 1, bad);
    check("void main() {}\nuniform float u_x; // @color\n", 1, bad);
}

/* Saída pequena demais para as anotações: erro, nunca JSON truncado. */
static void test_overflow(void)
{
    const char *src = "uniform float a; // @range 0 1\nuniform float b; // @range 0 1\nuniform float c; // @range 0 1\n";
    char out[80];
    int rc = vfx_shader_meta_json(src, out, sizeof out);
    if (rc != 0 && strcmp(out, "anotações demais") == 0) return;
    printf("FAIL overflow: esperado erro \"anotações demais\", obtido rc=%d \"%s\"\n", rc, out);
    ok = 0;
}

/* O erro de anotação é do slot do shader: só ele limpa o seu, e o erro do JSON não é tocado. */
static void test_error_is_per_shader(void)
{
    const char *bad = "uniform float a; // @range 0\n", *good = "uniform float a; // @range 0 1\n";
    const char *two = "{\"id\":\"e\",\"duration\":5,\"seed\":1,\"layers\":["
                      "{\"type\":\"shader\",\"shader\":\"s\"},{\"type\":\"shader\",\"shader\":\"t\"}]}";
    int fine = vfx_load_json(two) == 0 && vfx_load_shader("s", bad) != 0 && vfx_last_error()[0];
    fine = fine && vfx_load_shader("t", good) == 0 && strstr(vfx_last_error(), "s.fs") != NULL;
    fine = fine && vfx_load_shader("s", good) == 0 && vfx_last_error()[0] == '\0';
    fine = fine && vfx_load_json("{") != 0 && vfx_load_shader("t", good) == 0 && strstr(vfx_last_error(), "JSON");
    if (fine) return;
    printf("FAIL erro por shader: \"%s\"\n", vfx_last_error());
    ok = 0;
}

int main(void)
{
    test_valid();
    test_without_annotation();
    test_malformed();
    test_overflow();
    test_error_is_per_shader();
    return ok ? 0 : 1;
}
