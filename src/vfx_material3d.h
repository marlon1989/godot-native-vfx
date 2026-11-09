#ifndef VFX_MATERIAL3D_H
#define VFX_MATERIAL3D_H

#include "vfx.h"

/* Material 3D (Fase 6D): shader por camada, samplers (texturas e gradientes), malhas .obj e culling.
 * Gradiente de um sampler: Image de 64x64 do GradientTexture2D do Godot (só CPU). */
Image vfx_gradient2d_image(const VfxSampler *s);

/* Prepara a camada para desenhar: flush do batch, shader com u_time = frame/60 (quadro do efeito, como o TIME global do
 * Godot) e samplers, e culling. `mat` recebe o material padrão do raylib, com o shader da camada quando há um.
 * 0 = o shader não está pronto (erro em vfx_last_error). `layer` indexa o cache de gradientes. */
int vfx_mat3d_begin(const VfxParticles3d *c, int layer, int frame, Material *mat);
/* Espaço de cor das camadas 3D (H1): 1 = o material padrão converte albedo e vértice de sRGB para linear. */
void vfx_mat3d_set_linear(int linear);
/* Espaço de cor das camadas 3D (H3): 1 = linear. Em linear, o vértice leva só a rampa e a cor-base vai em u_hdr. */
int vfx_mat3d_linear(void);
/* Fecha o que vfx_mat3d_begin abriu. */
void vfx_mat3d_end(void);
/* Malha de sprites/<path> (.obj), carregada no primeiro uso; NULL se não carregou. */
const Model *vfx_mat3d_model(const char *path);
/* Textura branca 1x1: quads sem textura e malhas sem textura. */
Texture2D vfx_mat3d_white(void);
/* Libera gradientes, malhas e a textura branca (vfx_load_json chama ao carregar). */
void vfx_mat3d_free(void);

#endif
