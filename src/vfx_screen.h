#ifndef VFX_SCREEN_H
#define VFX_SCREEN_H

#include "vfx.h"

/* Amplitude do shake no quadro `elapsed` desde o start da camada (px): A·(1−D)^elapsed; 0 se elapsed < 0. */
float vfx_screen_amplitude(const VfxScreen *s, int elapsed);
/* Deslocamento (px) da camada `layer` no quadro `elapsed`: direção do xorshift de (seed do efeito, camada, quadro).
 * Sem estado: a mesma entrada dá o mesmo valor. */
Vector2 vfx_screen_shake(const VfxScreen *s, unsigned int effect_seed, int layer, int elapsed);
/* Cena -> out: shaders de pós-processamento das camadas screen ativas, na ordem das camadas, e o shake somado
 * (arredondado para pixel). Usa duas render textures internas; não pode haver alvo de textura ativo na chamada. */
void vfx_screen_draw(const VfxEffect *e, int frame, RenderTexture2D scene, RenderTexture2D out);
/* Aviso da cadeia linear em 8 bits (alvo float incompleto) enquanto ela estiver assim; "" se não. */
const char *vfx_screen_warning(void);
/* Só testes: 1 = o alvo float da cadeia é tratado como incompleto (o desktop tem float completo). */
void vfx_screen_test_force_incomplete(int on);

#endif
