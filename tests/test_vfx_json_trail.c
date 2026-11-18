/* Parser de trail3d: campos explícitos, padrões, erros e rampa HDR. Não usa GPU. */
#include <stdio.h>
#include <string.h>
#include "vfx.h"

static int ok = 1;

static void check(int cond, const char *what)
{
    if (cond) return;
    printf("FAIL %s\n", what);
    ok = 0;
}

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
    test_trail_campos();
    test_trail_hdr();
    test_trail_padroes();
    test_trail_erros();
    return ok ? 0 : 1;
}
