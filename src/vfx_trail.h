#ifndef VFX_TRAIL_H
#define VFX_TRAIL_H

#include "vfx.h"

/* Ponto do rastro no quadro `elapsed` da camada, em px a partir do centro do palco, sem estado:
 * x = vx·t, y = vy·t + ½·g·t², com t = elapsed/60 s. */
Vector2 vfx_trail_point(const VfxTrail *t, int elapsed);

/* Normal unitária ao segmento de a até b; (0, 0) se o comprimento for menor que 1e-6 (sem NaN). */
Vector2 vfx_trail_normal(Vector2 a, Vector2 b);

/* Desenha a fita do rastro no quadro `elapsed` (cabeça na posição atual, cauda `duration` quadros atrás).
 * `tex` com id 0 = sem textura. Largura afina de 0 na cauda até `width` na cabeça. */
void vfx_trail_draw(const VfxTrail *t, int elapsed, Vector2 center, Texture2D tex);

#endif
