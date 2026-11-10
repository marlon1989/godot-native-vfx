/* Lote TX1, textura da partícula em linear (GPU): o material padrão em color_space linear filtra a textura já em linear
 * (o Godot usa textura sRGB: a GPU converte cada texel antes de filtrar) e monta os mipmaps como o Godot, por média simples
 * 2x2 dos bytes em gama, sem ponderar pelo alfa. A textura é linha_fina.png (64x64, uma coluna branca opaca em x = 30 sobre
 * transparente 0,0,0,0) numa quad de 32 px na tela: 2 texels por pixel, LOD 1, e cada pixel cai no centro de um texel do
 * mipmap 1 (A) ou, com a câmera deslocada meio pixel, na fronteira entre dois (B). O oráculo é do próprio teste (libm, sem
 * ler o runtime): no mip 1 o texel da linha vale (255+0+255+0+2)/4 = 128 em rgb e em alfa. Em A o valor é só o conteúdo do
 * mip (pega mip ponderado por alfa e mip gerado em linear); em B é a interpolação em linear (pega o s2l depois do filtro).
 * srgb e a textura de uniform de shader do usuário seguem como antes. Sem GPU, SKIP. A tolerância é ±1 (TOL) e não aumenta. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "harness.h"

#define CENA 1024   /* quadrado: com fov 50 e a câmera abaixo, uma unidade de altura cobre 1024 px */
#define CENTRO 512
#define TOL 1
#define COLUNA 30   /* coluna branca de linha_fina.png */
#define LADO 64     /* lado de linha_fina.png */
#define PX_LINHA 511 /* pixel sobre o texel do mip 1 da coluna: a quad cobre de 496 a 528, e a coluna 30/31 cai em 496 + 15 */
#define MEIO_PX (0.5 / CENA) /* deslocamento da câmera que põe a quad meio pixel à direita */
#define MIP1 ((2 * 255 + 2) / 4) /* média simples 2x2 de (255, 0, 255, 0), arredondada: 128 */

#define CAB "{\"id\":\"t\",\"duration\":60,\"seed\":1,%s\"camera\":{\"position\":[%.10f,0,1.0722535]," \
            "\"target\":[%.10f,0,0],\"fov\":50},\"layers\":[{\"type\":\"particles3d\",\"life\":60,\"amount\":1," \
            "\"one_shot\":true,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0}," \
            "\"draw\":{\"mesh\":\"quad\",\"size\":[0.03125,0.03125]},\"color\":[1,1,1,1],\"material\":{%s}}]}"
#define LINEAR "\"color_space\":\"linear\","
#define MAT_LINHA "\"texture\":\"testes/linha_fina.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":false"
#define MAT_CINZA "\"texture\":\"testes/hdr_cinza.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":false"
#define MAT_USUARIO "\"shader\":\"s_textura\",\"texture\":\"testes/hdr_cinza.png\",\"blend\":\"add\",\"cull\":\"disabled\",\"vertex_srgb\":false"
/* Shader de usuário que amostra texture0 (como o FONTE_SEM de test_material3d.c): textura × fragColor, sem u_hdr. */
#define FONTE_USUARIO "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\nuniform sampler2D texture0;\n" \
                      "void main() { finalColor = texture(texture0, fragTexCoord) * fragColor; }\n"
#define MAT_SCROLL "\"shader\":\"godot_scroll\",\"cull\":\"disabled\",\"blend\":\"add\",\"vertex_srgb\":false," \
                   "\"uniforms\":{\"Speed\":[0,0],\"MainTex\":\"testes/hdr_cinza.png\",\"Mask\":\"testes/hdr_cinza.png\"}"

static int ok = 1;
static int carga_falhou;

static int ck(int cond, const char *what)
{
    if (!cond) {
        ok = 0;
        printf("FAIL %s\n", what);
    }
    return cond;
}

/* Oráculo do teste (não é o código de produção): s2l e l2s com pow do libm. */
static double clamp01(double x) { return x > 0 ? (x > 1 ? 1 : x) : 0; }

static double s2l_ref(double x) { return x < 0.04045 ? x / 12.92 : pow((x + 0.055) / 1.055, 2.4); }

static double l2s_ref(double x)
{
    x = clamp01(x);
    return x < 0.0031308 ? 12.92 * x : 1.055 * pow(x, 1 / 2.4) - 0.055;
}

/* Cena de um JSON no frame 0 sobre preto, com pós para 8 bits na ordem da tela; a câmera anda `dx` no eixo x. */
static Image render(const char *espaco, const char *mat, double dx)
{
    RenderTexture2D scene = LoadRenderTextureEx(CENA, CENA, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(CENA, CENA);
    char json[1400];
    Image img;
    snprintf(json, sizeof json, CAB, espaco, dx, dx, mat);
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

static Color px(Image img, int x) { return ((Color *)img.data)[CENTRO * img.width + x]; }

/* 1 = os três canais do pixel estão a ±TOL do valor do oráculo (a cor é branca: r = g = b). */
static int perto(Color got, double ref, const char *onde)
{
    int bom = fabs(got.r - ref) <= TOL && fabs(got.g - ref) <= TOL && fabs(got.b - ref) <= TOL;
    if (!bom) printf("  %s: obtido (%d,%d,%d), oráculo %.2f\n", onde, got.r, got.g, got.b, ref);
    return bom;
}

/* O oráculo supõe linha_fina.png assim: coluna 30 branca opaca, o resto transparente com rgb 0. */
static int test_fixture(void)
{
    Image img = LoadImage("sprites/testes/linha_fina.png");
    Color *p;
    int bom = img.data != NULL && img.width == LADO && img.height == LADO;
    if (bom) ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    p = img.data;
    for (int i = 0; bom && i < LADO * LADO; i++) {
        Color t = p[i];
        int linha = i % LADO == COLUNA;
        bom = linha ? (t.r == 255 && t.g == 255 && t.b == 255 && t.a == 255) : (t.r == 0 && t.g == 0 && t.b == 0 && t.a == 0);
    }
    UnloadImage(img);
    return ck(bom, "linha_fina.png: coluna 30 branca opaca, o resto transparente (0,0,0,0), 64x64");
}

/* A, linear: o pixel está no centro do texel do mip 1. Valor = s2l(128/255) × 128/255 (rgb em linear × alfa), e os
 * vizinhos (outros texels do mip 1, vazios) ficam pretos. Mip ponderado por alfa daria rgb 255; mip gerado em linear,
 * rgb 0,5. */
static int test_mip_linear(void)
{
    Image img = render(LINEAR, MAT_LINHA, 0);
    double v = MIP1 / 255.0, ref = 255.0 * l2s_ref(s2l_ref(v) * v);
    int bom = perto(px(img, PX_LINHA), ref, "A linear, pixel da linha");
    bom &= perto(px(img, PX_LINHA - 1), 0, "A linear, vizinho esquerdo");
    bom &= perto(px(img, PX_LINHA + 1), 0, "A linear, vizinho direito");
    UnloadImage(img);
    return ck(bom, "TX1-A linear: o texel do mip 1 é a média simples em gama (128), convertida a linear depois");
}

/* B, linear: com a câmera meio pixel à esquerda, a quad vai meio pixel à direita e os pixels 511 e 512 caem na fronteira
 * entre o texel da linha e um vazio: a interpolação em linear dá rgb = alfa = metade dos valores do texel, e o produto,
 * (s2l(128/255)/2) × (128/255/2). Filtrar em gama e converter depois dá s2l(v/2) × v/2, bem menor. */
static int test_interpolacao_linear(void)
{
    Image img = render(LINEAR, MAT_LINHA, -MEIO_PX);
    double v = MIP1 / 255.0, ref = 255.0 * l2s_ref(s2l_ref(v) / 2 * (v / 2));
    int bom = perto(px(img, PX_LINHA), ref, "B linear, pixel 511");
    bom &= perto(px(img, PX_LINHA + 1), ref, "B linear, pixel 512");
    bom &= perto(px(img, PX_LINHA - 1), 0, "B linear, pixel 510");
    bom &= perto(px(img, PX_LINHA + 2), 0, "B linear, pixel 513");
    UnloadImage(img);
    return ck(bom, "TX1-B linear: o filtro interpola os texels já em linear");
}

/* g do pixel de hdr_cinza.png (cinza uniforme, RGB sem alfa); -1 se não carregou ou não é RGB. */
static double cinza_g(void)
{
    Image cinza = LoadImage("sprites/testes/hdr_cinza.png");
    double g = cinza.data && cinza.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8 ? GetImageColor(cinza, 0, 0).r / 255.0 : -1;
    UnloadImage(cinza);
    return g;
}

/* srgb não muda: filtra em gama e o shader não converte. Oráculo: tx.rgb × tx.a × tint, com o tint do vértice (1/8 em byte,
 * ×8 no shader) como o tint_of do vfx_3d.c. A: textura uniforme (hdr_cinza.png, g = 64, alfa 1), sem depender do
 * arredondamento do mip que a GPU gera em RGBA8 (o GL não o especifica): pixel = g × tint. B: a linha, meio pixel à
 * direita: o pixel é metade do texel do mip 1 em rgb e em alfa; 127 ou 128 no mip muda o oráculo em menos de 0,3. */
static int test_srgb_igual(void)
{
    double v = MIP1 / 255.0, g = cinza_g(), tint = (int)(1.0 / 8.0 * 255.0 + 0.5) / 255.0 * 8.0;
    Image a = render("", MAT_CINZA, 0), b = render("", MAT_LINHA, -MEIO_PX);
    int bom = perto(px(a, PX_LINHA), 255.0 * clamp01(g * tint), "srgb A, cinza uniforme");
    bom &= perto(px(b, PX_LINHA), 255.0 * clamp01(v / 2 * (v / 2) * tint), "srgb B, pixel 511");
    bom &= perto(px(b, PX_LINHA + 1), 255.0 * clamp01(v / 2 * (v / 2) * tint), "srgb B, pixel 512");
    UnloadImage(a);
    UnloadImage(b);
    return ck(bom, "TX1 srgb: a textura segue em gama, filtrada em gama (cinza uniforme e meio pixel)");
}

/* Fonte de shaders/godot_scroll.fs, o arquivo real do projeto. */
static int carrega_scroll(void)
{
    static char fonte[8192];
    FILE *f = fopen("shaders/godot_scroll.fs", "rb");
    size_t n;
    if (!f) return 0;
    n = fread(fonte, 1, sizeof fonte - 1, f);
    fclose(f);
    fonte[n] = '\0';
    return vfx_load_shader("godot_scroll", fonte) == 0;
}

/* Textura de uniform de shader do usuário, em linear: segue RGBA8 em gama, lida crua (godot_scroll: alfa = main.r × mask.r).
 * hdr_cinza.png (cinza uniforme) dá (g/255)² em linear, e o pixel é l2s disso. Se a textura de uniform virasse a variante
 * linear (s2l), o alfa cairia para s2l(g/255)². */
static int test_uniform_linear(void)
{
    double g = cinza_g(), ref = 255.0 * l2s_ref(g * g);
    Image img;
    int bom;
    ck(g > 0, "hdr_cinza.png carrega como RGB sem alfa");
    ck(carrega_scroll(), "shader godot_scroll carrega");
    img = render(LINEAR, MAT_SCROLL, 0);
    bom = perto(px(img, PX_LINHA), ref, "uniform linear");
    UnloadImage(img);
    return ck(bom, "TX1 uniform: a textura de uniform do shader do usuário em linear segue crua (RGBA8 em gama)");
}

/* Shader do usuário em linear com `texture` preenchida: texture0 segue RGBA8 em gama, lida crua (o guarda de layer_texture).
 * A textura é uniforme (hdr_cinza.png, g = 64, alfa 1), então o mip não depende do arredondamento da GPU: o shader dá
 * rgb = g no espaço linear da cena e o pixel é l2s(g). Com a variante linear (s2l) sairia l2s(s2l(g)) = g. */
static int test_usuario_texture0_linear(void)
{
    Image img;
    double g = cinza_g(), ref = 255.0 * l2s_ref(g);
    int bom;
    ck(g > 0, "hdr_cinza.png carrega como RGB sem alfa");
    ck(vfx_load_shader("s_textura", FONTE_USUARIO) == 0, "shader de usuário com texture0 carrega");
    img = render(LINEAR, MAT_USUARIO, 0);
    bom = perto(px(img, PX_LINHA), ref, "usuário texture0, linear");
    UnloadImage(img);
    return ck(bom, "TX1 usuário: shader do usuário em linear com texture lê a textura RGBA8 em gama, crua");
}

/* PNG sem alfa (hdr_cinza.png: RGB, g = 64) como textura de partícula em linear: o ImageFormat para RGBA8 dá alfa 255. O
 * pixel é l2s(s2l(g) × 1) = g. Sem a conversão, load_linear leria os bytes RGB como RGBA e sairia bem mais escuro. */
static int test_png_sem_alfa(void)
{
    double g = cinza_g();
    Image img;
    int bom;
    ck(g > 0, "hdr_cinza.png carrega como RGB sem alfa");
    img = render(LINEAR, MAT_CINZA, 0);
    bom = perto(px(img, PX_LINHA), 255.0 * l2s_ref(s2l_ref(g)), "PNG sem alfa, linear");
    UnloadImage(img);
    return ck(bom, "TX1 PNG sem alfa em linear: rgb 64 com alfa 255 (ImageFormat para RGBA8)");
}

int main(void)
{
    if (!gpu_open("test_textura_linear")) return SKIP_CODE;
    if (test_fixture()) {
        test_mip_linear();
        test_interpolacao_linear();
        test_srgb_igual();
    }
    test_uniform_linear();
    test_usuario_texture0_linear();
    test_png_sem_alfa();
    ck(!carga_falhou, "todas as cargas do teste foram aceitas");
    CloseWindow();
    return ok ? 0 : 1;
}
