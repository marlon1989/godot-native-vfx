#include <stdio.h>
#include "stage.h"

/* Palco em linear (H1, C-H1-07): o fundo e o sprite são sRGB e entram em linear; o encode da composição devolve para
 * sRGB. Shader próprio (stage não depende de vfxcore); carregado na primeira vez e mantido até o fim do processo. */
#if defined(__EMSCRIPTEN__)
#define STAGE_HEAD "#version 300 es\n"
#else
#define STAGE_HEAD "#version 330\n"
#endif
static const char *STAGE_LINEAR_SRC =
"precision highp float;\n"
"in vec2 fragTexCoord;\n"
"in vec4 fragColor;\n"
"out vec4 finalColor;\n"
"uniform sampler2D texture0;\n"
"uniform vec4 colDiffuse;\n"
"float s2l1(float x) {\n"
"  x = x > 0.0 ? x : 0.0;\n"
"  return x < 0.04045 ? x / 12.92 : pow((x + 0.055) / 1.055, 2.4);\n"
"}\n"
"void main() {\n"
"  vec4 c = texture(texture0, fragTexCoord) * colDiffuse * fragColor;\n"
"  finalColor = vec4(s2l1(c.r), s2l1(c.g), s2l1(c.b), c.a);\n"
"}\n";

static int linear = 0;

void stage_set_linear(int on) { linear = on != 0; }

static Shader linear_shader(void)
{
    static Shader sh;
    static int loaded;
    char code[1536];
    if (!loaded) {
        snprintf(code, sizeof code, "%s%s", STAGE_HEAD, STAGE_LINEAR_SRC);
        sh = LoadShaderFromMemory(NULL, code);
        loaded = 1;
    }
    return sh;
}

#define STAGE_DARK (Color){24, 24, 32, 255}
#define STAGE_LIGHT (Color){200, 200, 210, 255}
#define CHECK_A (Color){70, 70, 78, 255}
#define CHECK_B (Color){40, 40, 48, 255}
#define CHECK_SIZE 16

static int background = 0;

void stage_set_background(int modo)
{
    background = modo >= 0 && modo <= 2 ? modo : 0;
}

int stage_get_background(void)
{
    return background;
}

static int target_mode = 0;
static Texture2D tex_manequim = {0};
static Texture2D tex_teste = {0};
static int manequim_loaded = 0;
static int teste_loaded = 0;

void stage_set_target(int modo)
{
    target_mode = modo >= 0 && modo <= 2 ? modo : 0;
}

int stage_get_target(void)
{
    return target_mode;
}

Texture2D stage_get_target_texture(void)
{
    if (target_mode == 1) {
        if (!manequim_loaded) {
            tex_manequim = LoadTexture("sprites/manequim.png");
            manequim_loaded = 1;
        }
        return tex_manequim;
    }
    if (target_mode == 2) {
        if (!teste_loaded) {
            tex_teste = LoadTexture("sprites/teste.png");
            teste_loaded = 1;
        }
        return tex_teste;
    }
    return (Texture2D){0};
}

/* Quadrados CHECK_B sobre o quadro já limpo em CHECK_A; cada linha de quadrados começa deslocada da anterior. */
static void draw_checker(int width, int height)
{
    for (int y = 0; y < height; y += CHECK_SIZE) {
        int first = (y / CHECK_SIZE) % 2;
        for (int x = first * CHECK_SIZE; x < width; x += 2 * CHECK_SIZE)
            DrawRectangle(x, y, CHECK_SIZE, CHECK_SIZE, CHECK_B);
    }
}

/* Em linear, o fundo vira um retângulo sob o shader (ClearBackground não passa por shader); o xadrez e o sprite também. */
static void draw_linear(Texture2D sprite, int width, int height)
{
    Shader sh = linear_shader();
    ClearBackground(BLANK);
    BeginShaderMode(sh);
    DrawRectangle(0, 0, width, height, background == 1 ? STAGE_LIGHT : background == 2 ? CHECK_A : STAGE_DARK);
    if (background == 2) draw_checker(width, height);
    if (sprite.id > 0) DrawTexture(sprite, (width - sprite.width) / 2, (height - sprite.height) / 2, WHITE);
    EndShaderMode();
}

void stage_draw(Texture2D sprite, int width, int height)
{
    if (linear) {
        draw_linear(sprite, width, height);
        return;
    }
    ClearBackground(background == 1 ? STAGE_LIGHT : background == 2 ? CHECK_A : STAGE_DARK);
    if (background == 2) draw_checker(width, height);
    if (sprite.id > 0) DrawTexture(sprite, (width - sprite.width) / 2, (height - sprite.height) / 2, WHITE);
}
