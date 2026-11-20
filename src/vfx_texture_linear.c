#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vfx_tex3d.h"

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

static uint16_t half_of(float x)
{
    uint32_t u;
    if (x <= 0.0f) return 0;
    memcpy(&u, &x, sizeof u);
    return (uint16_t)((u - 0x38000000u + 0x1000u) >> 13);
}

static void to_linear_half(const unsigned char *src, int texels, uint16_t *dst)
{
    uint16_t lut[256];
    for (int b = 0; b < 256; b++) {
        float x = b / 255.0f;
        lut[b] = half_of(x < 0.04045f ? x / 12.92f : powf((x + 0.055f) / 1.055f, 2.4f));
    }
    for (int i = 0; i < texels * 4; i++) dst[i] = i % 4 == 3 ? half_of(src[i] / 255.0f) : lut[src[i]];
}

static Texture2D upload_mips(const unsigned char *bytes, int w, int h)
{
    int texels, n = mip_chain(w, h, &texels);
    uint16_t *half = malloc((size_t)texels * 8);
    if (!half) return (Texture2D){0};
    Image mips = {half, w, h, n, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16};
    to_linear_half(bytes, texels, half);
    Texture2D tex = LoadTextureFromImage(mips);
    free(half);
    return tex;
}

static Image decode_atlas(char *line)
{
    size_t n = strcspn(line, "\r\n");
    int bytes;
    line[n] = '\0';
    if (n == 0 || n % 4 != 0 || line[0] == '=') return (Image){0};
    unsigned char *png = DecodeDataBase64(line, &bytes);
    Image atlas = png && bytes > 0 ? LoadImageFromMemory(".png", png, bytes) : (Image){0};
    MemFree(png);
    return atlas;
}

static Texture2D read_mips(char *text)
{
    int w, h, end = 0, texels;
    if (sscanf(text, "%3d %3d%n", &w, &h, &end) != 2 || w < 1 || w > 512 || h < 1 || h > 512)
        return (Texture2D){0};
    if (text[end] == '\r') end++;
    if (text[end] != '\n') return (Texture2D){0};
    mip_chain(w, h, &texels);
    Image atlas = decode_atlas(text + end + 1);
    Texture2D tex = {0};
    if (atlas.data && atlas.width == w && atlas.height == (texels + w - 1) / w) {
        ImageFormat(&atlas, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        tex = upload_mips(atlas.data, w, h);
    }
    UnloadImage(atlas);
    return tex;
}

static Texture2D imported_mips(const char *png_path)
{
    char path[160];
    if (!png_path || !png_path[0]) return (Texture2D){0};
    int n = snprintf(path, sizeof path, "%s.mips", png_path);
    if (n < 0 || (size_t)n >= sizeof path || !FileExists(path)) return (Texture2D){0};
    char *text = LoadFileText(path);
    if (!text) return (Texture2D){0};
    Texture2D tex = read_mips(text);
    UnloadFileText(text);
    return tex;
}

Texture2D vfx_texture_linear(const Image *img, const char *png_path)
{
    Texture2D tex = imported_mips(png_path);
    if (tex.id) return tex;
    int texels, w = img->width, h = img->height;
    mip_chain(w, h, &texels);
    unsigned char *bytes = malloc((size_t)texels * 4);
    if (!bytes) return (Texture2D){0};
    memcpy(bytes, img->data, (size_t)w * h * 4);
    mip_fill(bytes, w, h);
    tex = upload_mips(bytes, w, h);
    free(bytes);
    return tex;
}
