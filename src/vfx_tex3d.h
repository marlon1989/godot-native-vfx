#ifndef VFX_TEX3D_H
#define VFX_TEX3D_H

#include "vfx.h"

Texture2D vfx_3d_texture(const char *name);
Texture2D vfx_3d_texture_linear(const char *name);
Texture2D vfx_3d_trail_texture(const char *name, int red_alpha, int linear);
Texture2D vfx_3d_white(void);
void vfx_3d_free_textures(void);

Texture2D vfx_texture_linear(const Image *img, const char *png_path);

#endif
