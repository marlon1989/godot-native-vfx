#ifndef VFX_H
#define VFX_H

/* Dados de um efeito (PLANO_VFX.md, "Formato de um efeito").
 * Cada função da API é implementada na fase que a usa. */

#define VFX_CURVE_SAMPLES 64
#define VFX_MAX_LAYERS 16
#define VFX_MAX_UNIFORMS 8
#define VFX_NAME_LEN 64

typedef struct { unsigned char r, g, b, a; } VfxColor;

/* Parâmetro numérico: sorteado entre min e max, multiplicado pela curva ao longo da vida. */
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

typedef enum { VFX_BLEND_ALPHA, VFX_BLEND_ADD } VfxBlend;

typedef enum {
    VFX_LAYER_PARTICLES,
    VFX_LAYER_FLIPBOOK,
    VFX_LAYER_TRAIL,
    VFX_LAYER_FLASH,
    VFX_LAYER_SCREEN,
    VFX_LAYER_SHADER
} VfxLayerType;

typedef struct {
    int max_particles;
    float rate;
    int burst;
    VfxParam life, speed, gravity, scale;
    VfxGradient color;
} VfxParticles;

typedef struct {
    char sheet[VFX_NAME_LEN];
    int frames;
    float fps, scale, rotation;
    VfxBlend blend;
} VfxFlipbook;

typedef struct {
    float width;
    int duration;
    VfxGradient gradient;
    char texture[VFX_NAME_LEN];
} VfxTrail;

typedef struct {
    VfxColor color;
    float intensity;
    int frames;
} VfxFlash;

typedef struct {
    float amplitude, decay;
    char shader[VFX_NAME_LEN];
    VfxUniform uniforms[VFX_MAX_UNIFORMS];
    int uniform_count;
} VfxScreen;

typedef struct {
    char shader[VFX_NAME_LEN];
    VfxUniform uniforms[VFX_MAX_UNIFORMS];
    int uniform_count;
} VfxShader;

typedef struct {
    VfxLayerType type;
    int start;
    union {
        VfxParticles particles;
        VfxFlipbook flipbook;
        VfxTrail trail;
        VfxFlash flash;
        VfxScreen screen;
        VfxShader shader;
    } as;
} VfxLayer;

typedef struct {
    char id[VFX_NAME_LEN];
    int duration;
    unsigned int seed;
    VfxLayer layers[VFX_MAX_LAYERS];
    int layer_count;
} VfxEffect;

/* API chamada pela página via Emscripten. */
int  vfx_load_json(const char *json);           /* 0 = ok; erro com linha e campo */
void vfx_set_param(int layer, const char *path, float value);
void vfx_set_uniform(int layer, const char *name, const float *v, int n);
void vfx_play(int loop);
void vfx_seek(int frame);
int  vfx_capture_strip(int every_n_frames);     /* PNG com os frames lado a lado */
const char *vfx_schema_json(void);              /* campos e faixas de cada camada */

#endif
