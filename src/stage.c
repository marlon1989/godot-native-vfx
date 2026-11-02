#include "stage.h"

#define STAGE_BACKGROUND (Color){24, 24, 32, 255}

void stage_draw(Texture2D sprite, int width, int height)
{
    ClearBackground(STAGE_BACKGROUND);
    DrawTexture(sprite, (width - sprite.width) / 2, (height - sprite.height) / 2, WHITE);
}
