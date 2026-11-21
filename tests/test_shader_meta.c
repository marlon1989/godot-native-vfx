#include <stdio.h>
#include <string.h>
#include "harness.h"
#include "vfx_shader.h"

static int ok = 1;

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
    check("uniform float a; // @range -1 1", 0, "[{\"name\":\"a\",\"type\":\"float\",\"min\":-1,\"max\":1}]");
    check("uniform float a; // @range 0 2\r\nuniform vec3 b; // @color\r\n", 0,
          "[{\"name\":\"a\",\"type\":\"float\",\"min\":0,\"max\":2},{\"name\":\"b\",\"type\":\"color\"}]");
}

static void test_without_annotation(void)
{
    check("", 0, "[]");
    check("uniform float u_time;\nuniform float a; // comentário comum\nvoid main() {}\n", 0, "[]");
    check("// @range 0 1\nfloat x = 1.0; // @range 0 1\n", 0, "[]");
    check("uniform vec3 u_dir;\nuniform vec3 u_p; // direção\n", 0, "[]");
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

static void test_overflow(void)
{
    const char *src = "uniform float a; // @range 0 1\nuniform float b; // @range 0 1\nuniform float c; // @range 0 1\n";
    char out[80];
    int rc = vfx_shader_meta_json(src, out, sizeof out);
    if (rc != 0 && strcmp(out, "anotações demais") == 0) return;
    printf("FAIL overflow: esperado erro \"anotações demais\", obtido rc=%d \"%s\"\n", rc, out);
    ok = 0;
}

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

static int test_driver_eliminated_uniform(void)
{
    const char *src =
        "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\n"
        "uniform float u_used; // @range 0 5\n"
        "uniform float u_dead; // @range 0 1\n"
        "uniform vec3 u_dead_col; // @color\n"
        "void main() { finalColor = vec4(u_used, 0.0, 0.0, 1.0); }\n";
    const char *eff = "{\"id\":\"m\",\"duration\":10,\"seed\":1,\"layers\":[{\"type\":\"shader\",\"shader\":\"parcial\"}]}";
    const char *want =
        "[{\"name\":\"u_used\",\"type\":\"float\",\"min\":0,\"max\":5},"
        "{\"name\":\"u_dead\",\"type\":\"float\",\"min\":0,\"max\":1,\"active\":false},"
        "{\"name\":\"u_dead_col\",\"type\":\"color\",\"active\":false}]";
    vfx_shutdown();
    if (!gpu_open("test_shader_meta")) return SKIP_CODE;
    int fine = vfx_load_shader("parcial", src) == 0 && vfx_load_json(eff) == 0;
    const char *got = vfx_shader_uniforms_json(0);
    if (!fine || strcmp(got, want) != 0) {
        printf("FAIL uniform eliminado: esperado \"%s\", obtido \"%s\"\n", want, got);
        ok = 0;
    }
    vfx_shutdown();
    CloseWindow();
    return ok ? 0 : 1;
}

int main(void)
{
    test_valid();
    test_without_annotation();
    test_malformed();
    test_overflow();
    test_error_is_per_shader();
    if (!ok) return 1;
    return test_driver_eliminated_uniform();
}
