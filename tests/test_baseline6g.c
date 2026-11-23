#include <stdio.h>
#include <string.h>
#include "harness.h"

#define EVERY 12
#define FIXTURE "tests/fixtures/6h/baseline_srgb.txt"
#define MIN_LINHAS 13

static int ok = 1;
static void check(int cond, const char *what)
{
    if (!cond) {
        ok = 0;
        printf("FAIL %s\n", what);
    }
}

static unsigned long long fnv1a(const unsigned char *p, int n)
{
    unsigned long long h = 14695981039346656037ULL;
    for (int i = 0; i < n; i++) {
        h ^= p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static int tira(const char *path, Texture2D sprite, RenderTexture2D rt)
{
    char *text = LoadFileText(path);
    int n = 0;
    if (!text) return 0;
    if (vfx_load_json(text) == 0) {
        vfx_seek(0);
        BeginTextureMode(rt);
        stage_draw(sprite, WIDTH, HEIGHT);
        vfx_draw(sprite, WIDTH, HEIGHT);
        EndTextureMode();
        n = vfx_capture_strip(EVERY, 0);
    } else {
        printf("erro de carga em %s: %s\n", path, vfx_last_error());
    }
    UnloadFileText(text);
    return n;
}

static void compara_linha(const char *linha, Texture2D sprite, RenderTexture2D rt, int *lidas)
{
    char path[256];
    int bytes;
    unsigned long long esperado, h = 0;
    if (sscanf(linha, "%255s %d %llx", path, &bytes, &esperado) != 3) {
        ok = 0;
        printf("FAIL linha mal formada: %s", linha);
        return;
    }
    (*lidas)++;
    int n = tira(path, sprite, rt);
    check(n == bytes, "T-07 tamanho da tira igual ao da linha de base");
    if (n > 0) {
        h = fnv1a(vfx_strip_png(), n);
        check(h == esperado, "T-07 bytes da tira iguais ao da linha de base");
    }
    if (n != bytes || n <= 0 || h != esperado)
        printf("  (%s: %d %016llx, base %d %016llx)\n", path, n, h, bytes, esperado);
}

int main(void)
{
    char linha[512];
    int lidas = 0;
    FILE *f = fopen(FIXTURE, "r");
    if (!f) {
        printf("FAIL sem a fixture %s\n", FIXTURE);
        return 1;
    }
    if (!gpu_open("baseline6g")) {
        fclose(f);
        return ok ? SKIP_CODE : 1;
    }
    Texture2D sprite = LoadTexture("sprites/teste.png");
    RenderTexture2D rt = LoadRenderTexture(WIDTH, HEIGHT);
    while (fgets(linha, sizeof linha, f)) compara_linha(linha, sprite, rt, &lidas);
    fclose(f);
    check(lidas >= MIN_LINHAS, "T-07 a fixture tem todas as linhas de base");
    UnloadRenderTexture(rt);
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
