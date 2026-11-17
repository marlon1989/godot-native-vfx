/* Fase 6H-H1, pós-processamento linear (GPU): o encode para sRGB vale com e sem glow, com screen (passe e shake), na tira,
 * no palco, para NaN e Inf, e a cadeia float se recria quando o formato muda (srgb -> linear -> srgb). Os esperados são
 * l2s(cena) pela fórmula de C-H1-02, com pow do libm (oráculo do teste). Sem GPU, SKIP. Tolerância ±1 (8 bits). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "harness.h"

#define LIN "\"color_space\":\"linear\","
#define GLOW_ON "\"glow\":{\"enabled\":true,\"threshold\":1,\"scale\":1.5,\"intensity\":1,\"levels\":[1,0]},"
#define GLOW_NOOP "\"glow\":{\"enabled\":true,\"threshold\":1000000,\"scale\":1.5,\"intensity\":1,\"levels\":[1,0]},"
#define PASSA "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\nuniform sampler2D texture0;\n" \
              "void main() { finalColor = texture(texture0, fragTexCoord) * fragColor; }\n"
/* Cor HDR em uniform: cor (u_c) e alfa (u_a) do bloco desenhado. */
#define HDR_FS "#version 330\nin vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\n" \
               "uniform vec3 u_c;\nuniform float u_a;\nvoid main() { finalColor = vec4(u_c, u_a); }\n"
/* G = NaN; G = Inf: um pixel inválido na cena half float, com R = B = 0,3. */
#define NAN_FS "#version 330\nin vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\n" \
               "void main() { finalColor = vec4(0.3, uintBitsToFloat(0x7fc00000u), 0.3, 1.0); }\n"
#define INF_FS "#version 330\nin vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\n" \
               "void main() { finalColor = vec4(0.3, uintBitsToFloat(0x7f800000u), 0.3, 1.0); }\n"
/* Partícula de N1 (640x360, duração 60): quad 1x1 com Beam01 aditiva, cor [4.5, 3, 2]. */
#define PARTICULA "{\"id\":\"p\",\"duration\":60,\"seed\":1," LIN "\"camera\":{\"position\":[0,0,1.0722535],\"target\":[0,0,0],\"fov\":50}," \
                  "\"layers\":[{\"type\":\"particles3d\",\"life\":60,\"amount\":1,\"one_shot\":true,\"gravity\":[0,0,0]," \
                  "\"speed\":{\"min\":0,\"max\":0},\"color\":[4.5,3,2,1],\"draw\":{\"mesh\":\"quad\",\"size\":[1,1]}," \
                  "\"material\":{\"texture\":\"demo/Textures/Beam01.png\",\"blend\":\"add\",\"cull\":\"disabled\"}}]}"

static int ok = 1;
static int carga_falhou;
static Shader hdr, nan_sh, inf_sh, zero_g_sh;
#define ZERO_G_FS "#version 330\nin vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\n" \
                  "void main() { finalColor = vec4(0.3, 0.0, 0.3, 1.0); }\n"
static Texture2D sprite, blend_scene;

static void ck(int cond, const char *what)
{
    if (!cond) {
        ok = 0;
        printf("FAIL %s\n", what);
    }
}

/* Oráculo do teste: l2s de C-H1-02 com pow do libm, em 0..255 arredondado. */
static int enc(double lin)
{
    double x = lin > 0 ? (lin > 1 ? 1 : lin) : 0;
    double s = x < 0.0031308 ? 12.92 * x : 1.055 * pow(x, 1 / 2.4) - 0.055;
    return (int)(255.0 * s + 0.5);
}

static Color px(Image img, int x, int y) { return ((Color *)img.data)[y * img.width + x]; }

static int perto(Color c, int want, int tol)
{
    return abs(c.r - want) <= tol && abs(c.g - want) <= tol && abs(c.b - want) <= tol;
}

/* Bloco de cor linear v (cinza) no retângulo r, com o shader HDR. */
static void bloco(Rectangle r, float v)
{
    const float c[3] = {v, v, v}, a = 1.0f;
    SetShaderValue(hdr, GetShaderLocation(hdr, "u_c"), c, SHADER_UNIFORM_VEC3);
    SetShaderValue(hdr, GetShaderLocation(hdr, "u_a"), &a, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(hdr);
    DrawRectangleRec(r, WHITE);
    EndShaderMode();
}

/* Pixel com o shader dado (NaN ou Inf), 1x1. */
static void pixel_shader(Shader sh, int x, int y)
{
    BeginShaderMode(sh);
    DrawRectangle(x, y, 1, 1, WHITE);
    EndShaderMode();
}

/* Cenas do teste. Todas em 640x360 (WIDTH, HEIGHT). */
static void cena_dois(void)
{
    bloco((Rectangle){0, 0, WIDTH / 2, HEIGHT}, 0.5f);
    bloco((Rectangle){WIDTH / 2, 0, WIDTH / 2, HEIGHT}, 0.001f);
}

static void cena_clamp(void)
{
    bloco((Rectangle){0, 0, WIDTH / 2, HEIGHT}, 1.5f);
    bloco((Rectangle){WIDTH / 2, 0, WIDTH / 2, HEIGHT}, 40.0f);
}

static void cena_nan(void)
{
    bloco((Rectangle){0, 0, WIDTH, HEIGHT}, 0.3f);
    pixel_shader(nan_sh, 320, 180);
    pixel_shader(inf_sh, 330, 180);
}

/* Bloco 8x8 de cor 4 em x 300..307 e um pixel em x = 310: com NaN ou com 0,3 (a mesma cena, sem o NaN no outro caso). */
static void cena_halo(int com_nan)
{
    DrawRectangle(0, 0, WIDTH, HEIGHT, BLACK);
    bloco((Rectangle){300, 176, 8, 8}, 4.0f);
    if (com_nan) pixel_shader(nan_sh, 310, 180);
    else pixel_shader(zero_g_sh, 310, 180); /* R e B = 0,3 como o NaN_FS; G = 0 (o NaN só troca G) */
}

static void cena_halo_nan(void) { cena_halo(1); }
static void cena_halo_sem(void) { cena_halo(0); }
static void cena_stage(void) { stage_draw(sprite, WIDTH, HEIGHT); }

/* Cena half float (desenhada por `draw`) com o efeito json, pós para 8 bits: a imagem sai na ordem da tela. */
static Image render(const char *json, void (*draw)(void))
{
    RenderTexture2D scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(WIDTH, HEIGHT);
    Image img;
    if (vfx_load_json(json)) {
        printf("  carga: %s\n", vfx_last_error());
        carga_falhou = 1;
    }
    vfx_seek(0);
    BeginTextureMode(scene);
    ClearBackground(BLACK);
    blend_scene = scene.texture; /* leitura half float da sonda C-H1-03 */
    draw();
    EndTextureMode();
    vfx_post_draw(scene, out);
    img = LoadImageFromTexture(out.texture);
    ImageFlipVertical(&img); /* a imagem de uma render texture vem de cabeça para baixo */
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return img;
}

/* Efeito json: prefixo (color_space e glow, com vírgula no fim) e a lista de camadas. */
static void monta(char *json, size_t n, const char *prefixo, const char *camadas)
{
    snprintf(json, n, "{\"id\":\"p\",\"duration\":10,\"seed\":1,%s\"layers\":[%s]}", prefixo, camadas);
}

static const char *const SCREEN_PASSA = "{\"type\":\"screen\",\"amplitude\":0,\"shader\":\"passa\"}";
static const char *const SCREEN_SHAKE = "{\"type\":\"screen\",\"amplitude\":0}";

/* Compara duas imagens pixel a pixel. */
static int iguais(Image a, Image b)
{
    if (a.width != b.width || a.height != b.height) return 0;
    for (int y = 0; y < a.height; y++)
        for (int x = 0; x < a.width; x++) {
            Color p = px(a, x, y), q = px(b, x, y);
            if (p.r != q.r || p.g != q.g || p.b != q.b || p.a != q.a) return 0;
        }
    return 1;
}

/* Todos os pixels iguais entre a e b, exceto (ex, ey). */
static int igual_exceto(Image a, Image b, int ex, int ey)
{
    for (int y = 0; y < a.height; y++)
        for (int x = 0; x < a.width; x++) {
            Color p = px(a, x, y), q = px(b, x, y);
            if (x == ex && y == ey) continue;
            if (p.r != q.r || p.g != q.g || p.b != q.b || p.a != q.a) return 0;
        }
    return 1;
}

/* P1: sem glow e sem screen, o encode dá l2s(cena): 0,5 -> enc(0,5) e 0,001 -> enc(0,001) (escuro, 3 no 8 bits). */
static Image test_encode(void)
{
    char json[400];
    Image img;
    Color a, b;
    monta(json, sizeof json, LIN, "");
    img = render(json, cena_dois);
    a = px(img, WIDTH / 4, 100);
    b = px(img, 3 * WIDTH / 4, 100);
    ck(perto(a, enc(0.5), 1), "P1 sem glow: 0,5 linear vira l2s(0,5)");
    if (!perto(a, enc(0.5), 1)) printf("  obtido (%d,%d,%d), esperado %d\n", a.r, a.g, a.b, enc(0.5));
    ck(perto(b, enc(0.001), 1), "P1 sem glow: 0,001 linear vira l2s(0,001) (ainda escuro, não 0)");
    if (!perto(b, enc(0.001), 1)) printf("  obtido (%d,%d,%d), esperado %d\n", b.r, b.g, b.b, enc(0.001));
    return img;
}

/* P2: glow ligado com limiar 1e6 não acende nada: a imagem é a de test_encode, byte a byte (encode uma vez só). */
static int test_glow_noop(Image sem)
{
    char json[400];
    Image com;
    int igual;
    monta(json, sizeof json, LIN GLOW_NOOP, "");
    com = render(json, cena_dois);
    igual = iguais(com, sem);
    ck(igual, "P2 glow sem efeito (limiar 1e6) dá a mesma imagem que sem glow (encode uma vez)");
    UnloadImage(com);
    return igual;
}

/* P3: um screen com passe (passa.fs, identidade) e um só com shake 0 dão a imagem de test_encode. */
static int test_screen(Image sem)
{
    char json[500];
    Image a, b;
    int r;
    monta(json, sizeof json, LIN, SCREEN_PASSA);
    a = render(json, cena_dois);
    monta(json, sizeof json, LIN, SCREEN_SHAKE);
    b = render(json, cena_dois);
    r = iguais(a, sem) & iguais(b, sem);
    ck(iguais(a, sem), "P3 screen com passe identidade: encode uma vez, a mesma imagem");
    ck(iguais(b, sem), "P3b screen só com shake 0: a mesma imagem");
    UnloadImage(a);
    UnloadImage(b);
    return r;
}

/* P3c: o clamp do glow em 1 vale antes do encode: 1,5 e 40 viram 255 (com glow ligado). */
static int test_clamp(void)
{
    char json[400];
    Image img;
    Color a, b;
    int r;
    monta(json, sizeof json, LIN GLOW_ON, "");
    img = render(json, cena_clamp);
    a = px(img, WIDTH / 4, 100);
    b = px(img, 3 * WIDTH / 4, 100);
    r = perto(a, 255, 0) & perto(b, 255, 0);
    ck(r, "P3c glow linear: 1,5 e 40 viram 255");
    if (!r) printf("  obtido (%d,%d,%d) e (%d,%d,%d)\n", a.r, a.g, a.b, b.r, b.g, b.b);
    UnloadImage(img);
    return r;
}

/* P4: NaN no G vira 0 e Inf vira 255; os vizinhos ficam com o encode do fundo (0,3). */
static int test_nan_inf(void)
{
    char json[400];
    Image img;
    Color nan_px, inf_px, viz;
    int r;
    monta(json, sizeof json, LIN, "");
    img = render(json, cena_nan);
    nan_px = px(img, 320, 180);
    inf_px = px(img, 330, 180);
    viz = px(img, 319, 180);
    r = nan_px.g == 0 && abs(nan_px.r - enc(0.3)) <= 1 && abs(nan_px.b - enc(0.3)) <= 1;
    ck(r, "P4 NaN: G vira 0, R e B iguais ao encode de 0,3");
    ck(inf_px.g == 255 && abs(inf_px.r - enc(0.3)) <= 1, "P4 Inf: G vira 255, R intacto");
    ck(perto(viz, enc(0.3), 1) && perto(px(img, 321, 180), enc(0.3), 1), "P4 vizinhos do NaN e do Inf intactos");
    UnloadImage(img);
    return r;
}

/* P5: com glow ligado, o NaN não entra no halo: a cena com o NaN e a com 0,3 no mesmo pixel dão a mesma imagem, salvo esse
 * pixel. O halo está lá (o pixel 308 é claro nas duas). */
static int test_nan_halo(void)
{
    char json[400];
    Image com, sem;
    int r;
    monta(json, sizeof json, LIN "\"glow\":{\"enabled\":true,\"threshold\":0.5,\"scale\":0.5,\"intensity\":1,\"levels\":[0,1,0,0,0,0,0]},", "");
    com = render(json, cena_halo_nan);
    sem = render(json, cena_halo_sem);
    r = igual_exceto(com, sem, 310, 180) && px(sem, 308, 180).r > 0;
    ck(r, "P5 NaN com glow ligado: nenhum outro pixel muda, e o halo existe");
    UnloadImage(com);
    UnloadImage(sem);
    return r;
}

/* Pós com a cadeia de tamanho w×h, sem checar a imagem: deixa os alvos da cadeia nesse tamanho e formato (srgb = 8 bits). */
static void aquece(const char *json, int w, int h)
{
    RenderTexture2D scene = LoadRenderTextureEx(w, h, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(w, h);
    vfx_load_json(json);
    vfx_seek(0);
    BeginTextureMode(scene);
    ClearBackground(BLACK);
    cena_dois();
    EndTextureMode();
    vfx_post_draw(scene, out);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
}

/* P6: srgb (pp de 8 bits), depois linear (pp float: o escuro 0,001 ainda vira 3), depois srgb de novo (mesma imagem da 1ª).
 * O aquecimento em outro tamanho põe a cadeia em 8 bits antes da 1ª imagem: sem ele, as cenas anteriores (linear) já a
 * deixariam float e a troca de formato não seria exercitada. */
static int test_formato_ida_volta(void)
{
    char json[400];
    Image a1, lin, a2;
    Color escuro;
    int r;
    monta(json, sizeof json, GLOW_ON, "");
    aquece(json, WIDTH / 2, HEIGHT / 2);
    a1 = render(json, cena_dois);
    monta(json, sizeof json, LIN GLOW_ON, "");
    lin = render(json, cena_dois);
    escuro = px(lin, 3 * WIDTH / 4, 100);
    monta(json, sizeof json, GLOW_ON, "");
    a2 = render(json, cena_dois);
    r = perto(escuro, enc(0.001), 1) && iguais(a1, a2);
    ck(perto(escuro, enc(0.001), 1), "P6 linear depois de srgb: o escuro 0,001 ainda vale 3 (pp float recriado)");
    ck(iguais(a1, a2), "P6 srgb depois de linear: mesma imagem da primeira");
    UnloadImage(a1);
    UnloadImage(lin);
    UnloadImage(a2);
    return r;
}

/* P7: o palco linear: fundo escuro (24,24,32), claro (200,200,210) e xadrez (40,40,48)/(70,70,78) voltam ±1; o pixel
 * central do sprite teste.png (16,16) também. */
static int cor_perto(Color c, int r, int g, int b)
{
    return abs(c.r - r) <= 1 && abs(c.g - g) <= 1 && abs(c.b - b) <= 1;
}

/* Um fundo do palco: o pixel (100, 100) de fundo liso; no xadrez, (5, 5) é CHECK_B e (20, 5) é CHECK_A. */
static int palco_fundo(int modo, const Image img)
{
    if (modo == 0) return cor_perto(px(img, 100, 100), 24, 24, 32);
    if (modo == 1) return cor_perto(px(img, 100, 100), 200, 200, 210);
    return cor_perto(px(img, 5, 5), 40, 40, 48) && cor_perto(px(img, 20, 5), 70, 70, 78);
}

/* P7: o palco linear: fundo escuro, claro e xadrez voltam ±1, e o pixel central do sprite (16,16 do teste.png) também. */
static int test_palco(void)
{
    char json[400];
    Image folha = LoadImage("sprites/teste.png"), img;
    Color sp = px(folha, 16, 16);
    int r = 1;
    monta(json, sizeof json, LIN, "");
    for (int modo = 0; modo < 3; modo++) {
        int fundo_ok;
        stage_set_background(modo);
        img = render(json, cena_stage);
        fundo_ok = palco_fundo(modo, img);
        if (!fundo_ok) printf("  fundo %d fora de ±1\n", modo);
        r &= fundo_ok;
        r &= cor_perto(px(img, WIDTH / 2, HEIGHT / 2), sp.r, sp.g, sp.b);
        UnloadImage(img);
    }
    stage_set_background(0);
    UnloadImage(folha);
    ck(r, "P7 palco linear: fundo escuro, claro e xadrez voltam ±1, e o sprite central também");
    return r;
}

/* Strip (tira) e a imagem direta: pixel a pixel iguais. on_stage liga o palco nos dois. */
static int compara_strip(const char *json, int on_stage)
{
    RenderTexture2D scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(WIDTH, HEIGHT);
    Image direta, tira;
    int n, igual;
    if (vfx_load_json(json)) {
        printf("  carga: %s\n", vfx_last_error());
        carga_falhou = 1;
    }
    vfx_seek(0);
    BeginTextureMode(scene);
    ClearBackground(BLANK);
    if (on_stage) stage_draw(sprite, WIDTH, HEIGHT);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene, out);
    direta = LoadImageFromTexture(out.texture);
    ImageFlipVertical(&direta);
    n = vfx_capture_strip(60, on_stage);
    tira = LoadImageFromMemory(".png", vfx_strip_png(), n);
    igual = n > 0 && tira.data && iguais(direta, tira);
    UnloadImage(direta);
    UnloadImage(tira);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return igual;
}

/* P8: a tira de cada quadro é a mesma imagem que vfx_post_draw dá direto, com a partícula e com o palco. */
static int test_tira(void)
{
    int a, b;
    stage_set_background(0);
    a = compara_strip(PARTICULA, 0);
    ck(a, "P8 tira = direto (partícula linear, sem palco)");
    b = compara_strip("{\"id\":\"p\",\"duration\":60,\"seed\":1," LIN "\"layers\":[]}", 1);
    ck(b, "P8 tira = direto (palco linear, on_stage 1)");
    return a && b;
}

#include "linear_post_blend.h"

static void libera_teste(void)
{
    UnloadShader(hdr);
    UnloadShader(nan_sh);
    UnloadShader(inf_sh);
    UnloadShader(zero_g_sh);
    UnloadTexture(sprite);
    CloseWindow();
}

int main(int argc, char **argv)
{
    Image sem;
    if (!gpu_open("test_linear_post")) return SKIP_CODE;
    sprite = LoadTexture("sprites/teste.png");
    hdr = LoadShaderFromMemory(NULL, HDR_FS);
    nan_sh = LoadShaderFromMemory(NULL, NAN_FS);
    zero_g_sh = LoadShaderFromMemory(NULL, ZERO_G_FS);
    inf_sh = LoadShaderFromMemory(NULL, INF_FS);
    ok &= vfx_load_shader("passa", PASSA) == 0;
    test_blend_inf();
    test_blend_layers();
    if (argc == 2 && strcmp(argv[1], "--blend-inf") == 0) {
        libera_teste();
        return ok && !carga_falhou ? 0 : 1;
    }
    sem = test_encode(); /* a referência do encode: o caso sem glow nem screen */
    ok &= test_glow_noop(sem);
    ok &= test_screen(sem);
    UnloadImage(sem);
    ok &= test_clamp() & test_nan_inf() & test_nan_halo() & test_formato_ida_volta();
    ok &= test_palco() & test_tira();
    ck(!carga_falhou, "todas as cargas do teste foram aceitas");
    libera_teste();
    return ok ? 0 : 1;
}
