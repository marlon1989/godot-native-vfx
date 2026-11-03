#ifndef VFX_3D_H
#define VFX_3D_H

#include "vfx.h"

/* Desenho 3D (Fase 6B), chamado por vfx_draw depois das camadas 2D: com a câmera do efeito, um billboard por
 * particles3d ativa (start <= frame < start + life). frame = frame atual do efeito. */
void vfx_3d_draw(const VfxEffect *e, int frame);

/* Textura de sprites/<name> (ex.: "demo/Textures/Flare01.png") com o lado maior em no máximo 512 px; cache por
 * nome até vfx_3d_free_textures. id 0 = não carregou. */
Texture2D vfx_3d_texture(const char *name);
void vfx_3d_free_textures(void);

#endif
