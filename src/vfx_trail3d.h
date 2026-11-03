#ifndef VFX_TRAIL3D_H
#define VFX_TRAIL3D_H

#include "vfx.h"

/* Rastro 3D (Fase 6E): o segmento do emissor em cada quadro, guardado para ligar a fita. */

/* Segmento no mundo: centro (origem da base mais o movimento) e meio-eixo (coluna y da base). */
typedef struct { float c[3], h[3]; } VfxSeg;

/* Estado de uma camada trail3d: os últimos N − 1 segmentos (N = length), do mais velho (0) ao mais novo; refeito do
 * frame 0. O GPUTrail desenha N − 1, com u = idade/(N − 1): o mais velho fica em u = (N − 2)/(N − 1). */
typedef struct { VfxSeg seg[VFX_TRAIL3D_MAX]; int count; } VfxTrailSim3d;

/* Vértice da fita: posição no mundo, uv (u ao longo da fita, v através dela) e cor (rampa de cor; a textura é do GPU). */
typedef struct { Vector3 p; float uv[2]; unsigned char rgba[4]; } VfxTrailVtx;

/* O que a geometria precisa: a camada, o estado, a câmera (para o billboard) e os quadros desde o start. */
typedef struct { const VfxTrail3d *t; const VfxTrailSim3d *s; Vector3 cam; int elapsed; } VfxTrailView;

/* Zera os segmentos (antes de refazer do frame 0). */
void vfx_trail3d_reset(VfxTrailSim3d *s);
/* Guarda o segmento do quadro `frame` (desde o start da camada); o mais velho sai quando passa de `length`. */
void vfx_trail3d_step(VfxTrailSim3d *s, const VfxEffect *e, const VfxLayer *l, int frame);
/* Triângulos da fita (6 vértices por faixa entre segmentos consecutivos) em `out`; 0 vértices com menos de 2 segmentos. */
int vfx_trail3d_strip(const VfxTrailView *v, VfxTrailVtx *out);
/* Desenha a fita da camada no modo 3D atual, com blend alfa, sem culling e sem escrita de profundidade. */
void vfx_trail3d_draw(const VfxTrail3d *t, const VfxTrailSim3d *s, Camera3D cam, int elapsed);
/* Segmentos da camada (NULL se não for trail3d); para testes. */
const VfxTrailSim3d *vfx_layer_trail3d(int layer);

#endif
