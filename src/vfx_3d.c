/* Desenho 3D da Fase 6B: billboards das particles3d ativas, com a câmera do efeito. trail3d ainda não desenha. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx_3d.h"

#define TEX3D_MAX_SIDE 512 /* lado maior das texturas 3D, em px */
#define TEX3D_PATH 128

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

/* Comprimento da coluna `col` da base (0 = eixo x, 1 = eixo y): a escala do transform nesse eixo. */
static float axis_len(const float *m, int col)
{
    return sqrtf(m[col] * m[col] + m[col + 3] * m[col + 3] + m[col + 6] * m[col + 6]);
}

/* Billboard centrado na origem do transform: tamanho = draw.size × escala da base. Sem textura, quad branco. */
static void draw_billboard(const VfxParticles3d *p, Camera3D cam)
{
    const float *m = p->transform;
    int has_tex = p->texture[0] != '\0';
    Texture2D tex = has_tex ? vfx_3d_texture(p->texture) : GetShapesTexture();
    Rectangle src = has_tex ? (Rectangle){0, 0, (float)tex.width, (float)tex.height} : GetShapesTextureRectangle();
    Vector3 pos = {m[9], m[10], m[11]};
    Vector2 size = {p->size[0] * axis_len(m, 0), p->size[1] * axis_len(m, 1)};
    if (tex.id == 0) return; /* textura que não carregou: não desenha, como o flipbook */
    BeginBlendMode(p->blend == VFX_BLEND_ADD ? BLEND_ADDITIVE : BLEND_ALPHA);
    DrawBillboardRec(cam, tex, src, pos, size, WHITE);
    EndBlendMode();
}

/* particles3d ativa no quadro `frame` (start <= frame < start + life; life 0 = duração do efeito) desenha. */
static void draw_layer(const VfxLayer *l, int duration, int frame, Camera3D cam)
{
    int life;
    if (l->type != VFX_LAYER_PARTICLES3D) return;
    life = l->as.particles3d.life ? l->as.particles3d.life : duration;
    if (frame < l->start || frame >= l->start + life) return;
    draw_billboard(&l->as.particles3d, cam);
}

static int has_3d(const VfxEffect *e)
{
    for (int i = 0; i < e->layer_count; i++)
        if (e->layers[i].type == VFX_LAYER_PARTICLES3D || e->layers[i].type == VFX_LAYER_TRAIL3D) return 1;
    return 0;
}

static Camera3D camera_of(const VfxCamera *c)
{
    Vector3 pos = {c->position[0], c->position[1], c->position[2]};
    Vector3 tgt = {c->target[0], c->target[1], c->target[2]};
    return (Camera3D){pos, tgt, {0, 1, 0}, c->fov, CAMERA_PERSPECTIVE};
}

/* shortcut: placeholder até a 6C. Só billboards na origem do transform, sem simulação 3D, malha nem rastro
 * (trail3d não desenha; a 6E troca isso). */
void vfx_3d_draw(const VfxEffect *e, int frame)
{
    if (!e || !has_3d(e)) return;
    Camera3D cam = camera_of(&e->camera);
    BeginMode3D(cam);
    for (int i = 0; i < e->layer_count; i++) draw_layer(&e->layers[i], e->duration, frame, cam);
    EndMode3D();
}
