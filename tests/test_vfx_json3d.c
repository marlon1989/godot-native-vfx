/* Fase 6B/6C: parser das camadas 3D (particles3d, trail3d), da câmera e do chão da raiz. Não usa GPU. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "vfx.h"

static int ok = 1;
static const float IDENTIDADE[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

/* Erro esperado: rc != 0 e a mensagem exata. */
static void check_error(const char *json, const char *want)
{
    VfxEffect e;
    char err[VFX_ERR_LEN];
    int rc = vfx_parse(json, &e, err, sizeof err);
    if (rc != 0 && strcmp(err, want) == 0) return;
    printf("FAIL erro: esperado \"%s\", obtido rc=%d \"%s\"\n", want, rc, err);
    ok = 0;
}

/* Camada particles3d com `campos` (já com vírgula final quando houver mais) na linha 2: o erro cita `want`. */
static void check_layer(const char *campos, const char *want)
{
    char json[400];
    snprintf(json, sizeof json,
             "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n{\"type\":\"particles3d\",\"life\":10,%s}]}", campos);
    check_error(json, want);
}

static int same_floats(const float *a, const float *b, int n)
{
    for (int i = 0; i < n; i++)
        if (a[i] != b[i]) return 0;
    return 1;
}

static int near(float a, float b) { return fabsf(a - b) <= 1e-6f; }

/* particles3d e trail3d sem campos opcionais: identidade, quad branco, blend alfa; trail3d com life 12. */
static void test_defaults(void)
{
    const char *json =
        "{\"id\":\"a\",\"duration\":30,\"seed\":1,\"layers\":[\n"
        "{\"type\":\"particles3d\",\"start\":4,\"life\":10},\n"
        "{\"type\":\"trail3d\",\"start\":5,\"transform\":[1,0,0,0,1,0,0,0,1,0,2,0],\"life\":12}]}";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse de particles3d e trail3d");
    check(e.layer_count == 2, "layer_count 2");
    const VfxParticles3d *p = &e.layers[0].as.particles3d;
    check(e.layers[0].type == VFX_LAYER_PARTICLES3D && e.layers[0].start == 4, "tipo/start particles3d");
    check(same_floats(p->transform, IDENTIDADE, 12), "transform padrão = identidade");
    check(p->life == 10, "life 10");
    check(p->texture[0] == '\0', "sem textura");
    check(p->size[0] == 1.0f && p->size[1] == 1.0f, "draw.size padrão [1,1]");
    check(p->blend == VFX_BLEND_ALPHA, "blend padrão alfa");
    const VfxTrail3d *t = &e.layers[1].as.trail3d;
    const float origem[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 2, 0};
    check(e.layers[1].type == VFX_LAYER_TRAIL3D && e.layers[1].start == 5, "tipo/start trail3d");
    check(same_floats(t->transform, origem, 12) && t->life == 12, "transform e life do trail3d");
    check(e.camera.position[0] == 0 && e.camera.position[1] == 2 && e.camera.position[2] == 6, "câmera padrão: position");
    check(e.camera.target[0] == 0 && e.camera.target[1] == -0.5f && e.camera.target[2] == 0, "câmera padrão: target");
    check(e.camera.fov == 50.0f, "câmera padrão: fov 50");
    check(e.has_floor == 0, "sem floor na raiz, sem chão");
}

/* Câmera explícita, textura com barra, blend add, life e draw.size. */
static void test_explicit(void)
{
    const char *json =
        "{\"id\":\"a\",\"duration\":30,\"seed\":1,\"camera\":{\"position\":[1,2,3],\"target\":[4,5,6],\"fov\":60},"
        "\"layers\":[{\"type\":\"particles3d\",\"start\":0,\"life\":20,"
        "\"material\":{\"texture\":\"demo/Textures/Beam01.png\",\"blend\":\"add\"},"
        "\"draw\":{\"mesh\":\"quad\",\"size\":[0.8,1.3]}}]}";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse com câmera e material");
    const VfxParticles3d *p = &e.layers[0].as.particles3d;
    check(e.camera.position[0] == 1 && e.camera.position[2] == 3, "câmera: position");
    check(e.camera.target[0] == 4 && e.camera.target[2] == 6 && e.camera.fov == 60.0f, "câmera: target e fov");
    check(strcmp(p->texture, "demo/Textures/Beam01.png") == 0, "textura com barra");
    check(p->blend == VFX_BLEND_ADD && p->life == 20, "blend add e life 20");
    check(p->size[0] == 0.8f && p->size[1] == 1.3f, "draw.size");
}

/* draw.mesh que não é quad, draw null e textura null: tamanho [1,1] e sem textura. */
static void test_nulls_and_other_mesh(void)
{
    const char *json =
        "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":["
        "{\"type\":\"particles3d\",\"life\":5,\"draw\":{\"mesh\":\"demo/Models/Ring.obj\",\"size\":[5,5]}},"
        "{\"type\":\"particles3d\",\"life\":5,\"draw\":null,\"material\":{\"texture\":null}}]}";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse com malha e draw null");
    check(e.layers[0].as.particles3d.size[0] == 1.0f && e.layers[0].as.particles3d.size[1] == 1.0f,
          "malha que não é quad usa [1,1]");
    check(e.layers[1].as.particles3d.size[0] == 1.0f && e.layers[1].as.particles3d.texture[0] == '\0',
          "draw null e textura null usam o padrão");
}

/* Caminho da textura: `json_tex` já com as aspas JSON; aceito, ou o erro do campo na linha 2. */
static void check_texture(const char *json_tex, int want_ok)
{
    char json[300], err[VFX_ERR_LEN];
    VfxEffect e;
    snprintf(json, sizeof json, "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
             "{\"type\":\"particles3d\",\"life\":5,\"material\":{\"texture\":%s}}]}", json_tex);
    int rc = vfx_parse(json, &e, err, sizeof err);
    if (want_ok) {
        check(rc == 0, json_tex);
        return;
    }
    check(rc != 0 && strcmp(err, "linha 2: campo \"layers[0].material.texture\" ausente ou inválido") == 0, json_tex);
}

static void test_texture_paths(void)
{
    check_texture("\"demo/Textures/Beam01.png\"", 1);
    check_texture("\"demo/../secreto.png\"", 0);
    check_texture("\"demo\\\\Textures\\\\Beam01.png\"", 0);
    check_texture("\"/demo/Textures/Beam01.png\"", 0);
    check_texture("\"demo/Textures/Beam01.jpg\"", 0);
}

/* Erros da 6B: transform, life (obrigatório e > 0 para particles3d) e câmera. */
static void test_errors(void)
{
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"trail3d\",\"transform\":[1,0,0,0,1,0,0,0,1,0,0]}]}",
                "linha 2: campo \"layers[0].transform\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"particles3d\",\"life\":5,\"transform\":[1,0,0,0,1,0,0,0,1,0,1e400,0]}]}",
                "linha 2: campo \"layers[0].transform\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"particles3d\",\"life\":5,\"transform\":[1,0,0,0,1,0,0,0,1,0,2000000,0]}]}",
                "linha 2: campo \"layers[0].transform\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"particles3d\",\"life\":0}]}",
                "linha 2: campo \"layers[0].life\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"particles3d\",\"start\":4}]}",
                "linha 2: campo \"layers[0].life\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"camera\":{\"fov\":0},\"layers\":[]}",
                "linha 1: campo \"camera.fov\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"camera\":{\"fov\":180},\"layers\":[]}",
                "linha 1: campo \"camera.fov\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"camera\":{\"position\":[1,2]},\"layers\":[]}",
                "linha 1: campo \"camera.position\" ausente ou inválido");
}

/* Efeito da 6C com todos os campos fora do padrão. Usado pelas duas funções de test_6c_campos. */
static const char *CAMPOS_6C =
    "{\"id\":\"a\",\"duration\":60,\"seed\":1,\"floor\":-0.9,\"layers\":[{\"type\":\"particles3d\",\"start\":3,"
    "\"transform\":[1,0,0,0,1,0,0,0,1,0,-0.8,0],"
    "\"amount\":60,\"life\":36,\"life_random\":0.25,\"one_shot\":true,\"explosiveness\":1,\"randomness\":0.5,"
    "\"local_coords\":true,\"emission\":{\"shape\":\"sphere_surface\",\"radius\":3,\"scale\":[1,0,1]},"
    "\"direction\":[0,1,0],\"spread\":30,\"speed\":{\"min\":5,\"max\":25},\"gravity\":[0,-2,0],"
    "\"radial_accel\":{\"min\":-13,\"max\":-8,\"curve\":[[0,10],[1,0]]},\"damping\":{\"min\":3,\"max\":3},"
    "\"angle\":{\"min\":0,\"max\":90},"
    "\"scale\":{\"min\":0.5,\"max\":1,\"curve_xyz\":[[[0,1],[1,0]],[[0,5],[1,0]],[[0,1],[1,1]]]},"
    "\"color\":[1.5,3,4,1],\"color_ramp\":[[0,\"#ffffffff\"],[1,\"#000000ff\"]],"
    "\"alpha_curve\":[[0,1],[1,0]],"
    "\"turbulence\":{\"strength\":2,\"scale\":4,\"speed\":[0,1,0],\"speed_random\":0.5,"
    "\"influence\":{\"min\":0.1,\"max\":0.2}},"
    "\"align_y\":true,\"collision\":{\"bounce\":0.3,\"friction\":0.1},"
    "\"draw\":{\"mesh\":\"quad\",\"size\":[0.8,1.3]},"
    "\"material\":{\"texture\":\"demo/Textures/Beam01.png\",\"blend\":\"add\",\"billboard\":\"particles\","
    "\"priority\":2}}]}";

/* Fase 6C, parte 1: raiz (floor), emissão, movimento e curvas de radial_accel, damping e angle. */
static void test_6c_campos(void)
{
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(CAMPOS_6C, &e, err, sizeof err) == 0, "parse de todos os campos 6C");
    const VfxParticles3d *p = &e.layers[0].as.particles3d;
    check(e.has_floor == 1 && near(e.floor_y, -0.9f), "floor -0.9 na raiz");
    check(near(p->transform[10], -0.8f) && p->amount == 60 && p->life == 36, "transform, amount e life");
    check(near(p->life_random, 0.25f) && p->one_shot == 1 && near(p->explosiveness, 1) && near(p->randomness, 0.5f),
          "life_random, one_shot, explosiveness, randomness");
    check(p->local_coords == 1 && p->align_y == 1, "local_coords e align_y");
    check(p->emission.shape == VFX_EMIT_SPHERE_SURFACE && near(p->emission.radius, 3) && near(p->emission.scale[1], 0), "emission sphere_surface r 3 scale");
    check(near(p->direction[1], 1) && near(p->spread, 30), "direction e spread");
    check(near(p->speed.min, 5) && near(p->speed.max, 25), "speed");
    check(near(p->gravity[1], -2), "gravity");
    check(near(p->radial.min, -13) && near(p->radial.max, -8) && p->radial.has_curve, "radial_accel com curva");
    check(near(p->radial.curve[0], 10) && near(p->radial.curve[63], 0), "radial_accel: curva de 10 a 0");
    check(near(p->damping.min, 3) && near(p->damping.max, 3) && !p->damping.has_curve, "damping");
    check(near(p->angle.min, 0) && near(p->angle.max, 90), "angle");
}

/* Fase 6C, parte 2: escala com curve_xyz, cor, rampa, alfa, turbulência, colisão e material. */
static void test_6c_campos_resto(void)
{
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(CAMPOS_6C, &e, err, sizeof err) == 0, "parse de todos os campos 6C (parte 2)");
    const VfxParticles3d *p = &e.layers[0].as.particles3d;
    check(near(p->scale.min, 0.5f) && near(p->scale.max, 1), "scale min e max");
    check(p->scale.has_curve && near(p->scale.curve[0], 1) && near(p->scale.curve[63], 0), "curva x da escala");
    check(p->scale_y.has_curve && near(p->scale_y.curve[0], 5) && near(p->scale_y.curve[63], 0), "curva y da escala");
    check(near(p->color[0], 1.5f) && near(p->color[1], 3) && near(p->color[2], 4) && near(p->color[3], 1),
          "color HDR");
    check(p->color_ramp.has_gradient && p->color_ramp.samples[0].r == 255 && p->color_ramp.samples[63].r == 0,
          "color_ramp de branco a preto");
    check(p->alpha.has_curve && near(p->alpha.curve[0], 1) && near(p->alpha.curve[63], 0), "alpha_curve");
    check(p->turbulence.on == 1 && near(p->turbulence.strength, 2) && near(p->turbulence.scale, 4), "turbulence");
    check(near(p->turbulence.speed[1], 1) && near(p->turbulence.speed_random, 0.5f), "turbulence speed e random");
    check(near(p->turbulence.influence_min, 0.1f) && near(p->turbulence.influence_max, 0.2f), "influence");
    check(p->collision.on == 1 && near(p->collision.bounce, 0.3f) && near(p->collision.friction, 0.1f), "collision");
    check(p->billboard == VFX_BB_PARTICLES && p->priority == 2, "billboard particles e priority 2");
    check(p->blend == VFX_BLEND_ADD && near(p->size[0], 0.8f) && near(p->size[1], 1.3f), "material e draw");
}

/* Padrões de quem não escreve os campos 6C: o que o Godot 4.4 usaria. */
static void test_6c_defaults(void)
{
    VfxEffect e;
    char err[VFX_ERR_LEN];
    const char *json = "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[{\"type\":\"particles3d\",\"life\":10}]}";
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse só com life");
    const VfxParticles3d *p = &e.layers[0].as.particles3d;
    check(p->amount == 8 && p->one_shot == 0 && p->explosiveness == 0 && p->randomness == 0, "amount 8, sem one_shot");
    check(p->direction[0] == 1 && p->direction[1] == 0 && p->direction[2] == 0 && p->spread == 45, "direction e spread");
    check(p->gravity[0] == 0 && p->gravity[1] == -9.8f && p->gravity[2] == 0, "gravity (0,-9.8,0)");
    check(p->emission.shape == VFX_EMIT_POINT && near(p->emission.scale[0], 1), "emission point scale 1");
    check(p->speed.min == 0 && p->speed.max == 0 && p->angle.min == 0 && p->angle.max == 0, "speed e angle 0");
    check(p->scale.min == 1 && p->scale.max == 1 && !p->scale.has_curve && !p->scale_y.has_curve, "scale 1");
    check(p->color[0] == 1 && p->color[3] == 1 && !p->color_ramp.has_gradient && !p->alpha.has_curve, "cor branca");
    check(!p->turbulence.on && !p->collision.on && p->align_y == 0, "sem turbulência, colisão ou align_y");
    check(p->billboard == VFX_BB_NONE && p->priority == 0, "billboard none, priority 0");
}

static void test_6c_erros_extra(void)
{
    check_layer("\"scale\":{\"min\":1,\"max\":1,\"curve_xyz\":[[[0,1],[1,1]],[[0,2],[1,2]]]}",
                "linha 2: campo \"layers[0].scale.curve_xyz\" ausente ou inválido");
    check_layer("\"color\":[1,2,3]", "linha 2: campo \"layers[0].color\" ausente ou inválido");
    check_layer("\"radial_accel\":{\"min\":1,\"max\":2,\"curve\":[[1,0],[0,1]]}",
                "linha 2: campo \"layers[0].radial_accel\" ausente ou inválido");
    check_layer("\"angle\":{\"min\":0,\"max\":90,\"curve\":[[0,1],[1,0]]}",
                "linha 2: campo \"layers[0].angle\" ausente ou inválido");
    check_layer("\"alpha_curve\":[[0,2,3]]", "linha 2: campo \"layers[0].alpha_curve\" ausente ou inválido");
}

/* Erros da 6C: a faixa do campo e a linha 2 (ou a linha 1 do chão, que é da raiz). */
static void test_6c_erros(void)
{
    check_layer("\"spread\":181", "linha 2: campo \"layers[0].spread\" ausente ou inválido");
    check_layer("\"explosiveness\":1.5", "linha 2: campo \"layers[0].explosiveness\" ausente ou inválido");
    check_layer("\"life_random\":-0.1", "linha 2: campo \"layers[0].life_random\" ausente ou inválido");
    check_layer("\"randomness\":2", "linha 2: campo \"layers[0].randomness\" ausente ou inválido");
    check_layer("\"amount\":0", "linha 2: campo \"layers[0].amount\" ausente ou inválido");
    check_layer("\"amount\":1.5", "linha 2: campo \"layers[0].amount\" ausente ou inválido");
    check_layer("\"direction\":[0,0,0]", "linha 2: campo \"layers[0].direction\" ausente ou inválido");
    check_layer("\"emission\":{\"shape\":\"cubo\"}", "linha 2: campo \"layers[0].emission.shape\" ausente ou inválido");
    check_layer("\"emission\":{\"shape\":\"sphere\",\"radius\":-1}",
                "linha 2: campo \"layers[0].emission.radius\" ausente ou inválido");
    check_layer("\"emission\":{\"shape\":\"box\",\"extents\":[1,-1,1]}",
                "linha 2: campo \"layers[0].emission.extents\" ausente ou inválido");
    check_layer("\"emission\":{\"shape\":\"sphere\",\"scale\":[1,2]}",
                "linha 2: campo \"layers[0].emission.scale\" ausente ou inválido");
    check_layer("\"collision\":{\"bounce\":1.5}", "linha 2: campo \"layers[0].collision.bounce\" ausente ou inválido");
    check_layer("\"turbulence\":{\"influence\":{\"min\":-1,\"max\":1}}",
                "linha 2: campo \"layers[0].turbulence.influence.min\" ausente ou inválido");
    check_layer("\"turbulence\":{\"speed\":[1,2]}", "linha 2: campo \"layers[0].turbulence.speed\" ausente ou inválido");
    check_layer("\"material\":{\"billboard\":\"x\"}", "linha 2: campo \"layers[0].material.billboard\" ausente ou inválido");
    check_layer("\"material\":{\"priority\":300}", "linha 2: campo \"layers[0].material.priority\" ausente ou inválido");
}

/* Erro do campo da raiz (o chão) da 6C: a linha 1, não a da camada. */
static void test_6c_erro_raiz(void)
{
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"floor\":\"x\",\"layers\":[]}",
                "linha 1: campo \"floor\" ausente ou inválido");
}

/* Fase 6D: material com shader (shader, cull e uniforms de número, lista, textura e gradiente). */
static void test_6d_shader(void)
{
    const char *campos =
        "\"material\":{\"shader\":\"godot_scroll\",\"cull\":\"front\",\"uniforms\":{\"Speed\":[0,-2],\"Amount\":0.5,"
        "\"MainTex\":\"demo/Textures/Texture04.png\",\"Mask\":{\"gradient\":[[0,\"#000000ff\"],[1,\"#ffffffff\"]],"
        "\"from\":[1,0],\"to\":[1,1],\"repeat\":1}}}";
    VfxEffect e;
    char json[600], err[VFX_ERR_LEN];
    snprintf(json, sizeof json, "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[{\"type\":\"particles3d\",\"life\":10,%s}]}",
             campos);
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse de material com shader");
    const VfxParticles3d *p = &e.layers[0].as.particles3d;
    check(strcmp(p->shader.shader, "godot_scroll") == 0 && p->cull == VFX_CULL_FRONT, "shader e cull front");
    check(p->shader.uniform_count == 2, "dois uniforms numéricos (Speed e Amount)");
    check(strcmp(p->shader.uniforms[0].name, "Speed") == 0 && p->shader.uniforms[0].count == 2 &&
          near(p->shader.uniforms[0].value[1], -2), "Speed é vec2 (0, -2)");
    check(strcmp(p->shader.uniforms[1].name, "Amount") == 0 && p->shader.uniforms[1].count == 1 &&
          near(p->shader.uniforms[1].value[0], 0.5f), "Amount é float 0,5");
    check(p->sampler_count == 2, "dois samplers (MainTex e Mask)");
    check(strcmp(p->samplers[0].name, "MainTex") == 0 && strcmp(p->samplers[0].path, "demo/Textures/Texture04.png") == 0,
          "MainTex é o caminho");
    const VfxSampler *g = &p->samplers[1];
    check(strcmp(g->name, "Mask") == 0 && g->path[0] == '\0' && g->gradient.has_gradient, "Mask é gradiente");
    check(g->gradient.samples[0].r == 0 && g->gradient.samples[63].r == 255, "gradiente de preto a branco");
    check(near(g->from[0], 1) && near(g->from[1], 0) && near(g->to[0], 1) && near(g->to[1], 1) && g->repeat == 1,
          "gradiente from (1,0), to (1,1), repeat 1");
}

/* Sem shader: cull padrão back (o do Godot), nada de shader nem samplers, e draw.mesh .obj vai para mesh. */
static void test_6d_padroes(void)
{
    VfxEffect e;
    char err[VFX_ERR_LEN];
    const char *json =
        "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[{\"type\":\"particles3d\",\"life\":10,"
        "\"draw\":{\"mesh\":\"demo/Models/Cylinder.obj\"}}]}";
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse de malha .obj");
    const VfxParticles3d *p = &e.layers[0].as.particles3d;
    check(strcmp(p->mesh, "demo/Models/Cylinder.obj") == 0, "malha .obj no caminho");
    check(p->shader.shader[0] == '\0' && p->shader.uniform_count == 0 && p->sampler_count == 0, "sem shader");
    check(p->cull == VFX_CULL_BACK && p->size[0] == 1 && p->size[1] == 1, "cull back e size padrão");
}

/* curve_xyz: a terceira curva é a profundidade (scale_z); sem ela, scale_z não tem curva. */
static void test_6d_scale_z(void)
{
    VfxEffect e;
    char err[VFX_ERR_LEN];
    const char *json =
        "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[{\"type\":\"particles3d\",\"life\":10,"
        "\"scale\":{\"min\":1,\"max\":1,\"curve_xyz\":[[[0,1],[1,1]],[[0,2],[1,2]],[[0,3],[1,0]]]}}]}";
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse de curve_xyz");
    const VfxParticles3d *p = &e.layers[0].as.particles3d;
    check(p->scale.has_curve && near(p->scale.curve[0], 1), "curve_xyz x em scale");
    check(p->scale_y.has_curve && near(p->scale_y.curve[0], 2), "curve_xyz y em scale_y");
    check(p->scale_z.has_curve && near(p->scale_z.curve[0], 3) && near(p->scale_z.curve[63], 0), "curve_xyz z em scale_z");
}

/* Erros da 6D: linha 2 e o campo. */
static void test_6d_erros(void)
{
    check_layer("\"material\":{\"shader\":\"godot_scroll\",\"uniforms\":{\"MainTex\":\"demo/../x.png\"}}",
                "linha 2: campo \"layers[0].material.uniforms.MainTex\" ausente ou inválido");
    check_layer("\"material\":{\"shader\":\"godot_scroll\",\"uniforms\":{\"Mask\":{\"from\":[0,0]}}}",
                "linha 2: campo \"layers[0].material.uniforms.Mask\" ausente ou inválido");
    check_layer("\"material\":{\"shader\":\"godot_scroll\",\"uniforms\":{\"Speed\":[1,2,3,4,5]}}",
                "linha 2: campo \"layers[0].material.uniforms.Speed\" ausente ou inválido");
    check_layer("\"material\":{\"shader\":\"godot_scroll\",\"uniforms\":{\"Speed\":[1]}}",
                "linha 2: campo \"layers[0].material.uniforms.Speed\" ausente ou inválido");
    check_layer("\"material\":{\"shader\":\"godot_scroll\",\"uniforms\":{\"Mask\":{\"gradient\":[[0,\"#000000ff\"]],\"repeat\":3}}}",
                "linha 2: campo \"layers[0].material.uniforms.Mask\" ausente ou inválido");
    check_layer("\"material\":{\"uniforms\":{\"Speed\":[1,2]}}",
                "linha 2: campo \"layers[0].material.uniforms\" ausente ou inválido");
    check_layer("\"material\":{\"shader\":\"godot_scroll\",\"uniforms\":{\"A\":1,\"B\":1,\"C\":1,\"D\":1,\"E\":1,\"F\":1,\"G\":1,\"H\":1,\"I\":1}}",
                "linha 2: campo \"layers[0].material.uniforms\" ausente ou inválido");
    check_layer("\"material\":{\"shader\":\"a/b\"}", "linha 2: campo \"layers[0].material.shader\" ausente ou inválido");
    check_layer("\"material\":{\"shader\":\"godot_scroll\",\"cull\":\"left\"}",
                "linha 2: campo \"layers[0].material.cull\" ausente ou inválido");
    check_layer("\"draw\":{\"mesh\":\"demo/Models/Cylinder.blend\"}",
                "linha 2: campo \"layers[0].draw.mesh\" ausente ou inválido");
    check_layer("\"draw\":{\"mesh\":\"../Cylinder.obj\"}", "linha 2: campo \"layers[0].draw.mesh\" ausente ou inválido");
}

/* Fase 6E: "motion" da raiz (velocity [x,y,z]); sem ele, o efeito está parado. */
static void test_motion_raiz(void)
{
    VfxEffect e;
    char err[VFX_ERR_LEN];
    const char *com = "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"motion\":{\"velocity\":[0,0,-14]},\"layers\":[]}";
    const char *sem = "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[]}";
    check(vfx_parse(com, &e, err, sizeof err) == 0, "parse com motion");
    check(e.velocity[0] == 0 && e.velocity[1] == 0 && e.velocity[2] == -14, "motion.velocity = [0,0,-14]");
    check(vfx_parse(sem, &e, err, sizeof err) == 0, "parse sem motion");
    check(e.velocity[0] == 0 && e.velocity[1] == 0 && e.velocity[2] == 0, "sem motion: velocity [0,0,0]");
}

/* motion com dois números, ou que não é objeto, é erro. */
static void test_motion_erros(void)
{
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"motion\":{\"velocity\":[1,2]},\"layers\":[]}",
                "linha 1: campo \"motion.velocity\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"motion\":[1,2,3],\"layers\":[]}",
                "linha 1: campo \"motion\" ausente ou inválido");
}

/* trail3d com todos os campos fora do padrão. length_seconds 0,16 vence length 100: 10 segmentos. */
static void test_trail_campos(void)
{
    const char *json =
        "{\"id\":\"a\",\"duration\":30,\"seed\":1,\"layers\":[\n"
        "{\"type\":\"trail3d\",\"start\":2,\"life\":12,\"length\":100,\"length_seconds\":0.16,"
        "\"texture\":\"Beam01.png\",\"scroll\":[0.5,-0.25],\"priority\":-2,"
        "\"color_ramp\":[[0,\"#ff0000ff\"],[1,\"#0000ffff\"]],\"curve\":[[0,1],[1,0]],"
        "\"use_red_as_alpha\":true,\"billboard\":true}]}";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse de trail3d com todos os campos");
    const VfxTrail3d *t = &e.layers[0].as.trail3d;
    check(t->life == 12 && t->length == 10, "trail3d: length_seconds 0,16 vence length (10 segmentos)");
    check(strcmp(t->texture, "Beam01.png") == 0, "trail3d: textura");
    check(t->scroll[0] == 0.5f && t->scroll[1] == -0.25f, "trail3d: scroll [0.5,-0.25]");
    check(!t->is_hdr && t->color_ramp.has_gradient && t->color_ramp.samples[0].r == 255 && t->color_ramp.samples[63].b == 255,
          "trail3d: rampa de vermelho a azul");
    check(t->curve.has_curve && t->curve.curve[0] == 1.0f && t->curve.curve[63] == 0.0f, "trail3d: curva de 1 a 0");
    check(t->use_red_as_alpha == 1 && t->billboard == 1 && t->priority == -2, "trail3d: use_red_as_alpha, billboard e priority -2");
}

/* trail3d sem os campos novos: 100 segmentos (padrão do GPUTrail), sem textura, rolagem 0, sem rampa nem curva. */
static void test_trail_padroes(void)
{
    const char *json = "{\"id\":\"a\",\"duration\":30,\"seed\":1,\"layers\":[{\"type\":\"trail3d\",\"life\":5,\"texture\":null}]}";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse de trail3d com textura null");
    const VfxTrail3d *t = &e.layers[0].as.trail3d;
    check(t->length == 100, "padrão: 100 segmentos");
    check(t->texture[0] == '\0', "padrão: sem textura");
    check(t->scroll[0] == 0 && t->scroll[1] == 0, "padrão: scroll [0,0]");
    check(!t->color_ramp.has_gradient && !t->curve.has_curve, "padrão: sem rampa e sem curva");
    check(!t->use_red_as_alpha && !t->billboard && t->priority == 0, "padrão: flags falsas e priority zero");
}

/* Campo de trail3d inválido: a linha 2 e o nome do campo. */
static void check_trail(const char *campos, const char *want)
{
    char json[400];
    snprintf(json, sizeof json, "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n{\"type\":\"trail3d\",%s}]}", campos);
    check_error(json, want);
}

static void test_trail_erros(void)
{
    check_trail("\"length_seconds\":-0.1", "linha 2: campo \"layers[0].length_seconds\" ausente ou inválido");
    check_trail("\"length_seconds\":11", "linha 2: campo \"layers[0].length_seconds\" ausente ou inválido");
    check_trail("\"length\":0", "linha 2: campo \"layers[0].length\" ausente ou inválido");
    check_trail("\"texture\":\"../secreto.png\"", "linha 2: campo \"layers[0].texture\" ausente ou inválido");
    check_trail("\"scroll\":[1]", "linha 2: campo \"layers[0].scroll\" ausente ou inválido");
    check_trail("\"priority\":300", "linha 2: campo \"layers[0].priority\" ausente ou inválido");
}

static void test_trail_hdr(void)
{
    const char *json = "{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[{\"type\":\"trail3d\","
                       "\"color_ramp\":[[0.25,[6,0,0,1]],[0.75,[0,3,0,0]]]}]}";
    const char *erro = "linha 2: campo \"layers[0].color_ramp\" ausente ou inválido";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    const VfxTrail3d *t = &e.layers[0].as.trail3d;
    int rc = vfx_parse(json, &e, err, sizeof err);
    check(rc == 0, "parse de trail3d com rampa HDR float");
    if (!rc) {
        const VfxColor *s = t->color_ramp.samples;
        check(t->is_hdr && same_floats(t->hdr_scale, (float[]){6, 3, 1}, 3), "HDR guarda os máximos e usa 1 no canal zero");
        check(t->color_ramp.has_gradient && s[0].r == 255 && s[63].g == 255, "HDR conserva as extremidades");
        check(s[18].r == 237 && s[18].g == 18 && s[18].b == 0 && s[18].a == 237, "HDR interpola RGBA");
    }
    check_trail("\"color_ramp\":[[0,[1,2,3,1]],[1,\"#ffffff\"]]", erro);
    check_trail("\"color_ramp\":[[0,\"#ffffff\"],[1,[1,2,3,1]]]", erro);
    check_trail("\"color_ramp\":[[0,[1,2,3,1]],[0,[0,0,0,1]]]", erro);
    check_trail("\"color_ramp\":[[1.1,[1,2,3,1]]]", erro);
    check_trail("\"color_ramp\":[[0,[-1,2,3,1]]]", erro);
    check_trail("\"color_ramp\":[[0,[1,2,1000001,1]]]", erro);
    check_trail("\"color_ramp\":[[0,[1,2,3,1.00000001]]]", erro);
    check_trail("\"color_ramp\":[[0,[1,2,3]]]", erro);
    check_trail("\"color_ramp\":[[0,[1,1,1,1]],[0.06,[1,1,1,1]],[0.12,[1,1,1,1]],[0.18,[1,1,1,1]],[0.24,[1,1,1,1]],[0.3,[1,1,1,1]],[0.36,[1,1,1,1]],[0.42,[1,1,1,1]],[0.48,[1,1,1,1]],[0.54,[1,1,1,1]],[0.6,[1,1,1,1]],[0.66,[1,1,1,1]],[0.72,[1,1,1,1]],[0.78,[1,1,1,1]],[0.84,[1,1,1,1]],[0.9,[1,1,1,1]],[0.96,[1,1,1,1]]]", erro);
    rc = vfx_parse("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[{\"type\":\"trail3d\",\"color_ramp\":[[0,[0.25,0.5,0,1]]]}]}", &e, err, sizeof err);
    check(rc == 0 && e.layers[0].as.trail3d.hdr_scale[0] == 0.25f && e.layers[0].as.trail3d.hdr_scale[1] == 0.5f && e.layers[0].as.trail3d.hdr_scale[2] == 1.0f, "HDR sub-1 por canal");
}

int main(void)
{
    test_motion_raiz();
    test_motion_erros();
    test_trail_campos();
    test_trail_hdr();
    test_trail_padroes();
    test_trail_erros();
    test_defaults();
    test_explicit();
    test_nulls_and_other_mesh();
    test_texture_paths();
    test_errors();
    test_6c_campos();
    test_6c_campos_resto();
    test_6c_defaults();
    test_6c_erros();
    test_6c_erros_extra();
    test_6c_erro_raiz();
    test_6d_shader();
    test_6d_padroes();
    test_6d_scale_z();
    test_6d_erros();
    return ok ? 0 : 1;
}
