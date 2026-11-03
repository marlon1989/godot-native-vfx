/* Fase 3: cabeçalho GLSL por plataforma, texto esperado escrito à mão. Não usa GPU. */
#include <stdio.h>
#include <string.h>
#include "vfx_shader.h"

static int ok = 1;

static void check_build(int web, const char *want)
{
    char out[256];
    int rc = vfx_shader_build(web, "void main() {}\n", out, sizeof out);
    if (rc == 0 && strcmp(out, want) == 0) return;
    printf("FAIL web=%d: esperado \"%s\", obtido rc=%d \"%s\"\n", web, want, rc, out);
    ok = 0;
}

int main(void)
{
    check_build(0, "#version 330\nvoid main() {}\n");
    check_build(1, "#version 300 es\nprecision mediump float;\nvoid main() {}\n");
    char small[20];
    if (vfx_shader_build(1, "void main() {}\n", small, sizeof small) == 0) {
        printf("FAIL buffer pequeno aceito\n");
        ok = 0;
    }
    return ok ? 0 : 1;
}
