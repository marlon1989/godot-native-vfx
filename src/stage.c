#include "stage.h"
#include "vfx_shader.h"
#include <stddef.h>

#if defined(__EMSCRIPTEN__)
#define STAGE_HEAD "#version 300 es\n"
#else
#define STAGE_HEAD "#version 330\n"
#endif
static const char *STAGE_LINEAR_SRC =
STAGE_HEAD
VFX_SRGB_FRAGMENT_PREFIX
"uniform sampler2D texture0;\n"
"uniform vec4 colDiffuse;\n"
VFX_SRGB_TO_LINEAR_FN
"void main() {\n"
"  vec4 c = texture(texture0, fragTexCoord) * colDiffuse * fragColor;\n"
"  finalColor = vec4(s2l1(c.r), s2l1(c.g), s2l1(c.b), c.a);\n"
"}\n";

static int linear = 0;
static Shader stage_shader;

void stage_set_linear(int on) { linear = on != 0; }

static Shader linear_shader(void)
{
    if (!stage_shader.id) stage_shader = LoadShaderFromMemory(NULL, STAGE_LINEAR_SRC);
    return stage_shader;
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

void stage_shutdown(void)
{
    if (stage_shader.id) UnloadShader(stage_shader);
    if (tex_manequim.id) UnloadTexture(tex_manequim);
    if (tex_teste.id) UnloadTexture(tex_teste);
    stage_shader = (Shader){0};
    tex_manequim = tex_teste = (Texture2D){0};
    manequim_loaded = teste_loaded = 0;
    linear = background = target_mode = 0;
}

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
    Texture2D *texture = target_mode == 1 ? &tex_manequim : target_mode == 2 ? &tex_teste : NULL;
    int *loaded = target_mode == 1 ? &manequim_loaded : &teste_loaded;
    const char *path = target_mode == 1 ? "sprites/manequim.png" : "sprites/teste.png";
    if (!texture) return (Texture2D){0};
    if (!*loaded) {
        *texture = LoadTexture(path);
        *loaded = 1;
    }
    return *texture;
}

static void draw_checker(int width, int height)
{
    for (int y = 0; y < height; y += CHECK_SIZE) {
        int first = (y / CHECK_SIZE) % 2;
        for (int x = first * CHECK_SIZE; x < width; x += 2 * CHECK_SIZE)
            DrawRectangle(x, y, CHECK_SIZE, CHECK_SIZE, CHECK_B);
    }
}

void stage_draw(Texture2D sprite, int width, int height)
{
    Color color = background == 1 ? STAGE_LIGHT : background == 2 ? CHECK_A : STAGE_DARK;
    if (linear) {
        Shader sh = linear_shader();
        ClearBackground(BLANK);
        BeginShaderMode(sh);
        DrawRectangle(0, 0, width, height, color);
    } else ClearBackground(color);
    if (background == 2) draw_checker(width, height);
    if (sprite.id > 0) DrawTexture(sprite, (width - sprite.width) / 2, (height - sprite.height) / 2, WHITE);
    if (linear) EndShaderMode();
}
