/* Fase 6B: parser das camadas 3D (particles3d, trail3d) e da câmera da raiz. Não usa GPU. */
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

static int same_floats(const float *a, const float *b, int n)
{
    for (int i = 0; i < n; i++)
        if (a[i] != b[i]) return 0;
    return 1;
}

/* particles3d e trail3d sem campos opcionais: identidade, life 0 (= duração), quad branco, blend alfa. */
static void test_defaults(void)
{
    const char *json =
        "{\"id\":\"a\",\"duration\":30,\"seed\":1,\"layers\":[\n"
        "{\"type\":\"particles3d\",\"start\":4},\n"
        "{\"type\":\"trail3d\",\"start\":5,\"transform\":[1,0,0,0,1,0,0,0,1,0,2,0],\"life\":12}]}";
    VfxEffect e;
    char err[VFX_ERR_LEN];
    check(vfx_parse(json, &e, err, sizeof err) == 0, "parse de particles3d e trail3d");
    check(e.layer_count == 2, "layer_count 2");
    const VfxParticles3d *p = &e.layers[0].as.particles3d;
    check(e.layers[0].type == VFX_LAYER_PARTICLES3D && e.layers[0].start == 4, "tipo/start particles3d");
    check(same_floats(p->transform, IDENTIDADE, 12), "transform padrão = identidade");
    check(p->life == 0, "life ausente = 0 (duração do efeito)");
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
        "{\"type\":\"particles3d\",\"draw\":{\"mesh\":\"demo/Models/Ring.obj\",\"size\":[5,5]}},"
        "{\"type\":\"particles3d\",\"draw\":null,\"material\":{\"texture\":null}}]}";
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
             "{\"type\":\"particles3d\",\"material\":{\"texture\":%s}}]}", json_tex);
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

static void test_errors(void)
{
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"trail3d\",\"transform\":[1,0,0,0,1,0,0,0,1,0,0]}]}",
                "linha 2: campo \"layers[0].transform\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"particles3d\",\"transform\":[1,0,0,0,1,0,0,0,1,0,1e400,0]}]}",
                "linha 2: campo \"layers[0].transform\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"particles3d\",\"transform\":[1,0,0,0,1,0,0,0,1,0,2000000,0]}]}",
                "linha 2: campo \"layers[0].transform\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"layers\":[\n"
                "{\"type\":\"particles3d\",\"life\":0}]}",
                "linha 2: campo \"layers[0].life\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"camera\":{\"fov\":0},\"layers\":[]}",
                "linha 1: campo \"camera.fov\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"camera\":{\"fov\":180},\"layers\":[]}",
                "linha 1: campo \"camera.fov\" ausente ou inválido");
    check_error("{\"id\":\"a\",\"duration\":5,\"seed\":1,\"camera\":{\"position\":[1,2]},\"layers\":[]}",
                "linha 1: campo \"camera.position\" ausente ou inválido");
}

int main(void)
{
    test_defaults();
    test_explicit();
    test_nulls_and_other_mesh();
    test_texture_paths();
    test_errors();
    return ok ? 0 : 1;
}
