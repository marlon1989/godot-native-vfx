#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "harness.h"

#define CENA 1024
#define CENTRO 512
#define TOL 2
#define RADIOS 4
#define MODOS 3

#define CABECA "{\"id\":\"n\",\"duration\":60,\"seed\":1,%s\"camera\":{\"position\":[0,0,1.0722535],\"target\":[0,0,0],\"fov\":50}," \
               "\"layers\":[{\"type\":\"particles3d\",\"life\":60,\"amount\":1,\"one_shot\":true,\"gravity\":[0,0,0]," \
               "\"speed\":{\"min\":0,\"max\":0},\"draw\":{\"mesh\":\"quad\",\"size\":[1,1]},%s}]}"
#define LINEAR "\"color_space\":\"linear\","
#define MAT_BEAM "\"color\":[4.5,3,2,1],\"material\":{\"texture\":\"testes/bandas_h3.png\",\"blend\":\"add\",\"cull\":\"disabled\""
#define COR_DO_TESTE_8 "\"color\":[8,8,8,1],\"material\":{\"texture\":\"testes/bandas_h3.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":true}"
#define COR_PRETA "\"color\":[0,0,0,1],\"material\":{\"texture\":\"testes/bandas_h3.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":true}"
#define COR_FAISCA "\"color\":[5.5,3,2,1],\"material\":{\"texture\":\"testes/bandas_h3.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":true}"

static const int RAIOS[RADIOS] = {128, 384, 640, 896};
static const int TABELA[MODOS][RADIOS][3] = {
    {{255, 255, 255}, {253, 170, 113}, {17, 11, 8}, {3, 2, 1}},
    {{255, 255, 255}, {255, 255, 255}, {255, 215, 75}, {217, 75, 21}},
    {{255, 255, 255}, {255, 255, 177}, {67, 40, 22}, {17, 7, 3}},
};
static const double COR[3] = {4.5, 3, 2};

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

static double tint_ref(double cor)
{
    int b = (int)(cor / 8.0 * 255.0 + 0.5);
    return b / 255.0 * 8.0;
}

static double base_ref(double cor) { return s2l_ref(cor > 0 ? (cor > 8 ? 8 : cor) : 0); }

static double canal_ref(double rgb, double a, double cor, int modo)
{
    double tint;
    if (modo == 0) return clamp01(rgb * tint_ref(cor) * a);
    tint = base_ref(cor);
    if (modo == 1) tint = fmin(s2l_ref(tint), 65504.0);
    return l2s_ref(s2l_ref(rgb) * tint * a);
}

static double lin_sem_teto(double rgb, double a, double cor) { return s2l_ref(rgb) * s2l_ref(base_ref(cor)) * a; }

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
    ImageFlipVertical(&img);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return img;
}

static Color px(Image img, int x, int y) { return ((Color *)img.data)[y * img.width + x]; }

static Color texel(int x) { return px(beam, x * beam.width / CENA, beam.height / 2); }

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

static int test_teto(void)
{
    char json[1200];
    Image a, z;
    Color p8, p0, t = texel(RAIOS[3]);
    int ok_teto;
    double ref8 = 255.0 * canal_ref(t.r / 255.0, t.a / 255.0, 8.0, 1);
    snprintf(json, sizeof json, CABECA, LINEAR, COR_DO_TESTE_8);
    a = render(json);
    snprintf(json, sizeof json, CABECA, LINEAR, COR_PRETA);
    z = render(json);
    p8 = px(a, RAIOS[3], CENTRO);
    p0 = px(z, RAIOS[3], CENTRO);
    ok_teto = fabs(p8.r - ref8) <= TOL && fabs(p8.g - ref8) <= TOL && fabs(p8.b - ref8) <= TOL;
    ck(ok_teto, "T-H1-N2 [8,8,8] no raio 896 segue o tint de H3 (teto 65504), não 1024 nem 8");
    if (!ok_teto) printf("  obtido (%d,%d,%d), oráculo %.2f\n", p8.r, p8.g, p8.b, ref8);
    ck(p0.r == 0 && p0.g == 0 && p0.b == 0, "T-H1-N2 cor [0,0,0] dá preto");
    ck(px(a, RAIOS[0], CENTRO).r == 255, "T-H1-N2 [8,8,8] na faixa de 255 satura em 255");
    UnloadImage(a);
    UnloadImage(z);
    return ok_teto;
}

static int test_faisca(void)
{
    char json[1200];
    Image img;
    Color p, t = texel(RAIOS[3]);
    double lr = lin_sem_teto(t.r / 255.0, t.a / 255.0, 5.5), lg = lin_sem_teto(t.g / 255.0, t.a / 255.0, 3.0);
    double r = 255.0 * l2s_ref(lr), g = 255.0 * l2s_ref(lg);
    int ok_px;
    snprintf(json, sizeof json, CABECA, LINEAR, COR_FAISCA);
    img = render(json);
    p = px(img, RAIOS[3], CENTRO);
    UnloadImage(img);
    ok_px = fabs(p.r - r) <= TOL && fabs(p.g - g) <= TOL;
    if (!ok_px) printf("  obtido (%d,%d), oráculo (%.2f,%.2f)\n", p.r, p.g, r, g);
    ck(ok_px, "T-K1 faísca [5.5,3,2] vertex_srgb no raio 896: R e G do oráculo sem teto (±2)");
    return ok_px;
}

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
    ImageFormat(&beam, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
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
