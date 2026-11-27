#include <math.h>
#include <string.h>
#include "vfx_camera.h"

static int has_pos, has_target;
static float view_pos[3], view_target[3];

static int valid_axis(float v)
{
    return isfinite(v) && fabsf(v) <= (float)VFX_LIMIT;
}

void vfx_view_camera_pos(float x, float y, float z)
{
    if (!valid_axis(x) || !valid_axis(y) || !valid_axis(z)) return;
    memcpy(view_pos, (float[3]){x, y, z}, sizeof view_pos);
    has_pos = 1;
}

void vfx_view_camera_target(float x, float y, float z)
{
    if (!valid_axis(x) || !valid_axis(y) || !valid_axis(z)) return;
    memcpy(view_target, (float[3]){x, y, z}, sizeof view_target);
    has_target = 1;
}

void vfx_view_camera_reset(void)
{
    has_pos = 0;
    has_target = 0;
}

VfxCamera vfx_view_camera_resolve(const VfxCamera *base)
{
    VfxCamera cam = base ? *base : (VfxCamera){{0, 2, 6}, {0, -0.5f, 0}, 50};
    if (has_pos) memcpy(cam.position, view_pos, sizeof view_pos);
    if (has_target) memcpy(cam.target, view_target, sizeof view_target);
    return cam;
}
