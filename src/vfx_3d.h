#ifndef VFX_3D_H
#define VFX_3D_H

#include "vfx.h"
#include "vfx_particles3d.h"
#include "vfx_trail3d.h"

/* Desenho 3D (Fase 6C/6D/6E), chamado por vfx_draw depois das camadas 2D: com a câmera do efeito, uma quad ou malha por
 * partícula viva de cada camada particles3d, e a fita de cada trail3d. `sims` e `trails` são o estado de cada camada
 * (índice = índice da camada); `frame` é o quadro atual do efeito (u_time dos materiais é frame/60, como o TIME global
 * do Godot). */
void vfx_3d_draw(const VfxEffect *e, const VfxSim3d *sims, const VfxTrailSim3d *trails, int frame);

/* Textura de sprites/<name> (ex.: "demo/Textures/Flare01.png") com o lado maior em no máximo 512 px; cache por
 * nome até vfx_3d_free_textures. id 0 = não carregou. */
Texture2D vfx_3d_texture(const char *name);
/* Textura do rastro: repete (wrap) e, com red_alpha, rgb branco e alfa = vermelho. Mesmo cache. */
Texture2D vfx_3d_trail_texture(const char *name, int red_alpha);
void vfx_3d_free_textures(void);

Texture2D vfx_texture_linear(const Image *img, const char *png_path);
/* Converte um byte sRGB [0, 255] para linear [0, 255] arredondado. */
unsigned char vfx_s2l_byte(unsigned char b);

#endif
