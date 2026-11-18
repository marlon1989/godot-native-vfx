/* Interno do parser: vfx_json.c e vfx_json3d.c. Não é API da página nem dos testes. */
#ifndef VFX_JSON_INT_H
#define VFX_JSON_INT_H

#include "cJSON.h"
#include "vfx.h"

typedef struct { const char *text; char *err; int errsz; int linear; } Ctx; /* linear: color_space "linear" (H1) */
/* Objeto em análise: a raiz (layer = -1) ou layers[layer]. */
typedef struct { Ctx *c; const cJSON *obj; int line; int layer; } Where;

/* Erro com linha; sempre 1. */
int fail(Ctx *c, int line, const char *fmt, ...);
/* "campo <key> ausente ou inválido" (key ganha o prefixo layers[i]. dentro de uma camada); sempre 1. */
int bad_field(const Where *w, const char *key);
/* Linha da chave `key` no nível 1 da raiz (chave com ponto usa o segmento antes do ponto); sem ela, a do '{' da raiz. */
int root_line(const Ctx *c, const char *key);
/* Número em `key`; required = 0 e ausente devolve 0 e não mexe em *v. */
int get_num(const Where *w, const char *key, int required, double *v);

/* Lista de n números finitos com |v| <= VFX_LIMIT em out (vfx_json3d.c); 0 = ok, 1 = não é essa lista. */
int read_nums(const cJSON *arr, int n, float *out);
/* Caminho em sprites/ terminado em `ext` (".png", ".obj"): sem barra inicial, sem "\" nem ".."; 1 = válido. */
int caminho_ok(const char *s, const char *ext);
/* "campo layers[i].sub.key ausente ou inválido" (vfx_json3d.c); sempre 1. */
int bad_nested(const Where *w, const char *sub, const char *key);
/* Helpers de leitura 3D compartilhados entre vfx_json3d.c e vfx_json_trail.c. */
typedef struct { double lo, hi; int inteiro; } Faixa;
typedef struct { const Where *w; const cJSON *o; const char *grupo; } Campo;
int erro_campo(const Campo *k, const char *key);
int num_in(const Campo *k, const char *key, Faixa r, float *v);
int int_in(const Campo *k, const char *key, Faixa r, int *v);
int vec_in(const Campo *k, const char *key, int n, float *out);
int bool_in(const Campo *k, const char *key, int *v);
int parse_transform(const Where *w, float *m);
int parse_life(const Where *w, int *life);
int parse_trail3d(const Where *w, VfxTrail3d *t);

/* "end" e "follow" da camada (vfx_json_layer.c); start já lido. Padrões: end 0 e follow 1. 0 = ok. */
int parse_end_follow(const Where *w, const char *type, double start, VfxLayer *l);
int parse_position_2d(const Where *w, float *x, float *y);
int parse_blend_2d(const Where *w, VfxBlend *blend);
/* Validação de tempo da camada (start + life <= VFX_LIMIT); 0 = ok. */
int check_layer_timing(const Where *w, const VfxLayer *l);
/* Camadas 3D (vfx_json3d.c): tipo "particles3d" ou "trail3d"; 0 = ok. */
int parse_3d_layer(const Where *w, const char *type, VfxLayer *l);
/* Material com shader (shader, cull, uniforms) de uma camada particles3d (vfx_json_mat.c); 0 = ok. */
int parse_shader3d(const Where *w, VfxParticles3d *p);
/* draw.mesh com um caminho .obj em sprites/ (vfx_json_mat.c); 0 = ok. */
int parse_mesh(const Where *w, const cJSON *mesh, VfxParticles3d *p);
/* "camera", "floor" e "motion" da raiz; ausentes = padrão. 0 = ok. */
int parse_camera(const Where *w, VfxCamera *c);
int parse_floor(const Where *w, VfxEffect *e);
int parse_motion_root(const Where *w, VfxEffect *e);
int parse_glow_root(const Where *w, VfxEffect *e);
/* "color_space" da raiz (vfx_json_space.c): ausente ou "srgb" = srgb; "linear" liga e->linear e w->c->linear. 0 = ok. */
int parse_color_space(const Where *w, VfxEffect *e);
/* Num efeito linear, camada 2D (flipbook, flash, particles, trail, shader) é erro na linha da camada; 0 = ok. */
int linear_rejects_layer(const Where *w, const char *type);

/* Curvas, gradientes e faixas de vfx_json_curve.c, reaproveitados pelas camadas 3D. key nomeia o campo no erro. */
#define VFX_MAX_STOPS 16
int hex_color(const char *s, VfxColor *out);
int parse_param(const Where *w, const char *key, double lo, VfxParam *p);
int parse_curve(const Where *w, const char *key, const cJSON *arr, VfxParam *p);
int gradient_from(const Where *w, const char *key, const cJSON *arr, VfxGradient *g);
int parse_gradient(const Where *w, VfxGradient *g);

#endif
