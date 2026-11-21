#ifndef STAGE_H
#define STAGE_H

#include "raylib.h"

void stage_draw(Texture2D sprite, int width, int height);
void stage_shutdown(void);

void stage_set_background(int modo);
int stage_get_background(void);

void stage_set_target(int modo);
int stage_get_target(void);
Texture2D stage_get_target_texture(void);

void stage_set_linear(int linear);

#endif
