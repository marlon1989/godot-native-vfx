/* Fase 6E: desenho do rastro 3D na GPU. Cria texturas em sprites/ e as apaga no fim.
 * Os pixels são projetados com GetWorldToScreenEx. Emissor com velocity (6,0,0) na raiz:
 * 0,1 por quadro em x; trail de 0,5 s = 30 segmentos. No quadro 20 a fita vai de x = 0 a x = 2. */
#include <stdio.h>
#include <string.h>
#include "harness.h"
#include "vfx_shader.h"

#define PNG_VERMELHO "sprites/teste7e_vermelho.png"
#define PNG_LISTRAS "sprites/teste7e_listras.png"
#define TRAIL "\"type\":\"trail3d\",\"length_seconds\":0.5"
#define SEM_CAMERA ""
#define PNG_PRETO "sprites/teste7e_preto.png"
#define PNG_MEIO "sprites/teste7e_meio.png"
#define PNG_GRADIENTE "sprites/teste7e_gradiente.png"
#define PNG_MIPS_RED "sprites/teste7e_mips_red.png"
#define PNG_R06 "sprites/teste7e_r06.png"
#define PNG_R11 "sprites/teste7e_r11.png"
#define TRAIL_N15 "\"type\":\"trail3d\",\"length\":15"
#define LINEAR "\"color_space\":\"linear\","
#define RED_ALPHA ",\"use_red_as_alpha\":true"
#define RGBA ",\"use_red_as_alpha\":false"
#define TRAIL_EM_Y(textura, y, alfa) \
    TRAIL ",\"texture\":\"" textura "\",\"transform\":[1,0,0,0,1,0,0,0,1,0," y ",0]" alfa
#define DUAS_CAMADAS(textura, cima, baixo) \
    TRAIL_EM_Y(textura, "1.25", cima) "},{" TRAIL_EM_Y(textura, "-1.25", baixo)

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

static void criar_vermelho(const char *path, unsigned char r)
{
    Image img = GenImageColor(4, 4, (Color){r, 0, 0, 255});
    ExportImage(img, path);
    UnloadImage(img);
}

static void criar_texturas(void)
{
    Image l = GenImageColor(1, 2, BLACK);
    Image g = GenImageColor(2, 1, BLACK);
    ImageDrawPixel(&l, 0, 0, WHITE);
    ImageDrawPixel(&g, 1, 0, WHITE);
    criar_vermelho(PNG_VERMELHO, 255);
    criar_vermelho(PNG_PRETO, 0);
    criar_vermelho(PNG_MEIO, 128);
    criar_vermelho(PNG_R06, 6);
    criar_vermelho(PNG_R11, 11);
    ExportImage(l, PNG_LISTRAS);
    ExportImage(g, PNG_GRADIENTE);
    UnloadImage(l);
    UnloadImage(g);
}

static void apagar_texturas(void)
{
    remove(PNG_VERMELHO);
    remove(PNG_LISTRAS);
    remove(PNG_PRETO);
    remove(PNG_MEIO);
    remove(PNG_GRADIENTE);
    remove(PNG_MIPS_RED);
    remove(PNG_MIPS_RED ".mips");
    remove(PNG_R06);
    remove(PNG_R11);
}

/* Câmera padrão do efeito, escrita à mão: position (0,2,6), target (0,-0.5,0), fov 50. */
static Camera3D camera_padrao(void) { return (Camera3D){{0, 2, 6}, {0, -0.5f, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE}; }

static Vector2 projetar(Camera3D cam, Vector3 p) { return GetWorldToScreenEx(p, cam, WIDTH, HEIGHT); }

static Image render_quadro(Color fundo)
{
    RenderTexture2D scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(scene);
    ClearBackground(fundo);
    vfx_draw(scene.texture, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene, out);
    Image img = LoadImageFromTexture(out.texture);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return img;
}

/* A imagem de uma render texture vem de cabeça para baixo. */
static Color cor_quadro(Image img, int x, int y) { return GetImageColor(img, x, HEIGHT - 1 - y); }

static Color quadro_sobre(Color fundo, int x, int y)
{
    Image img = render_quadro(fundo);
    Color c = cor_quadro(img, x, y);
    UnloadImage(img);
    return c;
}

static Color quadro_em(int x, int y) { return quadro_sobre(BLACK, x, y); }

/* Efeito de duração 60 com velocity (6,0,0) na raiz, campos extras da raiz (com vírgula final, ou vazio) e
 * camadas (campos da primeira à última, sem as chaves externas). Erro de carga devolve 0. */
static int load_cena(const char *extra, const char *camadas)
{
    char json[1000];
    snprintf(json, sizeof json,
             "{\"id\":\"t\",\"duration\":60,\"seed\":1,%s\"motion\":{\"velocity\":[6,0,0]},\"layers\":[{%s}]}", extra, camadas);
    return vfx_load_json(json) == 0;
}

/* Cor que a câmera padrão do efeito dá ao ponto p do mundo, no quadro atual. */
static Color pixel_de(Vector3 p)
{
    Vector2 px = projetar(camera_padrao(), p);
    return quadro_em((int)px.x, (int)px.y);
}

/* Fita entre o primeiro e o último segmento: cobre (1, 0, 0) no quadro 20 e não cobre (2.5, 0, 0), além da cabeça. */
static int test_cobre(void)
{
    int ok = ck(load_cena(SEM_CAMERA, TRAIL), "carregar trail sem textura");
    vfx_seek(20);
    ok &= ck(pixel_de((Vector3){1, 0, 0}).r == 255, "fita cobre (1,0,0), entre a cauda e a cabeça");
    return ok & ck(pixel_de((Vector3){2.5f, 0, 0}).r == 0, "fita não cobre (2.5,0,0), além da cabeça");
}

/* use_red_as_alpha com uma textura vermelha sólida: a cor da fita é branca (rgb = 1, alfa = vermelho). */
static int test_vermelho_vira_alfa(void)
{
    int ok = ck(load_cena(SEM_CAMERA, TRAIL ",\"texture\":\"teste7e_vermelho.png\",\"use_red_as_alpha\":true"),
                "carregar trail com textura vermelha e use_red_as_alpha");
    Color c;
    vfx_seek(20);
    c = pixel_de((Vector3){1, 0, 0});
    return ok & ck(c.r == 255 && c.g == 255 && c.b == 255, "use_red_as_alpha: cor branca");
}

/* Rampa de cor: a cabeça (u = 0, branca) fica clara e a cauda (u = 1, preta), escura. */
static int test_rampa(void)
{
    int ok = ck(load_cena(SEM_CAMERA, TRAIL ",\"color_ramp\":[[0,\"#ffffff\"],[1,\"#000000\"]]"),
                "carregar trail com rampa de branco a preto");
    vfx_seek(20);
    ok &= ck(pixel_de((Vector3){1.9f, 0, 0}).r > 200, "rampa: cabeça clara");
    return ok & ck(pixel_de((Vector3){0.3f, 0, 0}).r < 120, "rampa: cauda escura");
}

/* Billboard com a câmera olhando ao longo do semi-eixo y (quase de cima, para o up não ficar paralelo ao olhar). Sem
 * billboard, a fita fica no plano xy, de perfil para a câmera, e some. Com billboard, a largura gira para z e aparece. */
static int test_billboard(void)
{
    const char *camera = "\"camera\":{\"position\":[0,10,0.001],\"target\":[0,0,0],\"fov\":50},";
    Camera3D cam = {{0, 10, 0.001f}, {0, 0, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
    Vector2 px = projetar(cam, (Vector3){1, 0, 0});
    int ok = ck(load_cena(camera, TRAIL), "carregar trail sem billboard");
    vfx_seek(20);
    ok &= ck(quadro_em((int)px.x, (int)px.y).r == 0, "sem billboard: a fita some de perfil");
    ok &= ck(load_cena(camera, TRAIL ",\"billboard\":true"), "carregar trail com billboard");
    vfx_seek(20);
    return ok & ck(quadro_em((int)px.x, (int)px.y).r == 255, "billboard: a fita aparece de cima");
}

/* Rolagem: a textura de listras (branca em cima, preta embaixo) e o ponto (1, 0.4, 0), que tem v = 0,3 na fita. Com
 * scroll.y = 1 por segundo, em t = 0,2 s v' = 0,1 (ainda clara) e em t = 0,5 s v' = -0,2, que repete para 0,8 (escura).
 * Sem rolagem, o ponto segue claro. */
static int test_rolagem(void)
{
    Vector3 p = {1, 0.4f, 0};
    int ok, clara, escura, sem;
    ok = ck(load_cena(SEM_CAMERA, TRAIL ",\"texture\":\"teste7e_listras.png\",\"scroll\":[0,1]"),
            "carregar trail com listras e scroll");
    vfx_seek(12);
    clara = pixel_de(p).r;
    vfx_seek(30);
    escura = pixel_de(p).r;
    ok &= ck(clara > 150, "rolagem: em t = 0,2 s o ponto ainda está na faixa clara");
    ok &= ck(escura < 150, "rolagem: em t = 0,5 s a textura rolou para a faixa escura");
    ok &= ck(load_cena(SEM_CAMERA, TRAIL ",\"texture\":\"teste7e_listras.png\""), "carregar trail com listras sem scroll");
    vfx_seek(30);
    sem = pixel_de(p).r;
    return ok & ck(sem > 150, "sem scroll: em t = 0,5 s o ponto segue na faixa clara");
}

/* Cor do pixel p sobre o fundo dado, no quadro atual. */
static Color pixel_sobre(Color fundo, Vector3 p)
{
    Vector2 px = projetar(camera_padrao(), p);
    return quadro_sobre(fundo, (int)px.x, (int)px.y);
}

/* Alfa vem do vermelho, em meia tinta também: R = 0 some (fica o fundo azul) e R = 128 dá meia opacidade sobre o azul,
 * com rgb ≈ (128, 128, 255). Com alfa constante, a fita apareceria branca nos dois casos. */
static int test_alfa_do_vermelho(void)
{
    Color azul = {0, 0, 255, 255}, c;
    int ok = ck(load_cena(SEM_CAMERA, TRAIL ",\"texture\":\"teste7e_preto.png\",\"use_red_as_alpha\":true"),
                "carregar trail com textura de R = 0");
    vfx_seek(20);
    c = pixel_sobre(azul, (Vector3){1, 0, 0});
    ok &= ck(c.r == 0 && c.g == 0 && c.b == 255, "R = 0: a fita some e fica o fundo azul");
    ok &= ck(load_cena(SEM_CAMERA, TRAIL ",\"texture\":\"teste7e_meio.png\",\"use_red_as_alpha\":true"),
             "carregar trail com textura de R = 128");
    vfx_seek(20);
    c = pixel_sobre(azul, (Vector3){1, 0, 0});
    return ok & ck(c.r >= 126 && c.r <= 130 && c.g >= 126 && c.g <= 130 && c.b >= 253,
                   "R = 128: meia opacidade sobre o azul (≈ 128, 128, 255)");
}

/* Sinal de scroll.x. Gradiente: preto em u = 0,25 e branco em u = 0,75, com interpolação linear entre eles, então o
 * valor é 510 · (s − 0,25). Com N = 15, o ponto (1,4, 0, 0) no quadro 20 é o segmento de idade 6: u = 6/14 = 0,4286.
 * Em t = 20/60 s, a amostra é s = u − scroll.x · t: sem rolagem, 0,4286 (valor 91); com +0,3, 0,3286 (valor 40);
 * com −0,3, 0,5286 (valor 142). Rolagem positiva leva a amostra a u menor. */
static int test_sinal_do_scroll_x(void)
{
    Vector3 p = {1.4f, 0, 0};
    int ok, sem, mais, menos;
    ok = ck(load_cena(SEM_CAMERA, TRAIL_N15 ",\"texture\":\"teste7e_gradiente.png\""), "carregar gradiente sem scroll");
    vfx_seek(20);
    sem = pixel_de(p).r;
    ok &= ck(load_cena(SEM_CAMERA, TRAIL_N15 ",\"texture\":\"teste7e_gradiente.png\",\"scroll\":[0.3,0]"),
             "carregar gradiente com scroll.x = +0,3");
    vfx_seek(20);
    mais = pixel_de(p).r;
    ok &= ck(load_cena(SEM_CAMERA, TRAIL_N15 ",\"texture\":\"teste7e_gradiente.png\",\"scroll\":[-0.3,0]"),
             "carregar gradiente com scroll.x = −0,3");
    vfx_seek(20);
    menos = pixel_de(p).r;
    ok &= ck(sem >= 81 && sem <= 101, "sem rolagem: valor ≈ 91");
    ok &= ck(mais >= 30 && mais <= 50, "scroll.x = +0,3: a amostra vai a u menor, valor ≈ 40");
    return ok & ck(menos >= 132 && menos <= 152, "scroll.x = −0,3: a amostra vai a u maior, valor ≈ 142");
}

/* Blend mix: fundo cinza (100) e fita branca com alfa 128 (rampa #ffffff80). O mix dá 255 · 0,502 + 100 · 0,498 ≈ 178;
 * o aditivo daria 128 + 100 = 228. */
static int test_mistura_alfa(void)
{
    Color cinza = {100, 100, 100, 255};
    int ok = ck(load_cena(SEM_CAMERA, TRAIL ",\"color_ramp\":[[0,\"#ffffff80\"],[1,\"#ffffff80\"]]"),
                "carregar trail com alfa 128");
    Color c;
    vfx_seek(20);
    c = pixel_sobre(cinza, (Vector3){1, 0, 0});
    return ok & ck(c.r >= 175 && c.r <= 181 && c.g >= 175 && c.g <= 181, "blend mix: ≈ 178 sobre o cinza (aditivo daria 228)");
}

/* Em linear, rampa e textura entram em sRGB e precisam chegar ao compose já linearizadas. */
static int test_linear(void)
{
    Color c;
    int ok = ck(load_cena("\"color_space\":\"linear\",", TRAIL ",\"color_ramp\":[[0,\"#808080\"],[1,\"#808080\"]]"),
                "carregar trail linear com rampa cinza");
    vfx_seek(20);
    c = pixel_de((Vector3){1, 0, 0});
    ok &= ck(c.r >= 126 && c.r <= 130 && c.g >= 126 && c.g <= 130 && c.b >= 126 && c.b <= 130,
             "linear: rampa #808080 volta a ≈ 128 após compose");
    ok &= ck(load_cena("\"color_space\":\"linear\",", TRAIL ",\"texture\":\"teste7e_meio.png\""),
             "carregar trail linear com textura meia vermelha");
    vfx_seek(20);
    c = pixel_de((Vector3){1, 0, 0});
    ok &= ck(c.r >= 126 && c.r <= 130 && c.g <= 2 && c.b <= 2,
             "linear: textura R = 128 volta a ≈ 128 após compose");
    ok &= ck(load_cena("\"color_space\":\"linear\",",
                       TRAIL ",\"color_ramp\":[[0,\"#808080\"],[1,\"#808080\"]],\"texture\":\"teste7e_meio.png\""),
             "carregar trail linear com rampa e textura");
    vfx_seek(20);
    c = pixel_de((Vector3){1, 0, 0});
    return ok & ck(c.r >= 59 && c.r <= 63 && c.g <= 2 && c.b <= 2,
                   "linear: rampa #808080 * textura R = 128 da ≈ 61 após compose");
}

static int test_hdr_srgb(void)
{
    const char *verde = TRAIL ",\"color_ramp\":[[0,[0.25,0.5,0.25,1]]]";
    const struct { const char *textura; Color cor; } casos[] = {
        {"", {137,188,137,255}}, {",\"texture\":\"teste7e_meio.png\"", {66,0,0,255}},
        {",\"texture\":\"teste7e_meio.png\"" RED_ALPHA, {69,94,69,255}}
    };
    char layer[256];
    int ok = 1;
    for (int i = 0; i < 3; i++) {
        snprintf(layer, sizeof layer, "%s%s", verde, casos[i].textura);
        if (!ck(load_cena(SEM_CAMERA, layer), "carregar rampa float no espaço padrão")) return 0;
        vfx_seek(20);
        ok &= same_rgb(pixel_de((Vector3){1, 0, 0}), casos[i].cor, "rampa float no espaço sRGB");
    }
    return ok;
}

static int test_hdr_ramp(void)
{
    /* O branco na cauda fixa a escala em 1; no ponto medido os bytes intermediários distinguem RGB linear de sRGB. */
    const char *verde = TRAIL ",\"color_ramp\":[[0,[0.25,0.5,0.25,1]],[0.6,[0.25,0.5,0.25,1]],[1,[1,1,1,1]]]";
    const char *forte = TRAIL ",\"color_ramp\":[[0,[6,0,0,1]],[1,[6,0,0,1]]]";
    const char *glow = LINEAR "\"glow\":{\"enabled\":true,\"threshold\":2,\"levels\":[0,1,0,0,0,0,0]},";
    Vector2 borda = projetar(camera_padrao(), (Vector3){0, 0, 0});
    if (!ck(load_cena(LINEAR, verde), "carregar rampa HDR linear")) return 0;
    vfx_seek(20);
    Color c = pixel_de((Vector3){1, 0, 0});
    int ok = ck(c.r >= 136 && c.r <= 138 && c.g >= 187 && c.g <= 189 && c.b >= 136 && c.b <= 138,
                "HDR linear (0.25,0.5,0.25) chega a (137,188,137) ±1");
    if (!ck(load_cena(glow, forte), "carregar rampa vermelha HDR com glow")) return 0;
    vfx_seek(20);
    Color halo = quadro_em((int)borda.x - 1, (int)borda.y);
    printf("HDR sRGB=(%u,%u,%u), halo=(%u,%u,%u)\n", c.r, c.g, c.b, halo.r, halo.g, halo.b);
    ok &= test_hdr_srgb();
    return ok & ck(halo.r > 0 && halo.g == 0 && halo.b == 0, "emissão 6 produz halo além da fita com limiar 2");
}

/* Os sete shaders internos coexistem mesmo com todos os slots do usuario ocupados. */
static int test_internal_slots(void)
{
    const char *particle = "\"type\":\"particles3d\",\"life\":60,\"amount\":1,\"one_shot\":true,\"gravity\":[0,0,0]";
    const char *glow = "\"color_space\":\"linear\",\"glow\":{\"enabled\":true,\"levels\":[1,0,0,0,0,0,0]},";
    char name[32];
    int ok = 1;
    for (int i = 0; i < VFX_MAX_LAYERS; i++) {
        snprintf(name, sizeof name, "trail_user_%d", i);
        ok &= ck(vfx_load_shader(name, "out vec4 finalColor; void main() { finalColor = vec4(1.0); }") == 0,
                 "slot do usuario continua disponivel");
    }
    ok &= ck(load_cena(SEM_CAMERA, particle), "carregar material srgb");
    vfx_seek(20);
    pixel_de((Vector3){1, 0, 0});
    ok &= ck(load_cena(glow, particle), "carregar material linear e glow");
    vfx_seek(20);
    pixel_de((Vector3){1, 0, 0});
    ok &= ck(vfx_last_error()[0] == '\0', "materiais e glow sem erro de shader");
    ok &= ck(load_cena(LINEAR, TRAIL), "carregar trail linear");
    vfx_seek(20);
    pixel_de((Vector3){1, 0, 0});
    ok &= ck(vfx_shader_source("__vfx_hdr") && vfx_shader_source("__vfx_hdr_lin") &&
             vfx_shader_source("__vfx_glow_blur") && vfx_shader_source("__vfx_glow_up") &&
             vfx_shader_source("__vfx_glow_add") && vfx_shader_source("__vfx_encode") &&
             vfx_shader_source("__vfx_trail_lin"), "sete shaders internos carregados");
    return ok & ck(vfx_last_error()[0] == '\0', "trail linear sem erro de shader");
}

/* Valores sRGB esperados apos compose: sem quantizacao linear em byte, inclusive com textura, alfa e recarga srgb. */
static int test_linear_dark(void)
{
    static const struct { const char *space, *ramp, *texture; Color want; } cases[] = {
        {"linear", "#060606", "", {6, 6, 6, 255}},
        {"linear", "#0b0b0b", "", {11, 11, 11, 255}},
        {"linear", "#0b0b0b", ",\"texture\":\"teste7e_meio.png\"", {2, 0, 0, 255}},
        {"linear", "#06060680", "", {3, 3, 3, 255}},
        {"srgb", "#0b0b0b", ",\"texture\":\"teste7e_meio.png\"", {6, 0, 0, 255}},
        {"srgb", "#060606", "", {6, 6, 6, 255}},
        {"linear", "#060606", "", {6, 6, 6, 255}}
    };
    char layer[256], label[128], extra[40];
    int ok = 1;
    for (int i = 0; i < (int)(sizeof cases / sizeof cases[0]); i++) {
        snprintf(layer, sizeof layer, TRAIL ",\"color_ramp\":[[0,\"%s\"],[1,\"%s\"]]%s",
                 cases[i].ramp, cases[i].ramp, cases[i].texture);
        snprintf(extra, sizeof extra, "\"color_space\":\"%s\",", cases[i].space);
        ok &= ck(load_cena(extra, layer), "carregar trail escuro");
        vfx_seek(20);
        snprintf(label, sizeof label, "%s dark %s%s", cases[i].space, cases[i].ramp, cases[i].texture);
        ok &= same_rgb(pixel_de((Vector3){1, 0, 0}), cases[i].want, label);
    }
    return ok;
}

/* Em linear, use_red_as_alpha converte T.r via s2l (como tex : source_color no Godot): R = 128 vira alfa ≈ 0,216 (≈ 128). */
static int test_linear_red_as_alpha(void)
{
    Color c;
    int ok = ck(load_cena("\"color_space\":\"linear\",", TRAIL ",\"texture\":\"teste7e_meio.png\",\"use_red_as_alpha\":true"),
                "carregar trail linear com use_red_as_alpha");
    vfx_seek(20);
    c = pixel_de((Vector3){1, 0, 0});
    return ok & ck(c.r >= 126 && c.r <= 130 && c.g >= 126 && c.g <= 130 && c.b >= 126 && c.b <= 130,
                   "linear use_red_as_alpha: R = 128 vira alfa s2l ≈ 0,216 (≈ 128 sobre preto após compose)");
}

/* As duas fitas consecutivas ocupam faixas distintas do mesmo quadro. */
static int testar_duas_camadas(const char *extra, const char *camadas, Color cima, Color baixo)
{
    if (!ck(load_cena(extra, camadas), "carregar duas camadas trail3d")) return 0;
    vfx_seek(20);
    Image img = render_quadro(BLACK);
    Camera3D cam = camera_padrao();
    Vector2 a = projetar(cam, (Vector3){1, 1.25f, 0});
    Vector2 b = projetar(cam, (Vector3){1, -1.25f, 0});
    int ok = same_rgb(cor_quadro(img, (int)a.x, (int)a.y), cima, "trail3d camada 1 apos compose");
    ok &= same_rgb(cor_quadro(img, (int)b.x, (int)b.y), baixo, "trail3d camada 2 apos compose");
    UnloadImage(img);
    return ok;
}

static int test_linear_red_dark(void)
{
    int ok = testar_duas_camadas(LINEAR, DUAS_CAMADAS("teste7e_r06.png", RED_ALPHA, RGBA),
                                  (Color){6, 6, 6, 255}, (Color){6, 0, 0, 255});
    return ok & testar_duas_camadas(LINEAR, DUAS_CAMADAS("teste7e_r11.png", RGBA, RED_ALPHA),
                                    (Color){11, 0, 0, 255}, (Color){11, 11, 11, 255});
}

static int test_srgb_red_layers(void)
{
    return testar_duas_camadas(SEM_CAMERA, DUAS_CAMADAS("teste7e_meio.png", RED_ALPHA, RGBA),
                              (Color){128, 128, 128, 255}, (Color){128, 0, 0, 255});
}

/* Escreve um .mips 1x1 verde opaco para testar que use_red_as_alpha não usa .mips sem transformar. */
static void escrever_mips_verde(const char *path)
{
    Image g = GenImageColor(1, 1, (Color){0, 255, 0, 255});
    int png_len = 0, b64_len = 0;
    unsigned char *png = ExportImageToMemory(g, ".png", &png_len);
    char *b64 = EncodeDataBase64(png, png_len, &b64_len);
    FILE *f = fopen(path, "wb");
    if (f) {
        fprintf(f, "1 1\n%s\n", b64);
        fclose(f);
    }
    MemFree(b64);
    MemFree(png);
    UnloadImage(g);
}

/* Só a camada com use_red_as_alpha ignora o .mips verde, mesmo com ambas usando o mesmo PNG. */
static int test_linear_red_ignora_mips(void)
{
    criar_vermelho(PNG_MIPS_RED, 128);
    escrever_mips_verde(PNG_MIPS_RED ".mips");
    return testar_duas_camadas(LINEAR, DUAS_CAMADAS("teste7e_mips_red.png", RED_ALPHA, RGBA),
                              (Color){128, 128, 128, 255}, (Color){0, 255, 0, 255});
}

/* Largura do billboard: com a base identidade, a meia largura é |h| = 1, então z = 0,8 está dentro da fita e z = 1,4
 * fora. Câmera quase de cima, como no teste do billboard. */
static int test_largura_do_billboard(void)
{
    const char *camera = "\"camera\":{\"position\":[0,10,0.001],\"target\":[0,0,0],\"fov\":50},";
    Camera3D cam = {{0, 10, 0.001f}, {0, 0, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
    Vector2 dentro = projetar(cam, (Vector3){1, 0, 0.8f}), fora = projetar(cam, (Vector3){1, 0, 1.4f});
    int ok = ck(load_cena(camera, TRAIL ",\"billboard\":true"), "carregar trail com billboard");
    vfx_seek(20);
    ok &= ck(quadro_em((int)dentro.x, (int)dentro.y).r == 255, "billboard: z = 0,8 está dentro da meia largura 1");
    return ok & ck(quadro_em((int)fora.x, (int)fora.y).r == 0, "billboard: z = 1,4 está fora da meia largura 1");
}

static int test_all(void)
{
    int ok = test_internal_slots();
    ok &= test_cobre();
    ok &= test_vermelho_vira_alfa();
    ok &= test_rampa();
    ok &= test_billboard();
    ok &= test_rolagem();
    ok &= test_alfa_do_vermelho();
    ok &= test_sinal_do_scroll_x();
    ok &= test_mistura_alfa();
    ok &= test_linear();
    ok &= test_hdr_ramp();
    ok &= test_linear_dark();
    ok &= test_linear_red_as_alpha();
    ok &= test_linear_red_dark();
    ok &= test_srgb_red_layers();
    ok &= test_linear_red_ignora_mips();
    ok &= test_largura_do_billboard();
    return ok;
}

int main(int argc, char **argv)
{
    const char *caso = argc == 2 ? argv[1] : "";
    int ok;
    if (!gpu_open("test_draw_trail3d")) return SKIP_CODE;
    criar_texturas();
    if (strcmp(caso, "--linear-dark") == 0) ok = test_linear_dark();
    else if (strcmp(caso, "--hdr-ramp") == 0) ok = test_hdr_ramp();
    else if (strcmp(caso, "--linear-red-dark") == 0) ok = test_linear_red_dark();
    else if (strcmp(caso, "--internal-slots") == 0) ok = test_internal_slots();
    else ok = test_all();
    apagar_texturas();
    CloseWindow();
    if (ok) printf("PASS test_draw_trail3d%s%s\n", caso[0] ? " " : "", caso);
    return ok ? 0 : 1;
}
