#include "stage.h"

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

/* Quadrados CHECK_B sobre o quadro já limpo em CHECK_A; cada linha de quadrados começa deslocada da anterior. */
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
    ClearBackground(background == 1 ? STAGE_LIGHT : background == 2 ? CHECK_A : STAGE_DARK);
    if (background == 2) draw_checker(width, height);
    DrawTexture(sprite, (width - sprite.width) / 2, (height - sprite.height) / 2, WHITE);
}
