#ifndef VFX_SHADER_H
#define VFX_SHADER_H

#include "vfx.h"

#define VFX_META_LEN 2048 /* JSON das anotações de um shader */

/* "#version ..." da plataforma (web = 1: GLSL ES 3.00; 0: GLSL 330) + fonte; 0 = ok, 1 = não coube. */
int vfx_shader_build(int web, const char *src, char *out, int outsz);
/* Anotações `// @range a b` (float) e `// @color` (vec3) -> [{name,type,min,max}]; 0 = ok,
 * senão out recebe "linha N: ...". */
int vfx_shader_meta_json(const char *src, char *out, int outsz);
int vfx_is_ident(const char *s);                 /* [A-Za-z_][A-Za-z0-9_]*, menor que VFX_NAME_LEN */
/* Guarda o fonte de name e marca para recompilar; 0 = ok, senão err recebe o motivo. */
int vfx_shader_store(const char *name, const char *source, char *err, int errsz);
const char *vfx_shader_source(const char *name); /* NULL se nunca guardado */
const char *vfx_shader_error(const VfxEffect *e); /* compilação (shaders do efeito, depois os internos "__") ou uniform; "" se tudo certo */
int vfx_shader_lacks_uniform(const char *shader, const char *uniform); /* 1 = compilado e sem esse uniform */
void vfx_shader_frame_begin(void);               /* esquece o erro de uniform do quadro anterior */
void vfx_shader_clear_errors(void);              /* limpa erros de slots internos no ciclo de vida do efeito */
/* Quad de tela cheia com o shader; quad dá a textura0 e as coordenadas 0..1. */
void vfx_shader_draw(const VfxShader *l, int elapsed, Texture2D quad, Vector2 size);
/* Shader pronto para o desenho 3D (Fase 6D): compila se preciso, põe os uniforms e u_time = elapsed/60. NULL = não
 * está compilado ou falta um uniform (o erro fica em vfx_shader_error). */
const Shader *vfx_shader_use(const VfxShader *l, int elapsed);
/* Pós-processamento: `scene` (render texture, de cabeça para baixo) vira textura0 do quad do tamanho dela.
 * 1 = desenhou; 0 = shader não compilado ou uniform faltando (o erro fica em vfx_shader_error). */
int vfx_shader_post(const VfxShader *l, int elapsed, Texture2D scene);

#endif
