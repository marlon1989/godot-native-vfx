#include <math.h>
#include <stdio.h>
#include <string.h>
#include "stage.h"
#include "vfx_3d.h"
#include "vfx_camera.h"
#include "vfx_glow.h"
#include "vfx_layer.h"
#include "vfx_material3d.h"
#include "vfx_particles.h"
#include "vfx_particles3d.h"
#include "vfx_screen.h"
#include "vfx_shader.h"
#include "vfx_trail.h"
#include "vfx_trail3d.h"

#define STRIP_MAX_BYTES (64LL << 20)
#define PARTICLE_PX 8

static VfxEffect effect, pending;
static int has_effect, frame, playing, looping, paused;
static char last_error[VFX_ERR_LEN];
static VfxSim sims[VFX_MAX_LAYERS];
static VfxSim3d sims3d[VFX_MAX_LAYERS];
static VfxTrailSim3d trails3d[VFX_MAX_LAYERS];
static Texture2D last_target;
static int last_w, last_h;
static unsigned char *strip_png;
static long long sim_steps;

static struct { char name[VFX_NAME_LEN]; Texture2D tex; } sheets[VFX_MAX_LAYERS];
static int sheet_count;

static void free_sheets(void)
{
    for (int i = 0; i < sheet_count; i++)
        if (sheets[i].tex.id) UnloadTexture(sheets[i].tex);
    sheet_count = 0;
}

Texture2D vfx_sheet_texture(const char *name)
{
    char file[128];
    if (!name || !name[0]) return (Texture2D){0};
    size_t len = strlen(name);
    if (len >= VFX_NAME_LEN) {
        snprintf(last_error, sizeof last_error, "sheet: nome excede %d bytes", VFX_NAME_LEN - 1);
        return (Texture2D){0};
    }
    for (int i = 0; i < sheet_count; i++)
        if (strcmp(sheets[i].name, name) == 0) return sheets[i].tex;
    if (sheet_count >= VFX_MAX_LAYERS) {
        snprintf(last_error, sizeof last_error, "sheet: limite de %d folhas excedido", VFX_MAX_LAYERS);
        return (Texture2D){0};
    }
    snprintf(file, sizeof file, "sprites/%s.png", name);
    Texture2D tex = LoadTexture(file);
    if (tex.id == 0) return tex;
    memcpy(sheets[sheet_count].name, name, len + 1);
    sheets[sheet_count].tex = tex;
    return sheets[sheet_count++].tex;
}

static void reset_layer(int i)
{
    const VfxParticles3d *c = &effect.layers[i].as.particles3d;
    int fixa = effect.layers[i].type == VFX_LAYER_PARTICLES3D && c->has_seed;
    vfx_sim_reset(&sims[i], effect.seed, i);
    vfx_p3d_reset(&sims3d[i], fixa ? c->seed : effect.seed, fixa ? 0 : i);
    vfx_trail3d_reset(&trails3d[i]);
}

static void sim_step_all(int f)
{
    sim_steps++;
    for (int i = 0; i < effect.layer_count; i++) {
        const VfxLayer *l = &effect.layers[i];
        if (f < l->start) continue;
        if (!vfx_layer_live(l, f)) {
            reset_layer(i);
            continue;
        }
        if (l->type == VFX_LAYER_PARTICLES) vfx_sim_step(&sims[i], &l->as.particles, f - l->start);
        if (l->type == VFX_LAYER_PARTICLES3D) vfx_p3d_step(&sims3d[i], &effect, l, f);
        if (l->type == VFX_LAYER_TRAIL3D) vfx_trail3d_step(&trails3d[i], &effect, l, f);
    }
}

static void resim(void)
{
    if (!has_effect) return;
    for (int i = 0; i < effect.layer_count; i++) reset_layer(i);
    for (int f = 0; f <= frame; f++) sim_step_all(f);
}

#define VFX_LAYER_SIM(fn, sim_type, states, kind) \
const sim_type *fn(int layer) { \
    if (!has_effect || layer < 0 || layer >= effect.layer_count) return NULL; \
    return effect.layers[layer].type == kind ? &states[layer] : NULL; }
VFX_LAYER_SIM(vfx_layer_sim, VfxSim, sims, VFX_LAYER_PARTICLES)
VFX_LAYER_SIM(vfx_layer_sim3d, VfxSim3d, sims3d, VFX_LAYER_PARTICLES3D)
VFX_LAYER_SIM(vfx_layer_trail3d, VfxTrailSim3d, trails3d, VFX_LAYER_TRAIL3D)
#undef VFX_LAYER_SIM

static void free_effect_resources(void)
{
    free_sheets();
    vfx_3d_free_textures();
    vfx_mat3d_free();
}

void vfx_shutdown(void)
{
    vfx_view_camera_reset();
    free_effect_resources();
    vfx_screen_shutdown();
    vfx_glow_shutdown();
    vfx_shader_shutdown();
    stage_shutdown();
    MemFree(strip_png);
    strip_png = NULL;
    last_target = (Texture2D){0};
    last_w = last_h = 0;
    has_effect = frame = playing = looping = paused = 0;
    memset(&effect, 0, sizeof effect);
    sim_steps = 0;
    last_error[0] = '\0';
}

int vfx_load_json(const char *json)
{
    if (vfx_parse(json, &pending, last_error, sizeof last_error)) return 1;
    vfx_view_camera_reset();
    last_error[0] = '\0';
    vfx_shader_clear_errors();
    free_effect_resources();
    effect = pending;
    vfx_shader_set_active(&effect);
    vfx_shader_prepare(&effect);
    stage_set_linear(effect.linear);
    has_effect = 1;
    if (frame >= effect.duration) frame = 0;
    resim();
    return 0;
}

const char *vfx_last_error(void)
{
    const char *e = last_error[0] ? last_error : vfx_shader_error(has_effect ? &effect : NULL);
    if (e[0]) return e;
    e = vfx_screen_warning();
    return e[0] ? e : vfx_glow_warning();
}

int vfx_load_shader(const char *name, const char *source)
{
    if (name[0] == '_' && name[1] == '_') {
        snprintf(last_error, sizeof last_error, "shader \"%.60s\": o prefixo __ é reservado aos shaders internos", name);
        return 1;
    }
    if (vfx_shader_store(name, source, last_error, sizeof last_error)) return 1;
    vfx_shader_compile(name);
    if (has_effect) vfx_shader_prepare(&effect);
    return 0;
}

int vfx_shader_missing(const char *name) { return vfx_shader_source(name) == NULL; }

static VfxShader *shader_of(VfxLayer *l)
{
    if (l->type == VFX_LAYER_PARTICLES3D) return &l->as.particles3d.shader;
    if (l->type == VFX_LAYER_SHADER) return &l->as.shader;
    return l->type == VFX_LAYER_SCREEN ? &l->as.screen.post : NULL;
}

static VfxShader *layer_shader(int layer)
{
    if (!has_effect || layer < 0 || layer >= effect.layer_count) return NULL;
    return shader_of(&effect.layers[layer]);
}

const char *vfx_shader_uniforms_json(int layer)
{
    static char json[VFX_META_LEN];
    const VfxShader *s = layer_shader(layer);
    if (!s || vfx_shader_meta_for(s->shader, json, sizeof json)) return "[]";
    return json;
}

static const char *uniform_error(const VfxShader *s, const char *name, const float *v, int n)
{
    if (!s || !s->shader[0]) return "camada não é shader";
    if (!vfx_is_ident(name)) return "nome de uniform inválido";
    if (vfx_shader_lacks_uniform(s->shader, name)) return "uniform não existe no shader";
    if (n < 1 || n > 4) return "n deve estar em 1..4";
    for (int k = 0; k < n; k++)
        if (!(fabsf(v[k]) <= VFX_LIMIT)) return "valor fora de faixa";
    return NULL;
}

void vfx_set_uniform(int layer, const char *name, const float *v, int n)
{
    VfxShader *s = layer_shader(layer);
    const char *why = uniform_error(s, name, v, n);
    int i = 0;
    while (!why && i < s->uniform_count && strcmp(s->uniforms[i].name, name) != 0) i++;
    if (!why && effect.layers[layer].type == VFX_LAYER_PARTICLES3D &&
        (i == s->uniform_count || s->uniforms[i].count != n)) why = "parâmetro de material ausente ou incompatível";
    if (!why && i == VFX_MAX_UNIFORMS) why = "uniforms demais";
    if (why) {
        snprintf(last_error, sizeof last_error, "set_uniform(%d, \"%.60s\"): %s", layer, name, why);
        return;
    }
    if (i == s->uniform_count) s->uniform_count++;
    strcpy(s->uniforms[i].name, name);
    memcpy(s->uniforms[i].value, v, (size_t)n * sizeof(float));
    s->uniforms[i].count = n;
    last_error[0] = '\0';
}

void vfx_set_param(int layer, const char *path, float value)
{
    const char *why = "camada inexistente";
    if (has_effect && layer >= 0 && layer < effect.layer_count)
        why = vfx_param_apply(&effect.layers[layer], path, value);
    if (why) {
        snprintf(last_error, sizeof last_error, "set_param(%d, \"%.60s\"): %s", layer, path, why);
        return;
    }
    last_error[0] = '\0';
    resim();
}

void vfx_play(int loop)
{
    playing = 1;
    looping = loop;
    if (!paused) {
        frame = 0;
        resim();
    }
    paused = 0;
}

void vfx_pause(void)
{
    playing = 0;
    paused = 1;
}

void vfx_seek(int f)
{
    int last = has_effect ? effect.duration : 0;
    frame = f < 0 ? 0 : (f > last ? last : f);
    resim();
}

void vfx_reseed(unsigned int seed)
{
    if (!has_effect) return;
    last_error[0] = '\0';
    effect.seed = seed;
    for (int i = 0; i < effect.layer_count; i++) {
        VfxParticles3d *c = &effect.layers[i].as.particles3d;
        if (effect.layers[i].type == VFX_LAYER_PARTICLES3D && c->has_seed) c->seed = seed;
    }
    frame = 0;
    resim();
}

int vfx_frame(void) { return frame; }

void vfx_tick(void)
{
    if (!playing) return;
    frame++;
    if (frame >= effect.duration && looping) {
        frame = 0;
        resim();
        return;
    }
    if (frame >= effect.duration) {
        frame = effect.duration;
        playing = 0;
    }
    sim_step_all(frame);
}

static void draw_flipbook(const VfxFlipbook *f, int elapsed, Vector2 center)
{
    Texture2D sheet = vfx_sheet_texture(f->sheet);
    int q = (int)(elapsed * f->fps / VFX_FPS);
    if (sheet.id == 0 || q >= f->frames) return;
    float fw = (float)(sheet.width / f->frames), fh = (float)sheet.height;
    Rectangle src = {q * fw, 0, fw, fh};
    Rectangle dst = {center.x + f->x, center.y + f->y, fw * f->scale, fh * f->scale};
    BeginBlendMode(f->blend == VFX_BLEND_ADD ? BLEND_ADDITIVE : BLEND_ALPHA);
    DrawTexturePro(sheet, src, dst, (Vector2){dst.width / 2, dst.height / 2}, f->rotation, WHITE);
    EndBlendMode();
}

static void draw_flash(const VfxFlash *f, int elapsed, Texture2D target, Vector2 center)
{
    if (elapsed >= f->frames) return;
    float alpha = f->color.a * f->intensity * (1.0f - (float)elapsed / f->frames);
    if (alpha > 255.0f) alpha = 255.0f;
    Color tint = {f->color.r, f->color.g, f->color.b, (unsigned char)(alpha + 0.5f)};
    BeginBlendMode(BLEND_ADDITIVE);
    int x0 = ((int)(center.x * 2.0f) - target.width) / 2, y0 = ((int)(center.y * 2.0f) - target.height) / 2;
    DrawTexture(target, x0, y0, tint);
    EndBlendMode();
}

static void draw_particles(const VfxParticles *p, const VfxSim *s, Vector2 center)
{
    center.x += p->x;
    center.y += p->y;
    if (p->blend == VFX_BLEND_ADD) BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < s->count; i++) {
        const VfxParticle *q = &s->p[i];
        int k = vfx_curve_index(q->age / q->life);
        float side = PARTICLE_PX * q->scale * (p->scale.has_curve ? p->scale.curve[k] : 1.0f);
        VfxColor c = p->color.has_gradient ? p->color.samples[k] : (VfxColor){255, 255, 255, 255};
        DrawRectangleV((Vector2){center.x + q->x - side / 2, center.y + q->y - side / 2},
                       (Vector2){side, side}, (Color){c.r, c.g, c.b, c.a});
    }
    if (p->blend == VFX_BLEND_ADD) EndBlendMode();
}

static void draw_trail(const VfxTrail *t, int elapsed, Vector2 center)
{
    Texture2D tex = {0};
    if (t->texture[0]) tex = vfx_sheet_texture(t->texture);
    if (t->texture[0] && tex.id == 0) return;
    vfx_trail_draw(t, elapsed, center, tex);
}

static void draw_layers(Texture2D target, Vector2 center)
{
    for (int i = 0; has_effect && i < effect.layer_count; i++) {
        const VfxLayer *l = &effect.layers[i];
        int elapsed = frame - l->start;
        if (!vfx_layer_live(l, frame)) continue;
        if (l->type == VFX_LAYER_FLIPBOOK) draw_flipbook(&l->as.flipbook, elapsed, center);
        if (l->type == VFX_LAYER_FLASH) draw_flash(&l->as.flash, elapsed, target, center);
        if (l->type == VFX_LAYER_PARTICLES) draw_particles(&l->as.particles, &sims[i], center);
        if (l->type == VFX_LAYER_TRAIL) draw_trail(&l->as.trail, elapsed, center);
        if (l->type == VFX_LAYER_SHADER)
            vfx_shader_draw(&l->as.shader, elapsed, target, (Vector2){center.x * 2, center.y * 2});
    }
}

static void draw_scene(Texture2D target, int width, int height, const VfxCamera *cam)
{
    Vfx3dView view = {has_effect ? &effect : NULL, cam, sims3d, trails3d};
    draw_layers(target, (Vector2){width / 2.0f, height / 2.0f});
    vfx_3d_draw(&view, frame);
}

void vfx_draw(Texture2D target, int width, int height)
{
    VfxCamera cam = vfx_view_camera_resolve(&effect.camera);
    vfx_shader_frame_begin();
    last_target = target;
    last_w = width;
    last_h = height;
    draw_scene(target, width, height, &cam);
}

void vfx_post_draw(RenderTexture2D scene, RenderTexture2D out)
{
    vfx_post_draw_scaled(scene, out, 1.0f);
}

void vfx_post_draw_scaled(RenderTexture2D scene, RenderTexture2D out, float zoom)
{
    vfx_screen_draw(has_effect ? &effect : NULL, frame, (VfxScreenPass){scene, out, zoom});
}

static void paste(Image *strip, const Image *img, int x0)
{
    Color *dst = strip->data, *src = img->data;
    for (int y = 0; y < img->height; y++)
        memcpy(dst + y * strip->width + x0, src + y * img->width, (size_t)img->width * sizeof(Color));
}

typedef struct { RenderTexture2D rts[2]; VfxTarget view; int on_stage; } Captura;

static void advance_to(int *cur, int target)
{
    for (int f = *cur + 1; f <= target; f++) sim_step_all(f);
    *cur = target;
}

static void draw_strip_frame(Image *strip, const Captura *c, int i)
{
    BeginTextureMode(c->rts[0]);
    ClearBackground(BLANK);
    if (c->on_stage) stage_draw(c->view.target, c->view.width, c->view.height);
    draw_scene(c->view.target, c->view.width, c->view.height, &effect.camera);
    EndTextureMode();
    vfx_post_draw(c->rts[0], c->rts[1]);
    Image img = LoadImageFromTexture(c->rts[1].texture);
    ImageFlipVertical(&img);
    paste(strip, &img, i * c->view.width);
    UnloadImage(img);
}

long long vfx_sim_steps(void) { return sim_steps; }

static int capture_frame_list(VfxTarget view, const int *frames, int count, int on_stage)
{
    int saved = frame, size = 0, cur = -1;
    Captura c = {{LoadRenderTextureEx(view.width, view.height, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16),
                  LoadRenderTexture(view.width, view.height)}, view, on_stage};
    Image strip = GenImageColor(count * view.width, view.height, BLANK);
    for (int i = 0; i < effect.layer_count; i++) reset_layer(i);
    for (int i = 0; i < count; i++) {
        advance_to(&cur, frames[i]);
        frame = cur;
        draw_strip_frame(&strip, &c, i);
    }
    if (strip_png) MemFree(strip_png);
    strip_png = ExportImageToMemory(strip, ".png", &size);
    UnloadImage(strip);
    UnloadRenderTexture(c.rts[0]);
    UnloadRenderTexture(c.rts[1]);
    frame = saved;
    resim();
    return strip_png ? size : 0;
}

int vfx_capture_strip_with(VfxTarget view, int every_n_frames, int on_stage)
{
    if (!has_effect || every_n_frames < 1 || view.width < 1 || view.height < 1) return 0;
    int count = 1 + (effect.duration - 1) / every_n_frames;
    if (count > STRIP_MAX_BYTES / 4 / view.width / view.height) return 0;
    int *frames = MemAlloc((size_t)count * sizeof *frames);
    if (!frames) return 0;
    for (int i = 0; i < count; i++) frames[i] = i * every_n_frames;
    int size = capture_frame_list(view, frames, count, on_stage);
    MemFree(frames);
    return size;
}

int vfx_capture_strip(int every_n_frames, int on_stage)
{
    return vfx_capture_strip_with((VfxTarget){last_target, last_w, last_h}, every_n_frames, on_stage);
}

static int parse_frames_csv(const char *csv, int *out, int cap, int limit)
{
    int count = 0;
    for (;;) {
        if (count == cap || *csv < '0' || *csv > '9') return 0;
        int value = 0;
        do {
            int digit = *csv++ - '0';
            if (digit >= limit || value > (limit - 1 - digit) / 10) return 0;
            value = value * 10 + digit;
        } while (*csv >= '0' && *csv <= '9');
        if (count && value <= out[count - 1]) return 0;
        out[count++] = value;
        if (!*csv) return count;
        if (*csv++ != ',') return 0;
    }
}

int vfx_capture_frames(const char *csv, int on_stage)
{
    if (!has_effect || last_w < 1 || last_h < 1 || !csv || !csv[0]) return 0;
    size_t max_frames = STRIP_MAX_BYTES / 4 / last_w / last_h;
    if (!max_frames) return 0;
    size_t cap = strlen(csv) / 2 + 1;
    if (cap > max_frames) cap = max_frames;
    int *frames = MemAlloc(cap * sizeof *frames);
    if (!frames) return 0;
    int count = parse_frames_csv(csv, frames, (int)cap, effect.duration);
    VfxTarget view = {last_target, last_w, last_h};
    int size = count ? capture_frame_list(view, frames, count, on_stage) : 0;
    MemFree(frames);
    return size;
}

const unsigned char *vfx_strip_png(void) { return strip_png; }
