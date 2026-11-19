#ifndef VFX_TEX3D_H
#define VFX_TEX3D_H

#include "vfx.h"

/* Textura de sprites/<name> (ex.: "demo/Textures/Flare01.png") com o lado maior em no máximo 512 px; cache por
 * nome até vfx_3d_free_textures. id 0 = não carregou. */
Texture2D vfx_3d_texture(const char *name);
Texture2D vfx_3d_texture_linear(const char *name);
/* Textura do rastro: repete (wrap). Com red_alpha, sRGB usa RGB branco e alfa = vermelho; linear usa RGBA16F do PNG. */
Texture2D vfx_3d_trail_texture(const char *name, int red_alpha, int linear);
/* Textura branca 1x1 para as camadas sem textura. */
Texture2D vfx_3d_white(void);
void vfx_3d_free_textures(void);

Texture2D vfx_texture_linear(const Image *img, const char *png_path);

#endif
