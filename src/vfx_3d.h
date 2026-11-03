#ifndef VFX_3D_H
#define VFX_3D_H

#include "vfx.h"
#include "vfx_particles3d.h"

/* Desenho 3D (Fase 6C/6D), chamado por vfx_draw depois das camadas 2D: com a câmera do efeito, uma quad ou malha por
 * partícula viva de cada camada particles3d. `sims` é o estado de cada camada (índice = índice da camada); `frame` é o
 * quadro atual do efeito (u_time de cada camada é frame - start). */
void vfx_3d_draw(const VfxEffect *e, const VfxSim3d *sims, int frame);

/* Textura de sprites/<name> (ex.: "demo/Textures/Flare01.png") com o lado maior em no máximo 512 px; cache por
 * nome até vfx_3d_free_textures. id 0 = não carregou. */
Texture2D vfx_3d_texture(const char *name);
void vfx_3d_free_textures(void);

#endif
