/* C-H1-03: o ROP AMD medido preserva a frente opaca sobre +Inf. Não há sanitização em src/: limitar o fragmento não
 * limita a soma do ROP; corrigir um destino já inválido exigiria ler/copiar o FBO do chamador entre desenhos. O teste
 * exige a frente intacta e mede também a saturação da soma real (65504 neste driver, não necessariamente +Inf).
 * Rodar só os testes novos: build/desktop/test_linear_post.exe --blend-inf. */
#include "rlgl.h"

static float blend_alpha;
static unsigned short blend_before, blend_after;

static void blend_driver(void)
{
    typedef const unsigned char *(*StringFn)(unsigned int);
    StringFn get_string = (StringFn)rlGetProcAddress("glGetString");
    ck(get_string != NULL, "C-H1-03 identificacao do driver disponivel");
    if (get_string) printf("C-H1-03 Desktop API=GL3.3 vendor=%s renderer=%s version=%s\n",
                           get_string(0x1f00), get_string(0x1f01), get_string(0x1f02));
}

/* G half float literal: 7c00 = +Inf, 7bff = 65504. Faz flush antes de ler; nunca converte para RGBA8 na CPU. */
static unsigned short blend_raw(void)
{
    unsigned short *data, g;
    rlDrawRenderBatchActive();
    data = rlReadTexturePixels(blend_scene.id, WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    ck(data != NULL, "C-H1-03 leitura half float disponivel");
    if (!data) return 0;
    g = data[4 * ((HEIGHT - 1 - 180) * WIDTH + 320) + 1];
    MemFree(data);
    return g;
}

static void cena_blend_inf(void)
{
    const float c[3] = {0.1f, 0.2f, 0.4f};
    pixel_shader(inf_sh, 320, 180);
    blend_before = blend_raw();
    SetShaderValue(hdr, GetShaderLocation(hdr, "u_c"), c, SHADER_UNIFORM_VEC3);
    SetShaderValue(hdr, GetShaderLocation(hdr, "u_a"), &blend_alpha, SHADER_UNIFORM_FLOAT);
    BeginBlendMode(BLEND_ALPHA);
    pixel_shader(hdr, 320, 180);
    EndBlendMode();
    blend_after = blend_raw();
}

/* Oráculo independente do encode de produção: mistura finita em R/B, destino infinito em G, alpha não separado. */
static void test_blend_inf(void)
{
    const float alphas[] = {1.0f, 0.5f, 0.0f};
    char json[400];
    blend_driver();
    monta(json, sizeof json, LIN, "");
    for (int i = 0; i < 3; i++) {
        blend_alpha = alphas[i];
        Image img = render(json, cena_blend_inf);
        Color c = px(img, 320, 180);
        int want_g = i == 0 ? enc(0.2) : 255;
        int want_a = i == 1 ? 191 : 255;
        printf("C-H1-03 Desktop GL3.3 alpha=%.1f G_before=0x%04x G_after=0x%04x encode=(%u,%u,%u,%u)\n",
               blend_alpha, blend_before, blend_after, c.r, c.g, c.b, c.a);
        ck(blend_before == 0x7c00, "C-H1-03 destino realmente +Inf antes do blend");
        ck(abs(c.g - want_g) <= 1, "C-H1-03 alpha sobre +Inf preserva G da frente opaca / HDR parcial");
        ck(abs(c.r - enc(0.1 * blend_alpha + 0.3 * (1 - blend_alpha))) <= 1 &&
           abs(c.b - enc(0.4 * blend_alpha + 0.3 * (1 - blend_alpha))) <= 1 && c.a == want_a,
           "C-H1-03 R/B finitos e alfa (SRC_ALPHA, ONE_MINUS_SRC_ALPHA)");
        ck(i == 0 ? (blend_after & 0x7c00) != 0x7c00 : blend_after == 0x7c00,
           "C-H1-03 frente opaca finita; alpha parcial/zero mantem +Inf");
        UnloadImage(img);
    }
}

#define BLEND_PART "\"type\":\"particles3d\",\"life\":60,\"one_shot\":true,\"explosiveness\":1," \
                   "\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},\"draw\":{\"mesh\":\"quad\",\"size\":[1,1]},"
#define BLEND_ADD "{" BLEND_PART "\"amount\":%d,\"color\":[0,6.7,0,1]," \
                  "\"material\":{\"blend\":\"add\",\"vertex_srgb\":true,\"cull\":\"disabled\",\"priority\":0}}"

static void cena_blend_layers(void)
{
    vfx_draw(sprite, WIDTH, HEIGHT);
    blend_after = blend_raw();
}

static void blend_layers_json(char *json, size_t n, float alpha, int amount)
{
    char front[800] = "";
    if (alpha >= 0) snprintf(front, sizeof front, ",{" BLEND_PART "\"amount\":1,\"color\":[0.1,0.2,0.4,%.1f],"
                            "\"material\":{\"blend\":\"alpha\",\"cull\":\"disabled\",\"priority\":1}}", alpha);
    snprintf(json, n, "{\"id\":\"inf\",\"duration\":60,\"seed\":1," LIN
             "\"camera\":{\"position\":[0,0,1.0722535],\"target\":[0,0,0],\"fov\":50},\"layers\":[" BLEND_ADD "%s]}", amount, front);
}

static double blend_s2l(double x)
{
    return x <= 0.0 ? 0.0 : (x < 0.04045 ? x / 12.92 : pow((x + 0.055) / 1.055, 2.4));
}

/* Controle com uma partícula finita > 32768; duas coincidentes excedem 65504, seguidas da camada alpha por priority. */
static void test_blend_layers(void)
{
    const float alphas[] = {-2.0f, -1.0f, 1.0f, 0.5f, 0.0f};
    char json[2400];
    for (int i = 0; i < 5; i++) {
        float a = i == 3 ? 128.0f / 255.0f : (i == 2 ? 1.0f : 0.0f);
        blend_layers_json(json, sizeof json, alphas[i], i == 0 ? 1 : 2);
        Image img = render(json, cena_blend_layers);
        Color c = px(img, 320, 180);
        printf("C-H1-03 particles3d front=%.1f G_raw=0x%04x encode=(%u,%u,%u,%u)\n",
               alphas[i], blend_after, c.r, c.g, c.b, c.a);
        ck(abs(c.r - enc(blend_s2l(0.1) * a)) <= 1 && abs(c.b - enc(blend_s2l(0.4) * a)) <= 1 &&
           abs(c.g - (i == 2 ? enc(blend_s2l(0.2)) : 255)) <= 1 && c.a == 255,
           "C-H1-03 duas camadas reais: frente opaca intacta, HDR parcial/zero saturado");
        if (i == 0) ck(blend_after > 0x7800 && blend_after < 0x7bff,
                       "C-H1-03 uma particula e finita, duas excedem 65504");
        if (i == 1) ck(blend_after == 0x7bff || blend_after == 0x7c00,
                       "C-H1-03 soma aditiva real atinge 65504 ou +Inf");
        UnloadImage(img);
    }
}
