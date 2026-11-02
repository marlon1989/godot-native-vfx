/* Efeito ativo, frame atual e desenho das camadas. Mesma lógica na web e no desktop. */
#include <stdio.h>
#include <string.h>
#include "vfx.h"

#define VFX_FPS 60

static VfxEffect effect, pending;
static int has_effect, frame, playing, looping;
static char last_error[VFX_ERR_LEN];

/* shortcut: cache de folhas por nome, até VFX_MAX_LAYERS; falha de carga também fica
 * em cache até o próximo vfx_load_json. */
static struct { char name[VFX_NAME_LEN]; Texture2D tex; } sheets[VFX_MAX_LAYERS];
static int sheet_count;

static void free_sheets(void)
{
    for (int i = 0; i < sheet_count; i++)
        if (sheets[i].tex.id) UnloadTexture(sheets[i].tex);
    sheet_count = 0;
}

static Texture2D sheet_texture(const char *name)
{
    char file[128];
    for (int i = 0; i < sheet_count; i++)
        if (strcmp(sheets[i].name, name) == 0) return sheets[i].tex;
    snprintf(file, sizeof file, "sprites/%s.png", name);
    strcpy(sheets[sheet_count].name, name);
    sheets[sheet_count].tex = LoadTexture(file);
    return sheets[sheet_count++].tex;
}

int vfx_load_json(const char *json)
{
    if (vfx_parse(json, &pending, last_error, sizeof last_error)) return 1;
    last_error[0] = '\0';
    free_sheets();
    effect = pending;
    has_effect = 1;
    if (frame >= effect.duration) frame = 0;
    return 0;
}

const char *vfx_last_error(void) { return last_error; }

void vfx_play(int loop)
{
    playing = 1;
    looping = loop;
    frame = 0;
}

void vfx_seek(int f)
{
    int last = has_effect ? effect.duration : 0;
    frame = f < 0 ? 0 : (f > last ? last : f);
}

int vfx_frame(void) { return frame; }

void vfx_tick(void)
{
    if (!playing) return;
    frame++;
    if (frame < effect.duration) return;
    if (looping) {
        frame = 0;
        return;
    }
    frame = effect.duration;
    playing = 0;
}

static void draw_flipbook(const VfxFlipbook *f, int elapsed, Vector2 center)
{
    Texture2D sheet = sheet_texture(f->sheet);
    int q = (int)(elapsed * f->fps / VFX_FPS); /* a camada toca uma vez */
    if (sheet.id == 0 || q >= f->frames) return;
    float fw = (float)(sheet.width / f->frames), fh = (float)sheet.height;
    Rectangle src = {q * fw, 0, fw, fh};
    Rectangle dst = {center.x, center.y, fw * f->scale, fh * f->scale};
    BeginBlendMode(f->blend == VFX_BLEND_ADD ? BLEND_ADDITIVE : BLEND_ALPHA);
    DrawTexturePro(sheet, src, dst, (Vector2){dst.width / 2, dst.height / 2}, f->rotation, WHITE);
    EndBlendMode();
}

/* Redesenha o alvo somado ao que já está na tela; a intensidade cai linear até 0. */
static void draw_flash(const VfxFlash *f, int elapsed, Texture2D target, Vector2 center)
{
    if (elapsed >= f->frames) return;
    float alpha = f->color.a * f->intensity * (1.0f - (float)elapsed / f->frames);
    if (alpha > 255.0f) alpha = 255.0f;
    Color tint = {f->color.r, f->color.g, f->color.b, (unsigned char)(alpha + 0.5f)};
    BeginBlendMode(BLEND_ADDITIVE);
    DrawTexture(target, (int)center.x - target.width / 2, (int)center.y - target.height / 2, tint);
    EndBlendMode();
}

void vfx_draw(Texture2D target, int width, int height)
{
    Vector2 center = {width / 2.0f, height / 2.0f};
    for (int i = 0; has_effect && i < effect.layer_count; i++) {
        const VfxLayer *l = &effect.layers[i];
        int elapsed = frame - l->start;
        if (elapsed < 0) continue;
        if (l->type == VFX_LAYER_FLIPBOOK) draw_flipbook(&l->as.flipbook, elapsed, center);
        if (l->type == VFX_LAYER_FLASH) draw_flash(&l->as.flash, elapsed, target, center);
    }
}
