#include <stdio.h>
#include <string.h>
#include "vfx_tex3d.h"

#define TEX3D_MAX 32 /* texturas 3D em cache até vfx_3d_free_textures (quads, uniforms de textura e rastros) */
#define TEX3D_MAX_SIDE 512 /* lado maior das texturas 3D, em px */
#define TEX3D_PATH 128

/* Modo de carga: partícula (clamp), rastro (repete, para a rolagem), use_red_as_alpha e variantes lineares. */
enum { TEX_PLAIN, TEX_TRAIL, TEX_TRAIL_RED, TEX_LINEAR, TEX_TRAIL_LINEAR, TEX_TRAIL_RED_LINEAR };

/* Cache de texturas 3D por chave: o nome, e nas variantes (rastro e linear), o nome com o modo. */
static struct { char name[VFX_NAME_LEN + 2]; Texture2D tex; } tex3d[TEX3D_MAX];
static int tex3d_count;
static Texture2D white;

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

/* use_red_as_alpha em sRGB: RGB branco e alfa = vermelho. */
static void red_as_alpha(Image *img)
{
    Color *px = img->data;
    for (int i = 0; i < img->width * img->height; i++) px[i] = (Color){255, 255, 255, px[i].r};
}
/* Carrega sprites/<name> reduzido. Arquivo ausente = id 0. Rastro: repete (a rolagem sai de 0..1). */
static Texture2D load_3d(const char *name, int mode)
{
    char file[TEX3D_PATH];
    Image img;
    int w, h, linear = mode >= TEX_LINEAR;
    int trail = mode != TEX_PLAIN && mode != TEX_LINEAR;
    int red = mode == TEX_TRAIL_RED || mode == TEX_TRAIL_RED_LINEAR;
    snprintf(file, sizeof file, "sprites/%s", name);
    img = LoadImage(file);
    if (!img.data) return (Texture2D){0};
    fit_side(img.width, img.height, &w, &h);
    if (w != img.width || h != img.height) ImageResize(&img, w, h);
    if (red || linear) ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    if (red && !linear) red_as_alpha(&img);
    /* Em linear com red, usar o PNG como fonte do vermelho para o shader (R-H3-02). */
    Texture2D tex = linear ? vfx_texture_linear(&img, red ? "" : file) : LoadTextureFromImage(img);
    if (linear && !trail) {
        SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR); /* a cadeia de mipmaps já foi enviada */
    } else if (mode == TEX_PLAIN) {
        GenTextureMipmaps(&tex); /* partícula: o Godot gera mipmaps (Beam01.png.import) e filtra em trilinear */
        SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
    } else {
        tex.mipmaps = 1;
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

Texture2D vfx_3d_texture_linear(const char *name) { return variant(name, TEX_LINEAR); }

Texture2D vfx_3d_trail_texture(const char *name, int red_alpha, int linear)
{
    if (linear) return variant(name, red_alpha ? TEX_TRAIL_RED_LINEAR : TEX_TRAIL_LINEAR);
    return variant(name, red_alpha ? TEX_TRAIL_RED : TEX_TRAIL);
}

Texture2D vfx_3d_white(void)
{
    if (white.id == 0) {
        Image img = GenImageColor(1, 1, WHITE);
        white = LoadTextureFromImage(img);
        UnloadImage(img);
    }
    return white;
}

void vfx_3d_free_textures(void)
{
    for (int i = 0; i < tex3d_count; i++)
        if (tex3d[i].tex.id) UnloadTexture(tex3d[i].tex);
    tex3d_count = 0;
    if (white.id) UnloadTexture(white);
    white = (Texture2D){0};
}
