#ifndef VFX_MATERIAL3D_H
#define VFX_MATERIAL3D_H

#include "vfx.h"

Image vfx_gradient2d_image(const VfxSampler *s);

typedef struct { int layer, frame, linear; } VfxMat3dCtx;

int vfx_mat3d_begin(const VfxParticles3d *c, const VfxMat3dCtx *ctx, Material *mat);
void vfx_mat3d_end(void);
const Model *vfx_mat3d_model(const char *path);
void vfx_mat3d_free(void);

#endif
