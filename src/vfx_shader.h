#ifndef VFX_SHADER_H
#define VFX_SHADER_H

#include "vfx.h"

#define VFX_META_LEN 2048

int vfx_shader_build(int web, const char *src, char *out, int outsz);
int vfx_shader_meta_json(const char *src, char *out, int outsz);
int vfx_shader_meta_for(const char *name, char *out, int outsz);
int vfx_is_ident(const char *s);
int vfx_shader_store(const char *name, const char *source, char *err, int errsz);
int vfx_shader_ensure(const char *name, const char *source);
void vfx_shader_compile(const char *name);
void vfx_shader_prepare(const VfxEffect *e);
void vfx_shader_shutdown(void);
int vfx_shader_set_vs(const char *name, const char *vsrc);
const char *vfx_shader_source(const char *name);
const char *vfx_shader_error(const VfxEffect *e);
void vfx_shader_set_active(const VfxEffect *e);
int vfx_shader_active_missing(const char *name);
int vfx_shader_lacks_uniform(const char *shader, const char *uniform);
void vfx_shader_frame_begin(void);
void vfx_shader_clear_errors(void);
void vfx_shader_draw(const VfxShader *l, int elapsed, Texture2D quad, Vector2 size);
const Shader *vfx_shader_use(const VfxShader *l, int elapsed);
int vfx_shader_post(const VfxShader *l, int elapsed, Texture2D scene);

#endif
