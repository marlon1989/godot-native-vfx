#ifndef VFX_H
#define VFX_H

#include "raylib.h"

/* Dados de um efeito (PLANO_VFX.md, "Formato de um efeito").
 * Cada função da API é implementada na fase que a usa. */

#define VFX_CURVE_SAMPLES 64
#define VFX_MAX_LAYERS 32   /* Fase 6G: 16 -> 32 (o Projectile01 composto tem 23 camadas) */
#define VFX_MAX_UNIFORMS 8
#define VFX_MAX_PARTICLES 1024
#define VFX_LIMIT 1e6       /* |valor| máximo de qualquer parâmetro */
#define VFX_HDR_SCALE 8     /* cor da partícula 3D: o vértice leva rgb/8 e o shader volta ×8 (cor HDR) */
#define VFX_MAX_RATE 1e4    /* partículas por segundo */
#define VFX_MAX_BURST 1e6
#define VFX_FPS 60          /* frames por segundo fixos */
#define VFX_NAME_LEN 64
#define VFX_ERR_LEN 256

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

/* Shader de uma camada: nome (sem extensão) e uniforms numéricos. No 2D, o fonte vem por vfx_load_shader. */
typedef struct {
    char shader[VFX_NAME_LEN];
    VfxUniform uniforms[VFX_MAX_UNIFORMS];
    int uniform_count;
} VfxShader;

/* Uniform de textura de um shader 3D (Fase 6D): caminho em sprites/ (path) ou GradientTexture2D (gradient, from, to,
 * repeat), gerado no runtime. repeat: 0 = clamp, 1 = repeat, 2 = mirror. */
typedef struct {
    char name[VFX_NAME_LEN];
    char path[VFX_NAME_LEN];
    VfxGradient gradient;
    float from[2], to[2];
    int repeat;
} VfxSampler;

/* Culling do material de shader (Fase 6D): back é o padrão do Godot. */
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

/* Rastro: fita pelas posições dos últimos `duration` quadros; gradiente 0 = cabeça, 1 = cauda. */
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

/* Câmera 3D da raiz (Fase 6B): perspectiva; fov em graus, em (0, 180). */
typedef struct {
    float position[3], target[3], fov;
} VfxCamera;

/* Camada particles3d (Fase 6C): simulação em vfx_particles3d.c e desenho em vfx_3d.c. */
typedef enum { VFX_EMIT_POINT, VFX_EMIT_SPHERE, VFX_EMIT_SPHERE_SURFACE, VFX_EMIT_BOX } VfxEmitShape;
typedef enum { VFX_BB_NONE, VFX_BB_ENABLED, VFX_BB_FIXED_Y, VFX_BB_PARTICLES } VfxBillboard;

typedef struct {
    VfxEmitShape shape;
    float radius;                /* sphere e sphere_surface */
    float extents[3];            /* box: meia-largura em cada eixo */
    float scale[3];              /* escala da forma em cada eixo; padrão [1,1,1] */
} VfxEmission;

typedef struct {
    int on;
    float strength, scale, speed[3], speed_random;
    float influence_min, influence_max;
} VfxTurbulence;

typedef struct { int on; float bounce, friction; } VfxCollision;

typedef struct {
    float transform[12];         /* base por linhas e origem, como Transform3D do Godot; padrão identidade */
    int amount, life;            /* partículas por ciclo; vida de cada uma em frames (>= 1, obrigatório) */
    float life_random, explosiveness, randomness;
    unsigned char one_shot, local_coords, align_y, vertex_srgb;
    /* cull vale com e sem shader; o padrão é back, como no Godot. */
    unsigned char has_seed, billboard, blend, cull;
    unsigned int seed;           /* com has_seed, o sorteio vem só dela (não da seed do efeito nem do índice) */
    VfxEmission emission;
    float direction[3], spread;  /* spread: meio-ângulo do cone, em graus */
    float gravity[3];
    /* speed, radial_accel, damping, angle e scale sorteados entre min e max; a curva multiplica na idade.
     * scale_y e scale_z são as curvas da altura e da profundidade quando há curve_xyz (sem elas, seguem scale).
     * alpha é só a curva. */
    VfxParam speed, radial, damping, angle, scale, scale_y, scale_z, alpha;
    float color[4];              /* HDR: sem limite até o desenho */
    VfxGradient color_ramp;      /* multiplica a cor; sem rampa, branco */
    VfxTurbulence turbulence;
    VfxCollision collision;
    int priority;                /* material.priority: ordem de desenho entre as camadas 3D */
    char texture[VFX_NAME_LEN];  /* caminho em sprites/ ("demo/Textures/X.png"); "" = quad branco */
    float size[2];               /* draw.size, padrão [1,1] */
    VfxShader shader;            /* material.shader e uniforms numéricos; shader "" = material padrão (Fase 6D) */
    VfxSampler samplers[VFX_MAX_UNIFORMS]; /* uniforms de textura; shader.uniform_count + sampler_count <= VFX_MAX_UNIFORMS */
    int sampler_count;
    char mesh[VFX_NAME_LEN];     /* draw.mesh: .obj em sprites/ ("demo/Models/X.obj"); "" = quad */
} VfxParticles3d;

/* Camada trail3d (Fase 6B/6E): simulação e desenho em vfx_trail3d.c. Os segmentos do emissor são guardados até `length`. */
#define VFX_TRAIL3D_MAX 600 /* 10 s a 60 fps: o maior length_seconds */
typedef struct {
    float transform[12];
    int life;
    int length;                  /* segmentos guardados, de 1 a VFX_TRAIL3D_MAX: round(length_seconds · 60) ou length */
    char texture[VFX_NAME_LEN];  /* caminho em sprites/ ("" = branco) */
    float scroll[2];             /* rolagem da textura, em voltas por segundo */
    VfxGradient color_ramp;      /* cor ao longo da fita; u = 0 é a cabeça (o segmento mais novo) */
    int is_hdr;
    float hdr_scale[3];          /* máximos por canal para recompor a rampa linear a partir dos bytes */
    VfxParam curve;              /* largura ao longo da fita; sem curva, 1 */
    int use_red_as_alpha, billboard;
    int priority;
} VfxTrail3d;

/* Tela: shake do palco (amplitude em px, decay = fração perdida por quadro) e shaders de pós-processamento
 * (`post.shader` vazio = só shake). */
typedef struct {
    float amplitude, decay;
    VfxShader post;
} VfxScreen;

typedef struct {
    VfxLayerType type;
    int start;
    int end;                     /* Fase 6G: quadro em que a camada para (não simula, não desenha, não emite); 0 = nunca */
    int follow;                  /* Fase 6G, só 3D: 1 = anda com motion.velocity (padrão); 0 = parada no mundo */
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

/* Glow (Fase 6F): passe de bloom aditivo no pós-processamento, alimentado por cores HDR. */
typedef struct { float threshold, scale, intensity, levels[7]; int blend; } VfxGlow;

typedef struct {
    char id[VFX_NAME_LEN];
    int duration;
    unsigned int seed;
    int linear;                  /* color_space "linear" (H1): 1 = a cena é linear e o encode vai para sRGB no fim */
    VfxCamera camera;
    int has_floor;               /* "floor" da raiz (Fase 6C): chão das camadas com collision */
    float floor_y;
    float velocity[3];           /* "motion.velocity" da raiz (Fase 6E): o emissor anda assim, em unidades por segundo */
    int has_glow;                /* "glow" da raiz (Fase 6F): bloom aditivo no pos */
    VfxGlow glow;
    VfxLayer layers[VFX_MAX_LAYERS];
    int layer_count;
} VfxEffect;

/* Texto -> efeito; 0 = ok, senão err recebe "linha N: campo ...". */
int  vfx_parse(const char *json, VfxEffect *out, char *err, int errsz);

/* Muda um campo da camada se o valor estiver na faixa; NULL = ok, senão o motivo. */
const char *vfx_param_apply(VfxLayer *l, const char *path, float v);

/* API chamada pela página via Emscripten. */
int  vfx_load_json(const char *json);           /* 0 = ok; JSON inválido mantém o efeito anterior */
/* "" depois de um carregamento ok. O aviso de degradação (alvo float incompleto: cadeia linear ou glow) reflete o último
 * draw: ao carregar outro efeito, o aviso do anterior fica até o primeiro draw dele (vfx_post_draw). */
const char *vfx_last_error(void);
void vfx_set_param(int layer, const char *path, float value);
void vfx_set_uniform(int layer, const char *name, const float *v, int n); /* n em 1..4; erro em vfx_last_error */
int  vfx_load_shader(const char *name, const char *source); /* 0 = ok; guarda o fonte e compila no próximo desenho */
const char *vfx_shader_uniforms_json(int layer);            /* anotações do shader da camada: [{name,type,min,max}] */
void vfx_play(int loop);                        /* recomeça do frame 0; depois de vfx_pause, continua do frame atual */
void vfx_pause(void);                           /* congela o frame; vfx_tick não avança */
void vfx_seek(int frame);
/* Nova seed no efeito carregado e nas camadas particles3d com "seed", sem recarregar; volta ao frame 0. Sem efeito, nada. */
void vfx_reseed(unsigned int seed);
void vfx_tick(void);                            /* avança 1 frame (60 fps fixos) */
int  vfx_frame(void);
/* Camadas (menos screen) no alvo atual, por cima do que já está lá (o palco, numa render texture). */
void vfx_draw(Texture2D target, int width, int height);
/* Compõe a cena (render texture com o palco e as camadas, sem alvo ativo) em `out`: passa pelos shaders de
 * pós-processamento das camadas screen, na ordem, e aplica o shake somado. `out` fica de cabeça para baixo. */
void vfx_post_draw(RenderTexture2D scene, RenderTexture2D out);
/* Copia `fx` (de cabeça para baixo) para o alvo atual, sem mistura de alfa: o blit da tela. */
void vfx_present(RenderTexture2D fx);
/* PNG com os frames lado a lado; on_stage = 1 desenha sobre o palco (fundo atual e sprite), como o editor mostra. */
int  vfx_capture_strip(int every_n_frames, int on_stage);
const char *vfx_schema_json(void);              /* campos e faixas de cada camada */
const unsigned char *vfx_strip_png(void);       /* PNG da última captura; válido até a próxima */

#endif
