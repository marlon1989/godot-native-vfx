#ifndef VFX_TRAIL_H
#define VFX_TRAIL_H

#include "vfx.h"

Vector2 vfx_trail_point(const VfxTrail *t, int elapsed);

Vector2 vfx_trail_normal(Vector2 a, Vector2 b);

void vfx_trail_draw(const VfxTrail *t, int elapsed, Vector2 center, Texture2D tex);

#endif
