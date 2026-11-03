/* Interno do parser: vfx_json.c e vfx_json3d.c. Não é API da página nem dos testes. */
#ifndef VFX_JSON_INT_H
#define VFX_JSON_INT_H

#include "cJSON.h"
#include "vfx.h"

typedef struct { const char *text; char *err; int errsz; } Ctx;
/* Objeto em análise: a raiz (layer = -1) ou layers[layer]. */
typedef struct { Ctx *c; const cJSON *obj; int line; int layer; } Where;

/* Erro com linha; sempre 1. */
int fail(Ctx *c, int line, const char *fmt, ...);
/* "campo <key> ausente ou inválido" (key ganha o prefixo layers[i]. dentro de uma camada); sempre 1. */
int bad_field(const Where *w, const char *key);
/* Número em `key`; required = 0 e ausente devolve 0 e não mexe em *v. */
int get_num(const Where *w, const char *key, int required, double *v);

/* Camadas 3D (vfx_json3d.c): tipo "particles3d" ou "trail3d"; 0 = ok. */
int parse_3d_layer(const Where *w, const char *type, VfxLayer *l);
/* "camera" e "floor" da raiz; ausentes = padrão. 0 = ok. */
int parse_camera(const Where *w, VfxCamera *c);
int parse_floor(const Where *w, VfxEffect *e);

/* Curvas, gradientes e faixas de vfx_json.c, reaproveitados pelas camadas 3D. key nomeia o campo no erro. */
int parse_param(const Where *w, const char *key, double lo, VfxParam *p);
int parse_curve(const Where *w, const char *key, const cJSON *arr, VfxParam *p);
int gradient_from(const Where *w, const char *key, const cJSON *arr, VfxGradient *g);

#endif
