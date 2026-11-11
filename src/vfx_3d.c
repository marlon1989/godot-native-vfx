/* Desenho 3D (Fase 6C/6D): uma quad ou malha por partícula viva, com a câmera do efeito, na ordem da lista alfa do Godot.
 * Sem billboard, a quad fica no plano da base do transform; com billboard, gira para a câmera. Sem escrita de
 * profundidade. Shader, samplers e culling ficam em vfx_material3d.c. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vfx_3d.h"
#include "vfx_layer.h"
#include "vfx_material3d.h"
#include "rlgl.h" /* depois do raylib.h, que define Matrix; rlgl.h só reaproveita o tipo */

#define TEX3D_MAX 32 /* texturas 3D em cache até vfx_3d_free_textures (quads, uniforms de textura e rastros) */
#define TEX3D_MAX_SIDE 512 /* lado maior das texturas 3D, em px */
#define TEX3D_PATH 128
#define DEG (3.14159265f / 180.0f)

/* Modo de carga: partícula (clamp), rastro (repete, para a rolagem), rastro com use_red_as_alpha e partícula em linear
 * (material padrão em color_space linear). */
enum { TEX_PLAIN, TEX_TRAIL, TEX_TRAIL_RED, TEX_LINEAR };

/* Cache de texturas 3D por chave: o nome, e nas variantes (rastro e linear), o nome com o modo. */
static struct { char name[VFX_NAME_LEN + 2]; Texture2D tex; } tex3d[TEX3D_MAX];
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

/* use_red_as_alpha do GPUTrail: rgb branco e alfa = vermelho. */
static void red_as_alpha(Image *img)
{
    Color *px = img->data;
    for (int i = 0; i < img->width * img->height; i++) px[i] = (Color){255, 255, 255, px[i].r};
}

/* Próximo nível do mipmap de um RGBA8: média simples 2x2 dos bytes dos 4 canais, arredondada, como o Godot (sem ponderar
 * pelo alfa). Lado ímpar descarta a última coluna (ou linha); lado 1 repete o texel. */
static void mip_down(const unsigned char *s, int w, int h, unsigned char *d)
{
    int nw = w > 1 ? w / 2 : 1, nh = h > 1 ? h / 2 : 1;
    for (int i = 0; i < nw * nh * 4; i++) {
        int c = i % 4, x = 2 * ((i / 4) % nw), y = 2 * ((i / 4) / nw);
        int x1 = x + 1 < w ? x + 1 : x, y1 = y + 1 < h ? y + 1 : y;
        int sum = s[(y * w + x) * 4 + c] + s[(y * w + x1) * 4 + c] + s[(y1 * w + x) * 4 + c] + s[(y1 * w + x1) * 4 + c];
        d[i] = (unsigned char)((sum + 2) / 4);
    }
}

/* Níveis de um mipmap completo (até 1x1, o corte do rlLoadTexture) e o total de texels, um nível depois do outro. */
static int mip_chain(int w, int h, int *texels)
{
    int n = 1;
    *texels = w * h;
    while (w > 1 || h > 1) {
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
        *texels += w * h;
        n++;
    }
    return n;
}

/* Preenche os níveis 1.. do mipmap em out, que já traz o nível 0 (bytes em gama). */
static void mip_fill(unsigned char *out, int w, int h)
{
    unsigned char *cur = out;
    while (w > 1 || h > 1) {
        unsigned char *next = cur + (size_t)w * h * 4;
        mip_down(cur, w, h, next);
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
        cur = next;
    }
}

/* Float em [0, 1] para meio float (binário16), arredondado. Só normais: o menor valor positivo daqui é s2l(1/255) = 3e-4. */
static uint16_t half_of(float x)
{
    uint32_t u;
    if (x <= 0.0f) return 0;
    memcpy(&u, &x, sizeof u);
    return (uint16_t)((u - 0x38000000u + 0x1000u) >> 13);
}

/* Texels RGBA8 em gama para meio float: rgb em linear (s2l, C-H1-01), alfa = byte / 255 sem conversão. */
static void to_linear_half(const unsigned char *src, int texels, uint16_t *dst)
{
    uint16_t lut[256];
    for (int b = 0; b < 256; b++) {
        float x = b / 255.0f;
        lut[b] = half_of(x < 0.04045f ? x / 12.92f : powf((x + 0.055f) / 1.055f, 2.4f));
    }
    for (int i = 0; i < texels * 4; i++) dst[i] = i % 4 == 3 ? half_of(src[i] / 255.0f) : lut[src[i]];
}

/* Textura de partícula em linear, como a sRGB do Godot: a GPU filtra já em linear. Os mipmaps saem na CPU por média
 * simples dos bytes em gama (mip_down) e só depois cada nível vai a linear. Meio float (RGBA16F): filtrável no núcleo do
 * WebGL2, ao contrário do RGBA32F (OES_texture_float_linear). Não usa glGenerateMipmap. A imagem é RGBA8. */
static Texture2D load_linear(const Image *img)
{
    int texels, n = mip_chain(img->width, img->height, &texels);
    unsigned char *bytes = malloc((size_t)texels * 4);
    uint16_t *half = malloc((size_t)texels * 8);
    Texture2D tex = {0};
    if (bytes && half) {
        Image mips = {half, img->width, img->height, n, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16};
        memcpy(bytes, img->data, (size_t)img->width * img->height * 4);
        mip_fill(bytes, img->width, img->height);
        to_linear_half(bytes, texels, half);
        tex = LoadTextureFromImage(mips);
    }
    free(bytes);
    free(half);
    return tex;
}

/* Carrega sprites/<name> reduzido. Arquivo ausente = id 0. Rastro: repete (a rolagem sai de 0..1). */
static Texture2D load_3d(const char *name, int mode)
{
    char file[TEX3D_PATH];
    Image img;
    int w, h;
    snprintf(file, sizeof file, "sprites/%s", name);
    img = LoadImage(file);
    if (!img.data) return (Texture2D){0};
    fit_side(img.width, img.height, &w, &h);
    if (w != img.width || h != img.height) ImageResize(&img, w, h);
    if (mode == TEX_TRAIL_RED || mode == TEX_LINEAR) ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    if (mode == TEX_TRAIL_RED) red_as_alpha(&img);
    Texture2D tex = mode == TEX_LINEAR ? load_linear(&img) : LoadTextureFromImage(img);
    if (mode == TEX_LINEAR) {
        SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR); /* a cadeia de mipmaps já foi enviada */
    } else if (mode == TEX_PLAIN) {
        GenTextureMipmaps(&tex); /* partícula: o Godot gera mipmaps (Beam01.png.import) e filtra em trilinear */
        SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
    } else {
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR); /* rastro: sem mipmap, repete (a rolagem sai de 0..1) */
        SetTextureWrap(tex, TEXTURE_WRAP_REPEAT);
    }
    UnloadImage(img);
    return tex;
}

/* Textura do cache pela chave; ausente, carrega sprites/<name> no modo dado. */
static Texture2D cached(const char *key, const char *name, int mode)
{
    for (int i = 0; i < tex3d_count; i++)
        if (strcmp(tex3d[i].name, key) == 0) return tex3d[i].tex;
    if (tex3d_count == TEX3D_MAX) return (Texture2D){0};
    strcpy(tex3d[tex3d_count].name, key);
    tex3d[tex3d_count].tex = load_3d(name, mode);
    return tex3d[tex3d_count++].tex;
}

Texture2D vfx_3d_texture(const char *name) { return cached(name, name, TEX_PLAIN); }

/* Variante do rastro ou linear: o cache a guarda sob "nome#modo", à parte da textura de uniform (nome puro). */
static Texture2D variant(const char *name, int mode)
{
    char key[VFX_NAME_LEN + 2];
    snprintf(key, sizeof key, "%s#%d", name, mode);
    return cached(key, name, mode);
}

Texture2D vfx_3d_trail_texture(const char *name, int red_alpha)
{
    return variant(name, red_alpha ? TEX_TRAIL_RED : TEX_TRAIL);
}

void vfx_3d_free_textures(void)
{
    for (int i = 0; i < tex3d_count; i++)
        if (tex3d[i].tex.id) UnloadTexture(tex3d[i].tex);
    tex3d_count = 0;
}

/* Textura e retângulo de uma camada: a textura inteira; sem textura, o branco 1x1 (UV de 0 a 1 no quad, como o Godot). */
typedef struct { Texture2D tex; Rectangle src; } Sprite3d;

/* Textura da camada. O material padrão em linear (sem shader do usuário) filtra a textura já em linear (TEX_LINEAR) e o
 * shader não converte; srgb e shader do usuário seguem com a RGBA8 em gama de vfx_3d_texture. */
static Texture2D layer_texture(const VfxParticles3d *c)
{
    if (c->texture[0] == '\0') return vfx_mat3d_white();
    if (vfx_mat3d_linear() && c->shader.shader[0] == '\0') return variant(c->texture, TEX_LINEAR);
    return vfx_3d_texture(c->texture);
}

static Sprite3d sprite_of(const VfxParticles3d *c)
{
    Sprite3d s;
    s.tex = layer_texture(c);
    s.src = (Rectangle){0, 0, (float)s.tex.width, (float)s.tex.height};
    return s;
}

/* Cor limitada a 0..1 ao desenhar (8 bits por canal, como o vértice do raylib). */
static unsigned char byte_of(float x)
{
    float v = x < 0 ? 0 : (x > 1 ? 1 : x);
    return (unsigned char)(v * 255.0f + 0.5f);
}

/* Cor do vértice: o rgb vai dividido por VFX_HDR_SCALE (o shader multiplica de volta, em HDR); o alfa não se divide. */
static Color tint_of(const float *rgba)
{
    return (Color){byte_of(rgba[0] / VFX_HDR_SCALE), byte_of(rgba[1] / VFX_HDR_SCALE), byte_of(rgba[2] / VFX_HDR_SCALE),
                   byte_of(rgba[3])};
}

/* Cor do vértice (C-H3-03): em srgb, como tint_of. Em linear, só a rampa (rgba / color, 0 se color <= 0): a cor-base vai no
 * uniform u_hdr. O alfa não se divide. */
static Color vertex_of(const VfxParticles3d *c, const float *rgba)
{
    float r[3];
    if (!vfx_mat3d_linear()) return tint_of(rgba);
    for (int i = 0; i < 3; i++) r[i] = c->color[i] > 0 ? rgba[i] / c->color[i] : 0;
    return (Color){byte_of(r[0]), byte_of(r[1]), byte_of(r[2]), byte_of(rgba[3])};
}

/* Comprimento da coluna `col` da base (0 = x, 1 = y): a escala da base no eixo, que multiplica o tamanho da quad
 * (como o Godot: a base escalada escala a partícula). */
static float axis_len(const float *m, int col)
{
    return sqrtf(m[col] * m[col] + m[col + 3] * m[col + 3] + m[col + 6] * m[col + 6]);
}

/* Billboard de frente para a câmera, nos eixos x e y dela (como o BILLBOARD_PARTICLES do Godot; com o y do mundo a quad
 * inclinava e encolhia quando a câmera olha de cima); align_y põe o eixo y da quad na direção da velocidade. */
static void draw_facing(const VfxParticles3d *c, const VfxP3d *q, Camera3D cam, Sprite3d s)
{
    Matrix view = GetCameraMatrix(cam);
    Vector3 pos = {q->pos[0], q->pos[1], q->pos[2]}, up = {view.m1, view.m5, view.m9};
    Vector2 size = {c->size[0] * q->size[0] * axis_len(c->transform, 0),
                    c->size[1] * q->size[1] * axis_len(c->transform, 1)};
    Vector2 origin = {size.x / 2, size.y / 2};
    float n = sqrtf(q->vel[0] * q->vel[0] + q->vel[1] * q->vel[1] + q->vel[2] * q->vel[2]);
    if (c->align_y && n > 0) up = (Vector3){q->vel[0] / n, q->vel[1] / n, q->vel[2] / n};
    DrawBillboardPro(cam, s.tex, s.src, pos, up, size, origin, q->angle, vertex_of(c, q->rgba));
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
 * velocidade; z = cross(x_base, y) e x = cross(y, z); se x e y forem colineares, x = cross(y, z_base). */
static void flat_axes(const VfxParticles3d *c, const VfxP3d *q, float *ex, float *ey)
{
    const float *m = c->transform;
    float x[3] = {m[0], m[3], m[6]}, y[3] = {m[1], m[4], m[7]}, z[3] = {m[2], m[5], m[8]}, cz[3];
    float v[3] = {q->vel[0], q->vel[1], q->vel[2]};
    unit3(x);
    if (c->align_y) {
        if (v[0] * v[0] + v[1] * v[1] + v[2] * v[2] > 0) memcpy(y, v, sizeof y);
        unit3(y);
        cross3(x, y, cz);
        if (cz[0] * cz[0] + cz[1] * cz[1] + cz[2] * cz[2] > 1e-6f)
            cross3(y, cz, x);
        else
            cross3(y, z, x);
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
    Color t = vertex_of(c, q->rgba);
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

/* Vetores de câmera para o billboard de malha: x à direita, y para cima, z para a câmera; `angle` gira x e y. */
static void camera_axes(Camera3D cam, float angle, float cols[3][3])
{
    float f[3] = {cam.target.x - cam.position.x, cam.target.y - cam.position.y, cam.target.z - cam.position.z};
    float up[3] = {0, 1, 0}, r[3], u[3], a = angle * DEG, ca = cosf(a), sa = sinf(a);
    unit3(f);
    cross3(f, up, r);
    unit3(r);
    cross3(r, f, u);
    for (int i = 0; i < 3; i++) {
        cols[0][i] = ca * r[i] + sa * u[i];
        cols[1][i] = -sa * r[i] + ca * u[i];
        cols[2][i] = -f[i];
    }
}

/* Matriz do modelo de uma partícula: colunas x, y e z (× a escala da partícula em cada eixo) e a posição.
 * Sem billboard, as colunas são as do transform (já com a escala dele). Com billboard, são as da câmera, com o
 * comprimento de cada coluna do transform como escala. */
static Matrix mesh_matrix(const VfxParticles3d *c, const VfxP3d *q, Camera3D cam)
{
    float cols[3][3];
    const float *m = c->transform;
    Matrix mt = {0};
    if (c->billboard == VFX_BB_NONE) {
        for (int k = 0; k < 3; k++)
            for (int i = 0; i < 3; i++) cols[k][i] = m[3 * i + k] * q->size[k];
    } else {
        camera_axes(cam, q->angle, cols);
        for (int k = 0; k < 3; k++)
            for (int i = 0; i < 3; i++) cols[k][i] *= axis_len(m, k) * q->size[k];
    }
    mt.m0 = cols[0][0]; mt.m1 = cols[0][1]; mt.m2 = cols[0][2];
    mt.m4 = cols[1][0]; mt.m5 = cols[1][1]; mt.m6 = cols[1][2];
    mt.m8 = cols[2][0]; mt.m9 = cols[2][1]; mt.m10 = cols[2][2];
    mt.m12 = q->pos[0]; mt.m13 = q->pos[1]; mt.m14 = q->pos[2]; mt.m15 = 1;
    return mt;
}

/* Uma malha por partícula viva, com o material da camada e a cor da partícula (colDiffuse). */
static void draw_meshes(const VfxParticles3d *c, const VfxSim3d *s, Camera3D cam, Material *mat)
{
    const Model *m = vfx_mat3d_model(c->mesh);
    if (!m) return;
    for (int i = 0; i < s->count; i++) {
        Matrix mt = mesh_matrix(c, &s->p[i], cam);
        mat->maps[MATERIAL_MAP_DIFFUSE].color = vertex_of(c, s->p[i].rgba);
        for (int k = 0; k < m->meshCount; k++) DrawMesh(m->meshes[k], *mat, mt);
    }
}

/* Contexto do desenho de uma camada: a câmera, o índice da camada e o quadro do efeito, que é o u_time do material:
 * o TIME do Godot é global, não conta do start da camada. */
typedef struct { Camera3D cam; int layer, frame; } DrawCtx;

/* Partículas vivas de uma camada, com o blend e o material da camada. Textura que não carregou: não desenha (como o
 * flipbook). */
static void draw_layer(const VfxParticles3d *c, const VfxSim3d *s, const DrawCtx *ctx)
{
    Sprite3d sp = sprite_of(c);
    Material mat;
    if (sp.tex.id == 0 || !vfx_mat3d_begin(c, ctx->layer, ctx->frame, &mat)) return;
    mat.maps[MATERIAL_MAP_DIFFUSE].texture = sp.tex;
    BeginBlendMode(c->blend == VFX_BLEND_ADD ? BLEND_ADDITIVE : BLEND_ALPHA);
    if (c->mesh[0]) {
        draw_meshes(c, s, ctx->cam, &mat);
    } else {
        for (int i = 0; i < s->count; i++) draw_particle(c, &s->p[i], ctx->cam, sp);
    }
    EndBlendMode();
    vfx_mat3d_end();
}

/* Chave de desenho de uma camada, como a lista alfa do Godot: priority e a distância (ao quadrado) da câmera à origem
 * do nó no quadro. */
typedef struct { int layer, prio; float dist2; } DrawKey;

static DrawKey key_of(const VfxEffect *e, int i, int frame)
{
    const VfxLayer *l = &e->layers[i];
    float o[3], d2 = 0;
    vfx_p3d_origin(l->as.particles3d.transform, vfx_layer_velocity(e, l), frame, o);
    for (int k = 0; k < 3; k++) d2 += (o[k] - e->camera.position[k]) * (o[k] - e->camera.position[k]);
    return (DrawKey){i, l->as.particles3d.priority, d2};
}

/* 1 = a desenha antes de b: priority menor; na mesma priority, a mais longe da câmera; no empate, a que vem depois no
 * JSON (o Godot percorre as instâncias na ordem inversa da criação dos nós). */
static int before(DrawKey a, DrawKey b)
{
    if (a.prio != b.prio) return a.prio < b.prio;
    if (a.dist2 != b.dist2) return a.dist2 > b.dist2;
    return a.layer > b.layer;
}

/* Índices das camadas particles3d na ordem de desenho (ver before). Devolve quantas são. */
static int order_of(const VfxEffect *e, int frame, int *ord)
{
    DrawKey k[VFX_MAX_LAYERS];
    int n = 0;
    for (int i = 0; i < e->layer_count; i++) {
        int j;
        if (e->layers[i].type != VFX_LAYER_PARTICLES3D) continue;
        k[n] = key_of(e, i, frame);
        for (j = n++; j > 0 && before(k[j], k[j - 1]); j--) {
            DrawKey t = k[j - 1];
            k[j - 1] = k[j];
            k[j] = t;
        }
    }
    for (int i = 0; i < n; i++) ord[i] = k[i].layer;
    return n;
}

static Camera3D camera_of(const VfxCamera *c)
{
    Vector3 pos = {c->position[0], c->position[1], c->position[2]};
    Vector3 tgt = {c->target[0], c->target[1], c->target[2]};
    return (Camera3D){pos, tgt, {0, 1, 0}, c->fov, CAMERA_PERSPECTIVE};
}

static int has_trail(const VfxEffect *e)
{
    for (int i = 0; i < e->layer_count; i++)
        if (e->layers[i].type == VFX_LAYER_TRAIL3D) return 1;
    return 0;
}

/* Rastros (Fase 6E), depois das partículas e na mesma câmera; cada um conta desde o próprio start. */
static void draw_trails(const VfxEffect *e, const VfxTrailSim3d *trails, Camera3D cam, int frame)
{
    for (int i = 0; i < e->layer_count; i++) {
        if (e->layers[i].type != VFX_LAYER_TRAIL3D || !vfx_layer_live(&e->layers[i], frame)) continue;
        /* shortcut: trail3d fora do H3 (dupla conversão não aplicada); corrigir junto ao gate do Projectile. */
        vfx_trail3d_draw(&e->layers[i].as.trail3d, &trails[i], cam, frame - e->layers[i].start);
    }
}

/* Camadas particles3d, na ordem de order_of, e depois os rastros, com a câmera do efeito. Sem escrita de
 * profundidade: as partículas somam e não se tapam. `frame` é o quadro atual do efeito. */
void vfx_3d_draw(const VfxEffect *e, const VfxSim3d *sims, const VfxTrailSim3d *trails, int frame)
{
    int ord[VFX_MAX_LAYERS], n;
    DrawCtx ctx;
    if (!e) return;
    vfx_mat3d_set_linear(e->linear);
    n = order_of(e, frame, ord);
    if (n == 0 && !has_trail(e)) return;
    ctx.cam = camera_of(&e->camera);
    BeginMode3D(ctx.cam);
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    for (int k = 0; k < n; k++) {
        int i = ord[k];
        if (!vfx_layer_live(&e->layers[i], frame)) continue;
        /* O Godot nunca desenha a idade 0 de uma emissão atrasada (Lote A1): as partículas nascem, mas só
         * aparecem no start + 1. */
        if (e->layers[i].start > 0 && frame == e->layers[i].start) continue;
        ctx.layer = i;
        ctx.frame = frame;
        draw_layer(&e->layers[i].as.particles3d, &sims[i], &ctx);
    }
    draw_trails(e, trails, ctx.cam, frame);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
    EndMode3D();
}
