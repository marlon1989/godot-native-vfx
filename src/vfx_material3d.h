#ifndef VFX_MATERIAL3D_H
#define VFX_MATERIAL3D_H

#include "vfx.h"

/* Material 3D (Fase 6D): shader por camada, samplers (texturas e gradientes), malhas .obj e culling.
 * Gradiente de um sampler: Image de 64x64 do GradientTexture2D do Godot (só CPU). */
Image vfx_gradient2d_image(const VfxSampler *s);

typedef struct { int layer, frame, linear; } VfxMat3dCtx;

/* Prepara a camada para desenhar: flush do batch, shader com u_time = frame/60 (quadro do efeito, como o TIME global do
 * Godot) e samplers, e culling. `mat` recebe o material padrão do raylib, com o shader da camada quando há um.
 * 0 = o shader não está pronto (erro em vfx_last_error). `layer` indexa o cache de gradientes. */
int vfx_mat3d_begin(const VfxParticles3d *c, const VfxMat3dCtx *ctx, Material *mat);
/* Fecha o que vfx_mat3d_begin abriu. */
void vfx_mat3d_end(void);
/* Malha de sprites/<path> (.obj), carregada no primeiro uso; NULL se não carregou. */
const Model *vfx_mat3d_model(const char *path);
/* Libera gradientes e malhas ao carregar um efeito. */
void vfx_mat3d_free(void);

#endif
