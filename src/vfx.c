/* Efeito ativo, frame atual e desenho das camadas. Mesma lógica na web e no desktop. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx_particles.h"
#include "vfx_shader.h"
#include "vfx_trail.h"

#define STRIP_MAX_BYTES (64LL << 20) /* pixels RGBA da tira */
#define PARTICLE_PX 8 /* lado base de uma partícula com scale 1 */

static VfxEffect effect, pending;
static int has_effect, frame, playing, looping, paused;
static char last_error[VFX_ERR_LEN];
static VfxSim sims[VFX_MAX_LAYERS];
/* Alvo e tamanho do último vfx_draw: a tira usa os mesmos. */
static Texture2D last_target;
static int last_w, last_h;
static unsigned char *strip_png;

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

/* Estado das partículas = função de (efeito, frame): refaz do frame 0 até o atual. */
static void sim_step_all(int f)
{
    for (int i = 0; i < effect.layer_count; i++) {
        const VfxLayer *l = &effect.layers[i];
        if (l->type != VFX_LAYER_PARTICLES || f < l->start) continue;
        vfx_sim_step(&sims[i], &l->as.particles, f - l->start);
    }
}

static void resim(void)
{
    if (!has_effect) return;
    for (int i = 0; i < effect.layer_count; i++) vfx_sim_reset(&sims[i], effect.seed, i);
    for (int f = 0; f <= frame; f++) sim_step_all(f);
}

const VfxSim *vfx_layer_sim(int layer)
{
    if (!has_effect || layer < 0 || layer >= effect.layer_count) return NULL;
    return effect.layers[layer].type == VFX_LAYER_PARTICLES ? &sims[layer] : NULL;
}

int vfx_load_json(const char *json)
{
    if (vfx_parse(json, &pending, last_error, sizeof last_error)) return 1;
    last_error[0] = '\0';
    free_sheets();
    effect = pending;
    has_effect = 1;
    if (frame >= effect.duration) frame = 0;
    resim();
    return 0;
}

/* Erro de carga ou de parâmetro; na falta dele, o do shader (compilação ou uniform). */
const char *vfx_last_error(void) { return last_error[0] ? last_error : vfx_shader_error(has_effect ? &effect : NULL); }

int vfx_load_shader(const char *name, const char *source)
{
    return vfx_shader_store(name, source, last_error, sizeof last_error);
}

const char *vfx_shader_uniforms_json(int layer)
{
    static char json[VFX_META_LEN];
    const char *src = NULL;
    if (has_effect && layer >= 0 && layer < effect.layer_count && effect.layers[layer].type == VFX_LAYER_SHADER)
        src = vfx_shader_source(effect.layers[layer].as.shader.shader);
    if (!src || vfx_shader_meta_json(src, json, sizeof json)) return "[]";
    return json;
}

static const char *uniform_error(const VfxLayer *l, const char *name, const float *v, int n)
{
    if (!l || l->type != VFX_LAYER_SHADER) return "camada não é shader";
    if (!vfx_is_ident(name)) return "nome de uniform inválido";
    if (vfx_shader_lacks_uniform(l->as.shader.shader, name)) return "uniform não existe no shader";
    if (n < 1 || n > 4) return "n deve estar em 1..4";
    for (int k = 0; k < n; k++)
        if (!(fabsf(v[k]) <= VFX_LIMIT)) return "valor fora de faixa";
    return NULL;
}

/* Valor do uniform `name` da camada shader; cria o uniform se ainda não estiver na lista. */
void vfx_set_uniform(int layer, const char *name, const float *v, int n)
{
    VfxLayer *l = has_effect && layer >= 0 && layer < effect.layer_count ? &effect.layers[layer] : NULL;
    const char *why = uniform_error(l, name, v, n);
    VfxShader *s = why ? NULL : &l->as.shader;
    int i = 0;
    while (s && i < s->uniform_count && strcmp(s->uniforms[i].name, name) != 0) i++;
    if (s && i == VFX_MAX_UNIFORMS) why = "uniforms demais";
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

/* Quadrado centrado no canvas: lado = base * scale * curva(idade/vida), cor = gradiente(idade/vida). */
static void draw_particles(const VfxParticles *p, const VfxSim *s, Vector2 center)
{
    for (int i = 0; i < s->count; i++) {
        const VfxParticle *q = &s->p[i];
        int k = vfx_curve_index(q->age / q->life);
        float side = PARTICLE_PX * q->scale * (p->scale.has_curve ? p->scale.curve[k] : 1.0f);
        VfxColor c = p->color.has_gradient ? p->color.samples[k] : (VfxColor){255, 255, 255, 255};
        DrawRectangleV((Vector2){center.x + q->x - side / 2, center.y + q->y - side / 2},
                       (Vector2){side, side}, (Color){c.r, c.g, c.b, c.a});
    }
}

/* Sem textura, a fita é só cor; com textura que não carregou, não desenha (como o flipbook). */
static void draw_trail(const VfxTrail *t, int elapsed, Vector2 center)
{
    Texture2D tex = {0};
    if (t->texture[0]) tex = sheet_texture(t->texture);
    if (t->texture[0] && tex.id == 0) return;
    vfx_trail_draw(t, elapsed, center, tex);
}

static void draw_layers(Texture2D target, Vector2 center)
{
    for (int i = 0; has_effect && i < effect.layer_count; i++) {
        const VfxLayer *l = &effect.layers[i];
        int elapsed = frame - l->start;
        if (elapsed < 0) continue;
        if (l->type == VFX_LAYER_FLIPBOOK) draw_flipbook(&l->as.flipbook, elapsed, center);
        if (l->type == VFX_LAYER_FLASH) draw_flash(&l->as.flash, elapsed, target, center);
        if (l->type == VFX_LAYER_PARTICLES) draw_particles(&l->as.particles, &sims[i], center);
        if (l->type == VFX_LAYER_TRAIL) draw_trail(&l->as.trail, elapsed, center);
        if (l->type == VFX_LAYER_SHADER)
            vfx_shader_draw(&l->as.shader, elapsed, target, (Vector2){center.x * 2, center.y * 2});
    }
}

void vfx_draw(Texture2D target, int width, int height)
{
    vfx_shader_frame_begin();
    last_target = target;
    last_w = width;
    last_h = height;
    draw_layers(target, (Vector2){width / 2.0f, height / 2.0f});
}

/* Desenha o frame f só com as camadas (fundo transparente) e cola no quadro i da tira. */
static void draw_strip_frame(Image *strip, RenderTexture2D rt, int f, int i)
{
    frame = f;
    resim();
    BeginTextureMode(rt);
    ClearBackground(BLANK);
    draw_layers(last_target, (Vector2){last_w / 2.0f, last_h / 2.0f});
    EndTextureMode();
    Image img = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&img); /* a imagem de uma render texture vem de cabeça para baixo */
    ImageDrawImage(strip, img, i * last_w, 0, WHITE);
    UnloadImage(img);
}

/* shortcut: o flash usa o último alvo de vfx_draw (sem alvo, retorna 0); cada quadro re-simula
 * do zero, custo quadrático na duração. Melhorar com efeitos longos (centenas de frames). */
int vfx_capture_strip(int every_n_frames)
{
    if (!has_effect || every_n_frames < 1 || last_w == 0) return 0;
    long long count = ((long long)effect.duration + every_n_frames - 1) / every_n_frames;
    int saved = frame, size = 0;
    if (count * last_w * last_h * 4 > STRIP_MAX_BYTES) return 0; /* evita overflow de int e OOM */
    RenderTexture2D rt = LoadRenderTexture(last_w, last_h);
    Image strip = GenImageColor((int)count * last_w, last_h, BLANK);
    for (int i = 0; i < (int)count; i++) draw_strip_frame(&strip, rt, i * every_n_frames, i);
    if (strip_png) MemFree(strip_png);
    strip_png = ExportImageToMemory(strip, ".png", &size);
    UnloadImage(strip);
    UnloadRenderTexture(rt);
    frame = saved;
    resim();
    return strip_png ? size : 0;
}

const unsigned char *vfx_strip_png(void) { return strip_png; }
