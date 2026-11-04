/* Fase 6H-H1, albedo e vértice em linear (GPU): a tabela da seção 1.4 do contrato, conferida contra um oráculo do próprio
 * teste (pow do libm sobre os texels do PNG original), o teto do tint (8) e a igualdade do srgb com e sem vertex_srgb.
 * Sem GPU, SKIP. A tolerância da tabela é ±2 (TOL) e não aumenta; o oráculo e a tabela batem em ±0,5. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "harness.h"

#define CENA 1024   /* quadrado: com fov 50 e a câmera do contrato, uma unidade de altura cobre 1024 px */
#define CENTRO 512
#define TOL 2       /* tolerância fixa (bilinear, half float, arredondamento): não aumentar */
#define RADIOS 4
#define MODOS 3     /* 0 = srgb, 1 = linear com vertex_srgb true, 2 = linear com vertex_srgb false */

/* Partícula de N1: um quad 1x1, parado na origem, com Beam01 aditiva. A câmera fica a 0,5/tan(25°) do quad. */
#define CABECA "{\"id\":\"n\",\"duration\":60,\"seed\":1,%s\"camera\":{\"position\":[0,0,1.0722535],\"target\":[0,0,0],\"fov\":50}," \
               "\"layers\":[{\"type\":\"particles3d\",\"life\":60,\"amount\":1,\"one_shot\":true,\"gravity\":[0,0,0]," \
               "\"speed\":{\"min\":0,\"max\":0},\"draw\":{\"mesh\":\"quad\",\"size\":[1,1]},%s}]}"
#define LINEAR "\"color_space\":\"linear\","
#define MAT_BEAM "\"color\":[4.5,3,2,1],\"material\":{\"texture\":\"demo/Textures/Beam01.png\",\"blend\":\"add\",\"cull\":\"disabled\""
#define COR_DO_TESTE_8 "\"color\":[8,8,8,1],\"material\":{\"texture\":\"demo/Textures/Beam01.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":true}"
#define COR_DO_TESTE_16 "\"color\":[16,16,16,1],\"material\":{\"texture\":\"demo/Textures/Beam01.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":true}"
#define COR_PRETA "\"color\":[0,0,0,1],\"material\":{\"texture\":\"demo/Textures/Beam01.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":true}"

static const int RAIOS[RADIOS] = {0, 300, 400, 430};
/* Tabela da seção 1.4 do contrato: (R, G, B) por raio e modo. O g dos raios é o alfa (= RGB) da textura. */
static const int TABELA[MODOS][RADIOS][3] = {
    {{255, 255, 255}, {253, 170, 113}, {17, 11, 8}, {3, 2, 1}},
    {{255, 255, 255}, {255, 255, 177}, {67, 40, 23}, {17, 7, 3}},
    {{255, 255, 255}, {169, 141, 117}, {21, 16, 11}, {3, 2, 1}},
};
static const double COR[3] = {4.5, 3, 2}; /* cor de MAT_BEAM */

static int ok = 1;
static Image beam;
static int carga_falhou;

static void ck(int cond, const char *what)
{
    if (!cond) {
        ok = 0;
        printf("FAIL %s\n", what);
    }
}

/* Oráculo do teste (não é o código de produção): s2l e l2s de C-H1-01/02 com pow do libm. */
static double clamp01(double x) { return x > 0 ? (x > 1 ? 1 : x) : 0; }

static double s2l_ref(double x)
{
    x = x > 0 ? x : 0;
    return x < 0.04045 ? x / 12.92 : pow((x + 0.055) / 1.055, 2.4);
}

static double l2s_ref(double x)
{
    x = clamp01(x);
    return x < 0.0031308 ? 12.92 * x : 1.055 * pow(x, 1 / 2.4) - 0.055;
}

/* Vértice de 8 bits: o byte de cor/8 (round) volta a ser cor/8 × 255/255, como o tint_of do vfx_3d.c. */
static double tint_ref(double cor)
{
    int b = (int)(cor / 8.0 * 255.0 + 0.5);
    return b / 255.0 * 8.0;
}

/* Canal em [0, 1] com albedo rgb, alfa a e tint v (cor do vértice já ×8). vtx = 1 converte o tint de sRGB. */
static double canal_ref(double rgb, double a, double v, int modo)
{
    if (modo == 0) return clamp01(rgb * v * a);
    return l2s_ref(s2l_ref(rgb) * (modo == 1 ? s2l_ref(v) : v) * a);
}

/* Cena de um JSON com a câmera de N1: o efeito no frame 0 sobre preto, pós para 8 bits, na ordem da tela. */
static Image render(const char *json)
{
    RenderTexture2D scene = LoadRenderTextureEx(CENA, CENA, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(CENA, CENA);
    Image img;
    if (vfx_load_json(json)) {
        printf("  carga: %s\n", vfx_last_error());
        carga_falhou = 1;
    }
    vfx_seek(0);
    BeginTextureMode(scene);
    ClearBackground(BLACK);
    vfx_draw(scene.texture, CENA, CENA);
    EndTextureMode();
    vfx_post_draw(scene, out);
    img = LoadImageFromTexture(out.texture);
    ImageFlipVertical(&img); /* a imagem de uma render texture vem de cabeça para baixo */
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return img;
}

static Color px(Image img, int x, int y) { return ((Color *)img.data)[y * img.width + x]; }

/* Texel do PNG original (1024 px) no raio r, na linha do centro: o mesmo texel que a GPU amostra no pixel. */
static Color texel(int r) { return px(beam, CENTRO + r, CENTRO); }

/* Compara um pixel com a tabela (±TOL) e com o oráculo (±0,5 entre os dois), canal a canal. */
static int confere(Color got, Color t, int i, int modo)
{
    int gotv[3] = {got.r, got.g, got.b}, ok_pixel = 1;
    for (int c = 0; c < 3; c++) {
        double rgb = (c == 0 ? t.r : c == 1 ? t.g : t.b) / 255.0;
        double ref = 255.0 * canal_ref(rgb, t.a / 255.0, tint_ref(COR[c]), modo);
        int tab = TABELA[modo][i][c];
        if (fabs(ref - tab) > 0.5 || abs(gotv[c] - tab) > TOL) {
            printf("  modo %d, r=%d, canal %d: obtido %d, tabela %d, oráculo %.2f\n", modo, RAIOS[i], c, gotv[c], tab, ref);
            ok_pixel = 0;
        }
    }
    return ok_pixel;
}

/* N1: a tabela, nos três modos (srgb, linear com vertex_srgb true e false), com a partícula do contrato. */
static int test_tabela(void)
{
    static const char *const CS[MODOS] = {"", LINEAR, LINEAR};
    static const char *const RESTO[MODOS] = {MAT_BEAM "}", MAT_BEAM ",\"vertex_srgb\":true}", MAT_BEAM ",\"vertex_srgb\":false}"};
    char json[1200];
    int ok_modo = 1;
    for (int m = 0; m < MODOS; m++) {
        Image img;
        snprintf(json, sizeof json, CABECA, CS[m], RESTO[m]);
        img = render(json);
        for (int i = 0; i < RADIOS; i++) ok_modo &= confere(px(img, CENTRO + RAIOS[i], CENTRO), texel(RAIOS[i]), i, m);
        UnloadImage(img);
    }
    ck(ok_modo, "N1 tabela de 1.4: srgb, linear com vertex_srgb e linear sem (±2 da GPU; oráculo ±0,5)");
    return ok_modo;
}

/* Teto (C-H1-03): o tint linear é s2l(8), não 8: no raio 430 (alfa 12/255), [8,8,8] dá o valor de s2l(8) e não o de 8.
 * [16,16,16] tem o mesmo pixel de [8,8,8] (o byte satura), e [0,0,0] dá preto. */
static int test_teto(void)
{
    char json[1200];
    Image a, b, z;
    Color p8, p16, p0, t = texel(430);
    int ok_teto;
    double ref8 = 255.0 * canal_ref(t.r / 255.0, t.a / 255.0, 8.0, 1);
    snprintf(json, sizeof json, CABECA, LINEAR, COR_DO_TESTE_8);
    a = render(json);
    snprintf(json, sizeof json, CABECA, LINEAR, COR_DO_TESTE_16);
    b = render(json);
    snprintf(json, sizeof json, CABECA, LINEAR, COR_PRETA);
    z = render(json);
    p8 = px(a, CENTRO + 430, CENTRO);
    p16 = px(b, CENTRO + 430, CENTRO);
    p0 = px(z, CENTRO + 430, CENTRO);
    ok_teto = fabs(p8.r - ref8) <= TOL && fabs(p8.g - ref8) <= TOL && fabs(p8.b - ref8) <= TOL;
    ck(ok_teto, "T-H1-N2 [8,8,8] no raio 430 segue s2l(8), não 8");
    if (!ok_teto) printf("  obtido (%d,%d,%d), oráculo %.2f\n", p8.r, p8.g, p8.b, ref8);
    ck(p16.r == p8.r && p16.g == p8.g && p16.b == p8.b, "T-H1-N2 [16,16,16] tem o pixel de [8,8,8] (teto do byte)");
    ck(p0.r == 0 && p0.g == 0 && p0.b == 0, "T-H1-N2 cor [0,0,0] dá preto");
    ck(px(a, CENTRO, CENTRO).r == 255, "T-H1-N2 [8,8,8] no centro (r=0) satura em 255");
    UnloadImage(a);
    UnloadImage(b);
    UnloadImage(z);
    return ok_teto;
}

/* Tira de 640x360 de um JSON (frames 0 e 12, ..., 48), em PNG; o buffer é copiado porque a tira seguinte o troca. */
static unsigned char *tira_png(const char *json, int *n)
{
    RenderTexture2D rt = LoadRenderTexture(WIDTH, HEIGHT);
    unsigned char *copia = NULL;
    *n = 0;
    if (vfx_load_json(json)) {
        printf("  carga: %s\n", vfx_last_error());
        carga_falhou = 1;
    }
    vfx_seek(0);
    BeginTextureMode(rt);
    ClearBackground(BLACK);
    vfx_draw(rt.texture, WIDTH, HEIGHT);
    EndTextureMode();
    *n = vfx_capture_strip(12, 0);
    if (*n > 0) {
        copia = malloc((size_t)*n);
        if (copia) memcpy(copia, vfx_strip_png(), (size_t)*n);
    }
    UnloadRenderTexture(rt);
    return copia;
}

/* N3: o srgb com e sem "vertex_srgb": true dá o mesmo PNG, byte a byte (o flag não tem efeito em srgb). */
static int test_srgb_sem_efeito(void)
{
    static const char *const RESTO[2] = {MAT_BEAM "}", MAT_BEAM ",\"vertex_srgb\":true}"};
    char json[1200];
    unsigned char *a, *b;
    int na, nb, igual;
    snprintf(json, sizeof json, CABECA, "", RESTO[0]);
    a = tira_png(json, &na);
    snprintf(json, sizeof json, CABECA, "", RESTO[1]);
    b = tira_png(json, &nb);
    igual = a && b && na > 0 && na == nb && memcmp(a, b, (size_t)na) == 0;
    ck(igual, "T-H1-N3 srgb com e sem vertex_srgb dá PNG idêntico, byte a byte");
    free(a);
    free(b);
    return igual;
}

int main(void)
{
    if (!gpu_open("test_linear_hdr")) return SKIP_CODE;
    beam = LoadImage("sprites/demo/Textures/Beam01.png");
    ImageFormat(&beam, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* Color por texel, como px() supõe */
    ck(beam.data != NULL && beam.width == 1024 && beam.height == 1024, "Beam01.png 1024x1024 para o oráculo");
    test_tabela();
    test_teto();
    test_srgb_sem_efeito();
    ck(!carga_falhou, "todas as cargas do teste foram aceitas");
    UnloadImage(beam);
    CloseWindow();
    return ok ? 0 : 1;
}
