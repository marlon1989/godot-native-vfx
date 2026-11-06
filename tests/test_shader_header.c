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

static void check_sem_duplicatas(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[256], names[32][64];
    int n = 0;
    if (!f) { printf("FAIL não abriu %s\n", path); ok = 0; return; }
    while (fgets(line, sizeof line, f)) {
        char *p = strchr(line, '('), *semi = strchr(line, ';'), *end, *start;
        if (!p || !semi || semi < p || strstr(line, "#define")) continue;
        for (end = p; end > line && (end[-1] == ' ' || end[-1] == '*'); end--);
        for (start = end; start > line && start[-1] != ' ' && start[-1] != '*'; start--);
        if (end <= start || end - start >= 64) continue;
        char name[64];
        snprintf(name, sizeof name, "%.*s", (int)(end - start), start);
        for (int i = 0; i < n; i++)
            if (strcmp(names[i], name) == 0) {
                printf("FAIL protótipo duplicado em %s: %s\n", path, name);
                ok = 0;
            }
        if (n < 32) strncpy(names[n++], name, sizeof names[0] - 1);
    }
    fclose(f);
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
    check_sem_duplicatas("src/vfx_shader.h");
    return ok ? 0 : 1;
}
