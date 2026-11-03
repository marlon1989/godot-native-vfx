/* Desenho 3D (Fase 6C): uma quad por partícula viva, com a câmera do efeito, em ordem de material.priority. Sem
 * billboard, a quad fica no plano da base do transform; com billboard, gira para a câmera. Sem escrita de profundidade. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx_3d.h"
#include "rlgl.h" /* depois do raylib.h, que define Matrix; rlgl.h só reaproveita o tipo */

#define TEX3D_MAX_SIDE 512 /* lado maior das texturas 3D, em px */
#define TEX3D_PATH 128
#define DEG (3.14159265f / 180.0f)

/* Cache de texturas 3D por nome, como as folhas 2D de vfx.c: no máximo uma por camada. */
static struct { char name[VFX_NAME_LEN]; Texture2D tex; } tex3d[VFX_MAX_LAYERS];
static int tex3d_count;

/* Lado maior em no máximo TEX3D_MAX_SIDE, com a proporção mantida. */
static void fit_side(int w, int h, int *ow, int *oh)
{
    int big = w > h ? w : h;
    *ow = w;
    *oh = h;
    if (big <= TEX3D_MAX_SIDE) return;
    *ow = w * TEX3D_MAX_SIDE / big;
    *oh = h * TEX3D_MAX_SIDE / big;
    if (*ow < 1) *ow = 1;
    if (*oh < 1) *oh = 1;
}

/* Carrega sprites/<name> reduzido. Arquivo ausente = id 0. */
static Texture2D load_3d(const char *name)
{
    char file[TEX3D_PATH];
    Image img;
    int w, h;
    snprintf(file, sizeof file, "sprites/%s", name);
    img = LoadImage(file);
    if (!img.data) return (Texture2D){0};
    fit_side(img.width, img.height, &w, &h);
    if (w != img.width || h != img.height) ImageResize(&img, w, h);
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}

Texture2D vfx_3d_texture(const char *name)
{
    for (int i = 0; i < tex3d_count; i++)
        if (strcmp(tex3d[i].name, name) == 0) return tex3d[i].tex;
    if (tex3d_count == VFX_MAX_LAYERS) return (Texture2D){0};
    strcpy(tex3d[tex3d_count].name, name);
    tex3d[tex3d_count].tex = load_3d(name);
    return tex3d[tex3d_count++].tex;
}

void vfx_3d_free_textures(void)
{
    for (int i = 0; i < tex3d_count; i++)
        if (tex3d[i].tex.id) UnloadTexture(tex3d[i].tex);
    tex3d_count = 0;
}

/* Textura e retângulo de uma camada: a textura inteira, ou o quadro branco do shapes (sem textura). */
typedef struct { Texture2D tex; Rectangle src; } Sprite3d;

static Sprite3d sprite_of(const VfxParticles3d *c)
{
    Sprite3d s;
    if (c->texture[0]) {
        s.tex = vfx_3d_texture(c->texture);
        s.src = (Rectangle){0, 0, (float)s.tex.width, (float)s.tex.height};
    } else {
        s.tex = GetShapesTexture();
        s.src = GetShapesTextureRectangle();
    }
    return s;
}

/* Cor HDR limitada a 0..1 só no desenho (o glow é da 6F). */
static unsigned char byte_of(float x)
{
    float v = x < 0 ? 0 : (x > 1 ? 1 : x);
    return (unsigned char)(v * 255.0f + 0.5f);
}

static Color tint_of(const float *rgba)
{
    return (Color){byte_of(rgba[0]), byte_of(rgba[1]), byte_of(rgba[2]), byte_of(rgba[3])};
}

/* Comprimento da coluna `col` da base (0 = x, 1 = y): a escala da base no eixo, que multiplica o tamanho da quad
 * (como o Godot: a base escalada escala a partícula). */
static float axis_len(const float *m, int col)
{
    return sqrtf(m[col] * m[col] + m[col + 3] * m[col + 3] + m[col + 6] * m[col + 6]);
}

/* Billboard de frente para a câmera; align_y põe o eixo y da quad na direção da velocidade. */
static void draw_facing(const VfxParticles3d *c, const VfxP3d *q, Camera3D cam, Sprite3d s)
{
    Vector3 pos = {q->pos[0], q->pos[1], q->pos[2]}, up = {0, 1, 0};
    Vector2 size = {c->size[0] * q->size[0] * axis_len(c->transform, 0),
                    c->size[1] * q->size[1] * axis_len(c->transform, 1)};
    Vector2 origin = {size.x / 2, size.y / 2};
    float n = sqrtf(q->vel[0] * q->vel[0] + q->vel[1] * q->vel[1] + q->vel[2] * q->vel[2]);
    if (c->align_y && n > 0) up = (Vector3){q->vel[0] / n, q->vel[1] / n, q->vel[2] / n};
    DrawBillboardPro(cam, s.tex, s.src, pos, up, size, origin, q->angle, tint_of(q->rgba));
}

/* Vetor unitário de v (em place); vetor nulo fica como está. */
static void unit3(float *v)
{
    float n = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (n > 0) for (int i = 0; i < 3; i++) v[i] /= n;
}

static void cross3(const float *a, const float *b, float *out)
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

/* Eixos unitários da quad sem billboard. Sem align_y: as colunas x e y da base. Com align_y (como o Godot): y segue a
 * velocidade (sem velocidade, o y da base) e x = cross(y, z da base); se x sair nulo, fica o x da base. */
static void flat_axes(const VfxParticles3d *c, const VfxP3d *q, float *ex, float *ey)
{
    const float *m = c->transform;
    float x[3] = {m[0], m[3], m[6]}, y[3] = {m[1], m[4], m[7]}, z[3] = {m[2], m[5], m[8]}, cx[3];
    float v[3] = {q->vel[0], q->vel[1], q->vel[2]};
    if (c->align_y) {
        if (v[0] * v[0] + v[1] * v[1] + v[2] * v[2] > 0) memcpy(y, v, sizeof y);
        unit3(y);
        cross3(y, z, cx);
        if (cx[0] * cx[0] + cx[1] * cx[1] + cx[2] * cx[2] > 0) memcpy(x, cx, sizeof x);
    }
    unit3(x);
    unit3(y);
    memcpy(ex, x, sizeof x);
    memcpy(ey, y, sizeof y);
}

/* Quad nos eixos x e y da quad (ver flat_axes), girada `angle` graus no próprio plano. */
static void draw_flat(const VfxParticles3d *c, const VfxP3d *q, Sprite3d s)
{
    static const float CANTOS[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    float ex[3], ey[3];
    float hw = c->size[0] * q->size[0] * axis_len(c->transform, 0) / 2;
    float hh = c->size[1] * q->size[1] * axis_len(c->transform, 1) / 2;
    float a = q->angle * DEG, ca = cosf(a), sa = sinf(a);
    float u0 = s.src.x / s.tex.width, u1 = (s.src.x + s.src.width) / s.tex.width;
    float v0 = s.src.y / s.tex.height, v1 = (s.src.y + s.src.height) / s.tex.height;
    float us[4] = {u0, u1, u1, u0}, vs[4] = {v1, v1, v0, v0};
    Color t = tint_of(q->rgba);
    flat_axes(c, q, ex, ey);
    rlSetTexture(s.tex.id);
    rlBegin(RL_QUADS);
    rlColor4ub(t.r, t.g, t.b, t.a);
    for (int i = 0; i < 4; i++) {
        float x = CANTOS[i][0] * hw, y = CANTOS[i][1] * hh;
        float rx = x * ca - y * sa, ry = x * sa + y * ca;
        rlTexCoord2f(us[i], vs[i]);
        rlVertex3f(q->pos[0] + ex[0] * rx + ey[0] * ry, q->pos[1] + ex[1] * rx + ey[1] * ry,
                   q->pos[2] + ex[2] * rx + ey[2] * ry);
    }
    rlEnd();
    rlSetTexture(0);
}

/* Uma partícula: quad no plano da base (billboard none) ou de frente para a câmera.
 * shortcut: fixed_y desenha como enabled (o eixo y não é travado para cima na câmera). */
static void draw_particle(const VfxParticles3d *c, const VfxP3d *q, Camera3D cam, Sprite3d s)
{
    if (c->billboard == VFX_BB_NONE) draw_flat(c, q, s);
    else draw_facing(c, q, cam, s);
}

/* Partículas vivas de uma camada, com o blend da camada. Textura que não carregou: não desenha (como o flipbook). */
static void draw_layer(const VfxParticles3d *c, const VfxSim3d *s, Camera3D cam)
{
    Sprite3d sp = sprite_of(c);
    if (sp.tex.id == 0) return;
    BeginBlendMode(c->blend == VFX_BLEND_ADD ? BLEND_ADDITIVE : BLEND_ALPHA);
    for (int i = 0; i < s->count; i++) draw_particle(c, &s->p[i], cam, sp);
    EndBlendMode();
}

static int prio(const VfxEffect *e, int i) { return e->layers[i].as.particles3d.priority; }

/* Índices das camadas particles3d em ordem de material.priority crescente; empate pela ordem das camadas
 * (inserção estável). Devolve quantas são. */
static int order_of(const VfxEffect *e, int *ord)
{
    int n = 0;
    for (int i = 0; i < e->layer_count; i++) {
        int j;
        if (e->layers[i].type != VFX_LAYER_PARTICLES3D) continue;
        j = n++;
        ord[j] = i;
        for (; j > 0 && prio(e, ord[j - 1]) > prio(e, ord[j]); j--) {
            int t = ord[j - 1];
            ord[j - 1] = ord[j];
            ord[j] = t;
        }
    }
    return n;
}

static Camera3D camera_of(const VfxCamera *c)
{
    Vector3 pos = {c->position[0], c->position[1], c->position[2]};
    Vector3 tgt = {c->target[0], c->target[1], c->target[2]};
    return (Camera3D){pos, tgt, {0, 1, 0}, c->fov, CAMERA_PERSPECTIVE};
}

/* Camadas particles3d, na ordem de prioridade, com a câmera do efeito. Sem escrita de profundidade: as partículas
 * somam e não se tapam. trail3d ainda não desenha (a 6E troca isso). */
void vfx_3d_draw(const VfxEffect *e, const VfxSim3d *sims)
{
    int ord[VFX_MAX_LAYERS], n;
    Camera3D cam;
    if (!e) return;
    n = order_of(e, ord);
    if (n == 0) return;
    cam = camera_of(&e->camera);
    BeginMode3D(cam);
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    rlDisableBackfaceCulling(); /* material do Godot é cull disabled: a face de trás também aparece */
    for (int k = 0; k < n; k++) draw_layer(&e->layers[ord[k]].as.particles3d, &sims[ord[k]], cam);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
    EndMode3D();
}
