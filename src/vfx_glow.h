#ifndef VFX_GLOW_H
#define VFX_GLOW_H

#include "vfx.h"

/* Glow (Fase 6H-H2, Godot 4.7.2): soma os níveis borrados da cena em `dst` = scene + intensity · níveis, sem clamp.
 * 1 = desenhou; 0 = pulou (sem níveis, intensity 0 ou alvo float incompleto): a cena segue como está. */
int vfx_glow_apply(const VfxGlow *g, RenderTexture2D scene, RenderTexture2D dst);

/* Fontes GLSL dos passes internos (vfx_glow_src.c). */
extern const char *const VFX_GLOW_BLUR_SRC;
extern const char *const VFX_GLOW_UP_SRC;
extern const char *const VFX_GLOW_ADD_SRC;

#endif
