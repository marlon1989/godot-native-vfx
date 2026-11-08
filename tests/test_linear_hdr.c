/* Fase 6H-H1/H3, albedo e vértice em linear (GPU): a tabela de N1 conferida contra um oráculo do próprio teste (pow do
 * libm sobre os texels de bandas_h3.png, 256 px, sem redução pelo runtime), o teto do tint (65504, o máximo do half float,
 * depois da 2a conversão: C-H3-07), a faísca [5.5,3,2] vermelha (T-K1) e a igualdade do srgb com e sem vertex_srgb. Em linear, H3 (dupla conversão). Sem GPU, SKIP. A tolerância da tabela é ±2 (TOL) e não aumenta; o
 * oráculo e a tabela batem em ±0,5. */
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

/* Partícula de N1: um quad 1x1, parado na origem, com bandas_h3.png aditiva. A câmera fica a 0,5/tan(25°) do quad. */
#define CABECA "{\"id\":\"n\",\"duration\":60,\"seed\":1,%s\"camera\":{\"position\":[0,0,1.0722535],\"target\":[0,0,0],\"fov\":50}," \
               "\"layers\":[{\"type\":\"particles3d\",\"life\":60,\"amount\":1,\"one_shot\":true,\"gravity\":[0,0,0]," \
               "\"speed\":{\"min\":0,\"max\":0},\"draw\":{\"mesh\":\"quad\",\"size\":[1,1]},%s}]}"
#define LINEAR "\"color_space\":\"linear\","
#define MAT_BEAM "\"color\":[4.5,3,2,1],\"material\":{\"texture\":\"testes/bandas_h3.png\",\"blend\":\"add\",\"cull\":\"disabled\""
#define COR_DO_TESTE_8 "\"color\":[8,8,8,1],\"material\":{\"texture\":\"testes/bandas_h3.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":true}"
#define COR_DO_TESTE_16 "\"color\":[16,16,16,1],\"material\":{\"texture\":\"testes/bandas_h3.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":true}"
#define COR_PRETA "\"color\":[0,0,0,1],\"material\":{\"texture\":\"testes/bandas_h3.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":true}"
#define COR_FAISCA "\"color\":[5.5,3,2,1],\"material\":{\"texture\":\"testes/bandas_h3.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":true}"

/* Posições (x, y = centro) de quatro faixas de bandas_h3.png (256 px, esticada no quad de 1024): 255, 120, 31 e 12. */
static const int RAIOS[RADIOS] = {128, 384, 640, 896};
/* Tabela: (R, G, B) por raio e modo. O cinza dos raios é o RGB = alfa da textura (faixa de bandas_h3.png; a Beam01 é reduzida a 512 px pelo load_3d e não serve de oráculo). srgb é o do H1; os dois
 * linear são o H3 (C-H3-04: s2l(rgb) × base × alfa, com teto 65504 no vertex_srgb), calculados por canal_ref deste teste. */
static const int TABELA[MODOS][RADIOS][3] = {
    {{255, 255, 255}, {253, 170, 113}, {17, 11, 8}, {3, 2, 1}},
    {{255, 255, 255}, {255, 255, 255}, {255, 215, 75}, {217, 75, 21}},
    {{255, 255, 255}, {255, 255, 177}, {67, 40, 22}, {17, 7, 3}},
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

/* srgb: o vértice leva cor/8 em byte (round), e o shader volta ×8, como o tint_of do vfx_3d.c. */
static double tint_ref(double cor)
{
    int b = (int)(cor / 8.0 * 255.0 + 0.5);
    return b / 255.0 * 8.0;
}

/* Linear (C-H3-02): a cor-base é s2l do canal limitado a [0, 8]; o vértice da partícula de N1 não tem rampa (1). */
static double base_ref(double cor) { return s2l_ref(cor > 0 ? (cor > 8 ? 8 : cor) : 0); }

/* Canal em [0, 1] com albedo rgb, alfa a e cor da camada. srgb: rgb × tint × a. Linear (C-H3-04): s2l(rgb) × tint × a, com
 * tint = base (vertex_srgb false) ou min(s2l(base), 65504) (vertex_srgb true, C-H3-07: o máximo do half float). */
static double canal_ref(double rgb, double a, double cor, int modo)
{
    double tint;
    if (modo == 0) return clamp01(rgb * tint_ref(cor) * a);
    tint = base_ref(cor);
    if (modo == 1) tint = fmin(s2l_ref(tint), 65504.0);
    return l2s_ref(s2l_ref(rgb) * tint * a);
}

/* T-K1, oráculo sem teto (como o Godot): o valor linear antes do encode, s2l(rgb) × s2l(base) × alfa. */
static double lin_sem_teto(double rgb, double a, double cor) { return s2l_ref(rgb) * s2l_ref(base_ref(cor)) * a; }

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

/* Texel da faixa em x (tela de 1024 px sobre a textura de 256): o mesmo texel que a GPU amostra no pixel, sem redução. */
static Color texel(int x) { return px(beam, x * beam.width / CENA, beam.height / 2); }

/* Compara um pixel com a tabela (±TOL) e com o oráculo (±0,5 entre os dois), canal a canal. */
static int confere(Color got, Color t, int i, int modo)
{
    int gotv[3] = {got.r, got.g, got.b}, ok_pixel = 1;
    for (int c = 0; c < 3; c++) {
        double rgb = (c == 0 ? t.r : c == 1 ? t.g : t.b) / 255.0;
        double ref = 255.0 * canal_ref(rgb, t.a / 255.0, COR[c], modo);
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
        for (int i = 0; i < RADIOS; i++) ok_modo &= confere(px(img, RAIOS[i], CENTRO), texel(RAIOS[i]), i, m);
        UnloadImage(img);
    }
    ck(ok_modo, "N1 tabela de 1.4: srgb, linear com vertex_srgb e linear sem (±2 da GPU; oráculo ±0,5)");
    return ok_modo;
}

/* Teto (C-H1-03, H3): a cor-base linear é s2l(8) = 131,4 e o tint vertex_srgb é min(s2l(131,4), 65504) = 65504. No raio 896
 * (alfa 12/255) o oráculo dá 255: um teto de 1024 daria 117 e o tint 131,4 (sem a 2a conversão), 42. Com bandas_h3.png o 65504
 * não se separa de 107 061 (os dois saturam): quem separa é R7 em test_linear_color (alfa 3/255). [16,16,16] tem o pixel de
 * [8,8,8] (o teto da cor da camada; o caso sem saturar é R5/R6), e [0,0,0] dá preto. */
static int test_teto(void)
{
    char json[1200];
    Image a, b, z;
    Color p8, p16, p0, t = texel(RAIOS[3]);
    int ok_teto;
    double ref8 = 255.0 * canal_ref(t.r / 255.0, t.a / 255.0, 8.0, 1);
    snprintf(json, sizeof json, CABECA, LINEAR, COR_DO_TESTE_8);
    a = render(json);
    snprintf(json, sizeof json, CABECA, LINEAR, COR_DO_TESTE_16);
    b = render(json);
    snprintf(json, sizeof json, CABECA, LINEAR, COR_PRETA);
    z = render(json);
    p8 = px(a, RAIOS[3], CENTRO);
    p16 = px(b, RAIOS[3], CENTRO);
    p0 = px(z, RAIOS[3], CENTRO);
    ok_teto = fabs(p8.r - ref8) <= TOL && fabs(p8.g - ref8) <= TOL && fabs(p8.b - ref8) <= TOL;
    ck(ok_teto, "T-H1-N2 [8,8,8] no raio 896 segue o tint de H3 (teto 65504), não 1024 nem 8");
    if (!ok_teto) printf("  obtido (%d,%d,%d), oráculo %.2f\n", p8.r, p8.g, p8.b, ref8);
    ck(p16.r == p8.r && p16.g == p8.g && p16.b == p8.b, "T-H1-N2 [16,16,16] tem o pixel de [8,8,8] (teto do byte)");
    ck(p0.r == 0 && p0.g == 0 && p0.b == 0, "T-H1-N2 cor [0,0,0] dá preto");
    ck(px(a, RAIOS[0], CENTRO).r == 255, "T-H1-N2 [8,8,8] na faixa de 255 satura em 255");
    UnloadImage(a);
    UnloadImage(b);
    UnloadImage(z);
    return ok_teto;
}

/* T-K1: R/G linear do pixel (decodificado com s2l) numa faixa de ±TOL bytes por canal; 1 = contém a razão do oráculo. */
static int razao_casa(Color p, double razao_ref)
{
    double lo = s2l_ref((p.r - TOL) / 255.0) / s2l_ref((p.g + TOL) / 255.0);
    double hi = s2l_ref(fmin(p.r + TOL, 255) / 255.0) / s2l_ref((p.g - TOL) / 255.0);
    if (lo <= razao_ref && razao_ref <= hi) return 1;
    printf("  R/G linear do pixel em [%.2f, %.2f], oráculo %.2f\n", lo, hi, razao_ref);
    return 0;
}

/* T-K1 (C-H3-07, teto 65504): a faísca [5.5,3,2] com vertex_srgb fica vermelha como no Godot. Sem teto, o tint é
 * s2l(s2l(5,5)) = 12 610 e s2l(s2l(3)) = 405,9 (R/G = 31); um teto de 1024 deixa R/G = 2,5 (amarela). Em bandas_h3.png o R
 * satura em todas as faixas (12 610 × s2l(12/255) × 12/255 = 2,18 > 1), então o ponto é o de alfa mais baixo (raio 896): o
 * R é 255 e o G, 75; a razão do pixel é a do oráculo com a saturação do encode, min(R lin, 1) / G lin = 14,2. */
static int test_faisca(void)
{
    char json[1200];
    Image img;
    Color p, t = texel(RAIOS[3]);
    double lr = lin_sem_teto(t.r / 255.0, t.a / 255.0, 5.5), lg = lin_sem_teto(t.g / 255.0, t.a / 255.0, 3.0);
    double r = 255.0 * l2s_ref(lr), g = 255.0 * l2s_ref(lg);
    int ok_px, ok_razao;
    snprintf(json, sizeof json, CABECA, LINEAR, COR_FAISCA);
    img = render(json);
    p = px(img, RAIOS[3], CENTRO);
    UnloadImage(img);
    ok_px = fabs(p.r - r) <= TOL && fabs(p.g - g) <= TOL;
    if (!ok_px) printf("  obtido (%d,%d), oráculo (%.2f,%.2f)\n", p.r, p.g, r, g);
    ck(ok_px, "T-K1 faísca [5.5,3,2] vertex_srgb no raio 896: R e G do oráculo sem teto (±2)");
    ok_razao = razao_casa(p, fmin(lr, 1.0) / fmin(lg, 1.0));
    ck(ok_razao, "T-K1 faísca [5.5,3,2]: R/G linear do pixel é a do oráculo sem teto (com a saturação do encode)");
    return ok_px && ok_razao;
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
    beam = LoadImage("sprites/testes/bandas_h3.png");
    ImageFormat(&beam, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* Color por texel, como px() supõe */
    ck(beam.data != NULL && beam.width == 256 && beam.height == 256, "bandas_h3.png 256x256 para o oráculo");
    test_tabela();
    test_teto();
    test_faisca();
    test_srgb_sem_efeito();
    ck(!carga_falhou, "todas as cargas do teste foram aceitas");
    UnloadImage(beam);
    CloseWindow();
    return ok ? 0 : 1;
}
