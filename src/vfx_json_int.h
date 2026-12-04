#ifndef VFX_JSON_INT_H
#define VFX_JSON_INT_H

#include "cJSON.h"
#include "vfx.h"

typedef struct { const char *text; char *err; int errsz; int linear; const cJSON *root; } Ctx;
typedef struct { Ctx *c; const cJSON *obj; int line; int layer; } Where;

int fail(Ctx *c, int line, const char *fmt, ...);
int bad_field(const Where *w, const char *key);
int root_line(const Ctx *c, const char *key);
int get_num(const Where *w, const char *key, int required, double *v);

int parse_uniform_value(const cJSON *it, int min_array, VfxUniform *u);
int read_nums(const cJSON *arr, int n, float *out);
int read_asset_path(const cJSON *item, const char *ext, char *out);
int bad_nested(const Where *w, const char *sub, const char *key);
enum { FAIXA_INTEIRA = 1, FAIXA_OBRIGATORIA = 2 };
typedef struct { double lo, hi; unsigned int flags; } Faixa;
typedef struct { const Where *w; const cJSON *o; const char *grupo; } Campo;
int erro_campo(const Campo *k, const char *key);
int num_in(const Campo *k, const char *key, Faixa r, float *v);
int int_in(const Campo *k, const char *key, Faixa r, int *v);
int vec_in(const Campo *k, const char *key, int n, float *out);
int bool_in(const Campo *k, const char *key, int *v);
int enum_in(const Campo *k, const char *key, const char *const *nomes, int *v);
int parse_transform(const Where *w, float *m);
int parse_life(const Where *w, int required, int *life);
int trail_ramp(const Campo *k, const cJSON *ramp, VfxTrail3d *t);
int parse_trail3d(const Where *w, VfxTrail3d *t);

int parse_end_follow(const Where *w, const char *type, double start, VfxLayer *l);
int parse_position_2d(const Where *w, float *x, float *y);
int parse_blend_2d(const Where *w, VfxBlend *blend);
int check_layer_timing(const Where *w, const VfxLayer *l);
int parse_3d_layer(const Where *w, const char *type, VfxLayer *l);
int parse_shader3d(const Where *w, VfxParticles3d *p);
int parse_texture(const Campo *k, char *out);
int parse_camera(const Where *w, VfxCamera *c);
int parse_floor(const Where *w, VfxEffect *e);
int parse_motion_root(const Where *w, VfxEffect *e);
int parse_glow_root(const Where *w, VfxEffect *e);
int parse_color_space(const Where *w, VfxEffect *e);
int linear_rejects_layer(const Where *w, const char *type);

#define VFX_MAX_STOPS 16
int hex_color(const char *s, VfxColor *out);
int parse_param(const Where *w, const char *key, double lo, VfxParam *p);
int parse_curve(const Where *w, const char *key, const cJSON *arr, VfxParam *p);
int gradient_from(const Where *w, const char *key, const cJSON *arr, VfxGradient *g);
int parse_gradient(const Where *w, VfxGradient *g);

#endif
