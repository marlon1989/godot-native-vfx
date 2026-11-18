/* Efeito ativo, frame atual e desenho das camadas. Mesma lógica na web e no desktop. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "stage.h"
#include "vfx_3d.h"
#include "vfx_glow.h"
#include "vfx_layer.h"
#include "vfx_material3d.h"
#include "vfx_particles.h"
#include "vfx_particles3d.h"
#include "vfx_screen.h"
#include "vfx_shader.h"
#include "vfx_trail.h"
#include "vfx_trail3d.h"

#define STRIP_MAX_BYTES (64LL << 20) /* pixels RGBA da tira */
#define PARTICLE_PX 8 /* lado base de uma partícula com scale 1 */

static VfxEffect effect, pending;
static int has_effect, frame, playing, looping, paused;
static char last_error[VFX_ERR_LEN];
static VfxSim sims[VFX_MAX_LAYERS];
static VfxSim3d sims3d[VFX_MAX_LAYERS];
static VfxTrailSim3d trails3d[VFX_MAX_LAYERS];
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

/* Zera o estado da camada i (a seed é a do efeito mais o índice; particles3d com "seed" usa só a própria). */
static void reset_layer(int i)
{
    const VfxParticles3d *c = &effect.layers[i].as.particles3d;
    int fixa = effect.layers[i].type == VFX_LAYER_PARTICLES3D && c->has_seed;
    vfx_sim_reset(&sims[i], effect.seed, i);
    vfx_p3d_reset(&sims3d[i], fixa ? c->seed : effect.seed, fixa ? 0 : i);
    vfx_trail3d_reset(&trails3d[i]);
}

/* Estado das partículas = função de (efeito, frame): refaz do frame 0 até o atual. Depois do end a camada fica zerada
 * (não simula nem emite; por isso não conta partículas vivas). */
static void sim_step_all(int f)
{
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

const VfxSim *vfx_layer_sim(int layer)
{
    if (!has_effect || layer < 0 || layer >= effect.layer_count) return NULL;
    return effect.layers[layer].type == VFX_LAYER_PARTICLES ? &sims[layer] : NULL;
}

const VfxSim3d *vfx_layer_sim3d(int layer)
{
    if (!has_effect || layer < 0 || layer >= effect.layer_count) return NULL;
    return effect.layers[layer].type == VFX_LAYER_PARTICLES3D ? &sims3d[layer] : NULL;
}

const VfxTrailSim3d *vfx_layer_trail3d(int layer)
{
    if (!has_effect || layer < 0 || layer >= effect.layer_count) return NULL;
    return effect.layers[layer].type == VFX_LAYER_TRAIL3D ? &trails3d[layer] : NULL;
}

int vfx_load_json(const char *json)
{
    if (vfx_parse(json, &pending, last_error, sizeof last_error)) return 1;
    last_error[0] = '\0';
    vfx_shader_clear_errors();
    free_sheets();
    vfx_3d_free_textures();
    vfx_mat3d_free();
    effect = pending;
    stage_set_linear(effect.linear);
    has_effect = 1;
    if (frame >= effect.duration) frame = 0;
    resim();
    return 0;
}

/* Erro de carga ou de parâmetro; na falta dele, o do shader (compilação ou uniform) e, por último, o aviso de alvo float
 * incompleto (cadeia linear ou glow), que não some com set_param nem set_uniform. */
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
    return vfx_shader_store(name, source, last_error, sizeof last_error);
}

/* Shader de uma camada shader ou screen (o de pós-processamento); NULL para as outras. */
static VfxShader *shader_of(VfxLayer *l)
{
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
    const char *src = s ? vfx_shader_source(s->shader) : NULL;
    if (!src || vfx_shader_meta_json(src, json, sizeof json)) return "[]";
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

/* Valor do uniform `name` do shader da camada (shader ou screen); cria o uniform se ainda não estiver na lista. */
void vfx_set_uniform(int layer, const char *name, const float *v, int n)
{
    VfxShader *s = layer_shader(layer);
    const char *why = uniform_error(s, name, v, n);
    int i = 0;
    while (!why && i < s->uniform_count && strcmp(s->uniforms[i].name, name) != 0) i++;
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

/* Troca a seed do efeito carregado (e a das camadas particles3d com "seed") sem recarregar texturas, malhas nem
 * shaders: o resto do estado é função de (efeito, frame), refeito pelo resim. */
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
    Texture2D sheet = sheet_texture(f->sheet);
    int q = (int)(elapsed * f->fps / VFX_FPS); /* a camada toca uma vez */
    if (sheet.id == 0 || q >= f->frames) return;
    float fw = (float)(sheet.width / f->frames), fh = (float)sheet.height;
    Rectangle src = {q * fw, 0, fw, fh};
    Rectangle dst = {center.x + f->x, center.y + f->y, fw * f->scale, fh * f->scale};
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
    /* Mesma conta de stage_draw: (W - sw) / 2 com divisão inteira, para o flash cobrir o sprite do palco pixel a pixel. */
    int x0 = ((int)(center.x * 2.0f) - target.width) / 2, y0 = ((int)(center.y * 2.0f) - target.height) / 2;
    DrawTexture(target, x0, y0, tint);
    EndBlendMode();
}

/* Quadrado centrado no canvas: lado = base * scale * curva(idade/vida), cor = gradiente(idade/vida). */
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
        if (!vfx_layer_live(l, frame)) continue;
        if (l->type == VFX_LAYER_FLIPBOOK) draw_flipbook(&l->as.flipbook, elapsed, center);
        if (l->type == VFX_LAYER_FLASH) draw_flash(&l->as.flash, elapsed, target, center);
        if (l->type == VFX_LAYER_PARTICLES) draw_particles(&l->as.particles, &sims[i], center);
        if (l->type == VFX_LAYER_TRAIL) draw_trail(&l->as.trail, elapsed, center);
        if (l->type == VFX_LAYER_SHADER)
            vfx_shader_draw(&l->as.shader, elapsed, target, (Vector2){center.x * 2, center.y * 2});
    }
}

/* Camadas 2D e depois as 3D, por cima, no alvo atual: vfx_draw e a tira usam esta mesma sequência. */
static void draw_scene(Texture2D target, int width, int height)
{
    draw_layers(target, (Vector2){width / 2.0f, height / 2.0f});
    vfx_3d_draw(has_effect ? &effect : NULL, sims3d, trails3d, frame);
}

void vfx_draw(Texture2D target, int width, int height)
{
    vfx_shader_frame_begin();
    last_target = target;
    last_w = width;
    last_h = height;
    draw_scene(target, width, height);
}

/* Compõe a cena com as camadas (de cabeça para baixo) em out: pós-processamento e shake, como na tela. */
void vfx_post_draw(RenderTexture2D scene, RenderTexture2D out)
{
    vfx_screen_draw(has_effect ? &effect : NULL, frame, scene, out);
}

/* Cola img na tira a partir de x0 pixel a pixel: cópia, sem a mistura de alfa de ImageDrawImage. */
static void paste(Image *strip, const Image *img, int x0)
{
    Color *dst = strip->data, *src = img->data;
    for (int y = 0; y < img->height; y++)
        memcpy(dst + y * strip->width + x0, src + y * img->width, (size_t)img->width * sizeof(Color));
}

/* O que a captura usa além da tira: rts[0] é a cena e rts[1] a saída do pós; on_stage põe o palco atrás. */
typedef struct { RenderTexture2D rts[2]; int on_stage; } Captura;

/* Desenha o frame f (sobre o palco, ou com fundo transparente), passa pelo pós-processamento e cola no quadro i da
 * tira. */
static void draw_strip_frame(Image *strip, const Captura *c, int f, int i)
{
    frame = f;
    resim();
    BeginTextureMode(c->rts[0]);
    ClearBackground(BLANK);
    if (c->on_stage) stage_draw(last_target, last_w, last_h); /* o pós (aberração etc.) precisa de fundo opaco */
    draw_scene(last_target, last_w, last_h);
    EndTextureMode();
    vfx_post_draw(c->rts[0], c->rts[1]);
    Image img = LoadImageFromTexture(c->rts[1].texture);
    ImageFlipVertical(&img); /* a imagem de uma render texture vem de cabeça para baixo */
    paste(strip, &img, i * last_w);
    UnloadImage(img);
}

/* shortcut: o flash usa o último alvo de vfx_draw (sem alvo, retorna 0); cada quadro re-simula
 * do zero, custo quadrático na duração. Melhorar com efeitos longos (centenas de frames). */
int vfx_capture_strip(int every_n_frames, int on_stage)
{
    if (!has_effect || every_n_frames < 1 || last_w == 0) return 0;
    long long count = ((long long)effect.duration + every_n_frames - 1) / every_n_frames;
    int saved = frame, size = 0;
    if (count * last_w * last_h * 4 > STRIP_MAX_BYTES) return 0; /* evita overflow de int e OOM */
    Captura c = {{LoadRenderTextureEx(last_w, last_h, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16), LoadRenderTexture(last_w, last_h)}, on_stage};
    Image strip = GenImageColor((int)count * last_w, last_h, BLANK);
    for (int i = 0; i < (int)count; i++) draw_strip_frame(&strip, &c, i * every_n_frames, i);
    if (strip_png) MemFree(strip_png);
    strip_png = ExportImageToMemory(strip, ".png", &size);
    UnloadImage(strip);
    UnloadRenderTexture(c.rts[0]);
    UnloadRenderTexture(c.rts[1]);
    frame = saved;
    resim();
    return strip_png ? size : 0;
}

const unsigned char *vfx_strip_png(void) { return strip_png; }
