#ifndef VFX_GLOW_H
#define VFX_GLOW_H

#include "vfx.h"

/* Glow (Fase 6H-H2, Godot 4.7.2): soma os níveis borrados da cena em `dst` = scene + intensity · níveis, sem clamp.
 * g NULL = glow não pedido. 1 = desenhou; 0 = pulou (g NULL, sem níveis, intensity 0 ou alvo float incompleto): a cena
 * segue como está. */
int vfx_glow_apply(const VfxGlow *g, RenderTexture2D scene, RenderTexture2D dst);
/* Aviso do glow desligado por alvo float incompleto enquanto a feature estiver pedida assim; "" se não. */
const char *vfx_glow_warning(void);
/* Só testes: 1 = o alvo float do glow é tratado como incompleto (o desktop tem float completo). */
void vfx_glow_test_force_incomplete(int on);

/* Fontes GLSL dos passes internos (vfx_glow_src.c). */
extern const char *const VFX_GLOW_BLUR_SRC;
extern const char *const VFX_GLOW_UP_SRC;
extern const char *const VFX_GLOW_ADD_SRC;

#endif
