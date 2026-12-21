#ifndef VFX_H
#define VFX_H

#include "raylib.h"

#define VFX_CURVE_SAMPLES 64
#define VFX_MAX_LAYERS 32
#define VFX_MAX_UNIFORMS 8
#define VFX_MAX_PARTICLES 1024
#define VFX_LIMIT 1e6
#define VFX_HDR_SCALE 8
#define VFX_MAX_RATE 1e4
#define VFX_MAX_BURST 1e6
#define VFX_FPS 60
#define VFX_NAME_LEN 64
#define VFX_ERR_LEN 256

typedef struct { unsigned char r, g, b, a; } VfxColor;

typedef struct {
    float min, max;
    int has_curve;
    float curve[VFX_CURVE_SAMPLES];
} VfxParam;

typedef struct {
    int has_gradient;
    VfxColor samples[VFX_CURVE_SAMPLES];
} VfxGradient;

typedef struct {
    char name[VFX_NAME_LEN];
    float value[4];
    int count;
} VfxUniform;

typedef struct {
    char shader[VFX_NAME_LEN];
    VfxUniform uniforms[VFX_MAX_UNIFORMS];
    int uniform_count;
} VfxShader;

typedef struct {
    char name[VFX_NAME_LEN];
    char path[VFX_NAME_LEN];
    VfxGradient gradient;
    float from[2], to[2];
    int repeat;
} VfxSampler;

typedef enum { VFX_CULL_BACK, VFX_CULL_FRONT, VFX_CULL_DISABLED } VfxCull;

typedef enum { VFX_BLEND_ALPHA, VFX_BLEND_ADD } VfxBlend;

typedef enum {
    VFX_LAYER_PARTICLES,
    VFX_LAYER_FLIPBOOK,
    VFX_LAYER_TRAIL,
    VFX_LAYER_FLASH,
    VFX_LAYER_SCREEN,
    VFX_LAYER_SHADER,
    VFX_LAYER_PARTICLES3D,
    VFX_LAYER_TRAIL3D
} VfxLayerType;

typedef struct {
    int max_particles;
    float rate;
    int burst;
    VfxParam life, speed, angle, gravity, scale;
    VfxGradient color;
    float x, y;
    VfxBlend blend;
} VfxParticles;

typedef struct {
    char sheet[VFX_NAME_LEN];
    int frames;
    float fps, scale, rotation;
    VfxBlend blend;
    float x, y;
} VfxFlipbook;

typedef struct {
    float width;
    int duration;
    float vx, vy, gravity;
    VfxGradient gradient;
    char texture[VFX_NAME_LEN];
    float x, y;
} VfxTrail;

typedef struct {
    VfxColor color;
    float intensity;
    int frames;
} VfxFlash;

typedef struct {
    float position[3], target[3], fov;
} VfxCamera;

typedef enum { VFX_EMIT_POINT, VFX_EMIT_SPHERE, VFX_EMIT_SPHERE_SURFACE, VFX_EMIT_BOX } VfxEmitShape;
typedef enum { VFX_BB_NONE, VFX_BB_ENABLED, VFX_BB_FIXED_Y, VFX_BB_PARTICLES } VfxBillboard;

typedef struct {
    VfxEmitShape shape;
    float radius;
    float extents[3];
    float scale[3];
} VfxEmission;

typedef struct {
    int on;
    float strength, scale, speed[3], speed_random;
    float influence_min, influence_max;
} VfxTurbulence;

typedef struct { int on; float bounce, friction; } VfxCollision;

typedef struct {
    float transform[12];
    int amount, life, prewarm;
    float life_random, explosiveness, randomness;
    unsigned char one_shot, local_coords, align_y, vertex_srgb;
    unsigned char has_seed, billboard, blend, cull;
    unsigned int seed;
    VfxEmission emission;
    float direction[3], spread;
    float gravity[3];
    VfxParam speed, radial, damping, angle, scale, scale_y, scale_z, alpha;
    float color[4];
    VfxGradient color_ramp;
    VfxTurbulence turbulence;
    VfxCollision collision;
    int priority;
    char texture[VFX_NAME_LEN];
    float size[2];
    VfxShader shader;
    VfxSampler samplers[VFX_MAX_UNIFORMS];
    int sampler_count;
    char mesh[VFX_NAME_LEN];
} VfxParticles3d;

#define VFX_TRAIL3D_MAX 600
typedef struct {
    float transform[12];
    int life;
    int length;
    char texture[VFX_NAME_LEN];
    float scroll[2];
    VfxGradient color_ramp;
    int is_hdr;
    float hdr_scale[3];
    VfxParam curve;
    int use_red_as_alpha, billboard;
    int priority;
} VfxTrail3d;

typedef struct {
    float amplitude, decay;
    VfxShader post;
} VfxScreen;

typedef struct {
    VfxLayerType type;
    int start;
    int end;
    int follow;
    union {
        VfxParticles particles;
        VfxFlipbook flipbook;
        VfxTrail trail;
        VfxFlash flash;
        VfxScreen screen;
        VfxShader shader;
        VfxParticles3d particles3d;
        VfxTrail3d trail3d;
    } as;
} VfxLayer;

typedef struct { float threshold, scale, intensity, levels[7]; int blend; } VfxGlow;

typedef struct {
    char id[VFX_NAME_LEN];
    int duration;
    unsigned int seed;
    int linear;
    VfxCamera camera;
    int has_floor;
    float floor_y;
    float velocity[3];
    int has_glow;
    VfxGlow glow;
    VfxLayer layers[VFX_MAX_LAYERS];
    int layer_count;
} VfxEffect;

int  vfx_parse(const char *json, VfxEffect *out, char *err, int errsz);

const char *vfx_param_apply(VfxLayer *l, const char *path, float v);

int  vfx_load_json(const char *json);
void vfx_shutdown(void);
const char *vfx_last_error(void);
void vfx_set_param(int layer, const char *path, float value);
void vfx_set_uniform(int layer, const char *name, const float *v, int n);
int  vfx_load_shader(const char *name, const char *source);
int  vfx_shader_missing(const char *name);
const char *vfx_shader_uniforms_json(int layer);
void vfx_play(int loop);
void vfx_pause(void);
void vfx_seek(int frame);
void vfx_reseed(unsigned int seed);
void vfx_tick(void);
int  vfx_frame(void);
void vfx_view_camera_pos(float x, float y, float z);
void vfx_view_camera_target(float x, float y, float z);
void vfx_view_camera_reset(void);
void vfx_draw(Texture2D target, int width, int height);
void vfx_post_draw(RenderTexture2D scene, RenderTexture2D out);
void vfx_post_draw_scaled(RenderTexture2D scene, RenderTexture2D out, float zoom);
void vfx_present(RenderTexture2D fx);
typedef struct {
    Texture2D target;
    int width, height;
} VfxTarget;

int  vfx_capture_strip_with(VfxTarget view, int every_n_frames, int on_stage);
int  vfx_capture_strip(int every_n_frames, int on_stage);
int  vfx_capture_frames(const char *csv, int on_stage);
const char *vfx_schema_json(void);
const unsigned char *vfx_strip_png(void);

#endif
