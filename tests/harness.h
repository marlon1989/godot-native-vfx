/* Util dos testes de desenho: janela oculta, render do palco + efeito, leitura do pixel central. */
#ifndef HARNESS_H
#define HARNESS_H

#include <stdio.h>
#include "raylib.h"
#include "stage.h"
#include "vfx.h"

#define SKIP_CODE 77
#define TEST_LOG_LEVEL LOG_WARNING /* nível de log dos testes de GPU */
#define WIDTH 640
#define HEIGHT 360

/* 1 = janela pronta; 0 = sem GPU (o teste deve retornar SKIP_CODE). */
static int gpu_open(const char *title)
{
    SetTraceLogLevel(TEST_LOG_LEVEL);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(WIDTH, HEIGHT, title);
    if (IsWindowReady()) return 1;
    printf("SKIP: sem contexto OpenGL\n");
    return 0;
}

static inline Color pixel_at(Texture2D sprite, int x, int y)
{
    RenderTexture2D target = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(target);
    stage_draw(sprite, WIDTH, HEIGHT);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    Image img = LoadImageFromTexture(target.texture);
    Color c = GetImageColor(img, x, HEIGHT - 1 - y); /* a imagem de uma render texture vem de cabeça para baixo */
    UnloadImage(img);
    UnloadRenderTexture(target);
    return c;
}

static inline Color center_pixel(Texture2D sprite)
{
    return pixel_at(sprite, WIDTH / 2, HEIGHT / 2);
}

static inline int same_rgb(Color got, Color want, const char *where)
{
    if (got.r == want.r && got.g == want.g && got.b == want.b) return 1;
    printf("FAIL %s: esperado (%d,%d,%d), obtido (%d,%d,%d)\n",
           where, want.r, want.g, want.b, got.r, got.g, got.b);
    return 0;
}

static inline void ticks(int n)
{
    for (int i = 0; i < n; i++) vfx_tick();
}

#endif
