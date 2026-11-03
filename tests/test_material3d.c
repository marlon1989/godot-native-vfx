/* Fase 6D: materiais 3D na GPU. Shader godot_scroll e godot_dissolve com samplers, malhas .obj e culling. Precisa de GPU:
 * sem ela o teste sai com SKIP. As texturas de teste são PNGs de 1 ou 4 pixels criados em sprites/ e apagados no fim.
 * Os valores esperados seguem as fórmulas dos Visual Shaders do Godot, calculadas à mão nos comentários. */
#include <stdio.h>
#include <string.h>
#include "harness.h"

#define PNG_BRANCO "sprites/teste6d_branco.png"
#define PNG_MEIO "sprites/teste6d_meio.png"
#define PNG_LISTRAS "sprites/teste6d_listras.png"
#define PNG_PAR "sprites/teste6d_par.png"
#define CAM_ORIGEM_Z 6.0f

static const char *TESTES_PNG[] = {PNG_BRANCO, PNG_MEIO, PNG_LISTRAS, PNG_PAR};

/* Três PNGs: branco 1x1, cinza 128 1x1 (opaco) e listras 4x1 (255, 255, 0, 0). */
static void criar_texturas(void)
{
    Image b = GenImageColor(1, 1, WHITE), m = GenImageColor(1, 1, (Color){128, 128, 128, 255});
    Image l = GenImageColor(4, 1, BLACK);
    ImageDrawPixel(&l, 0, 0, WHITE);
    ImageDrawPixel(&l, 1, 0, WHITE);
    ExportImage(b, PNG_BRANCO);
    ExportImage(m, PNG_MEIO);
    ExportImage(l, PNG_LISTRAS);
    UnloadImage(b);
    UnloadImage(m);
    UnloadImage(l);
}

static void apagar_texturas(void)
{
    for (int i = 0; i < 4; i++) remove(TESTES_PNG[i]);
}

/* Fonte de shaders/<nome>.fs, o mesmo arquivo que a página envia ao runtime antes de carregar o efeito. */
static int carregar_shader(const char *nome)
{
    static char fonte[8192];
    char path[128];
    FILE *f;
    size_t n;
    snprintf(path, sizeof path, "shaders/%s.fs", nome);
    f = fopen(path, "rb");
    if (!f) return 0;
    n = fread(fonte, 1, sizeof fonte - 1, f);
    fclose(f);
    fonte[n] = '\0';
    return vfx_load_shader(nome, fonte) == 0;
}

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

static Camera3D camera_padrao(void) { return (Camera3D){{0, 2, CAM_ORIGEM_Z}, {0, -0.5f, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE}; }

static Vector2 projetar(Camera3D cam, Vector3 p) { return GetWorldToScreenEx(p, cam, WIDTH, HEIGHT); }

/* Cor do pixel (x, y) do quadro atual, sobre o fundo dado (origem no canto de cima). */
static Color quadro_sobre(int x, int y, Color fundo)
{
    RenderTexture2D rt = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(rt);
    ClearBackground(fundo);
    vfx_draw(rt.texture, WIDTH, HEIGHT);
    EndTextureMode();
    Image img = LoadImageFromTexture(rt.texture);
    Color c = GetImageColor(img, x, HEIGHT - 1 - y); /* a imagem de uma render texture vem de cabeça para baixo */
    UnloadImage(img);
    UnloadRenderTexture(rt);
    return c;
}

/* Efeito de duração 100, seed 1, com a câmera dada (JSON; NULL = a padrão) e as camadas. */
static int carregar(const char *camera, const char *camadas)
{
    char json[2000];
    if (camera) snprintf(json, sizeof json, "{\"id\":\"t\",\"duration\":100,\"seed\":1,\"camera\":%s,\"layers\":[%s]}", camera, camadas);
    else snprintf(json, sizeof json, "{\"id\":\"t\",\"duration\":100,\"seed\":1,\"layers\":[%s]}", camadas);
    return vfx_load_json(json) == 0;
}

/* Quad 2x2 na origem (uv 0..1 cobre -1..1 em x), uma partícula parada que vive 90 quadros. `material` é o JSON do
 * material (sem chaves externas) e `extra` campos a mais da camada (com vírgula final, ou vazio). */
static void quad(char *out, size_t n, const char *extra, const char *material)
{
    snprintf(out, n,
             "{\"type\":\"particles3d\",\"life\":90,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
             "%s\"draw\":{\"mesh\":\"quad\",\"size\":[2,2]},\"material\":{%s}}", extra, material);
}

/* Quad com o shader de rolagem: MainTex e Mask cinza (128) dão alfa = (128/255)² = 0,2520, e a cor sai 0,2520 · 255
 * = 64,25, ou seja 64 (blend alfa sobre preto). */
static int test_scroll_produto(void)
{
    char c[600];
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    quad(c, sizeof c, "", "\"shader\":\"godot_scroll\",\"uniforms\":{\"MainTex\":\"teste6d_meio.png\",\"Mask\":\"teste6d_meio.png\"}");
    int ok = ck(carregar(NULL, c), "carregar quad de rolagem com cinza");
    vfx_seek(0);
    return ok & same_rgb(quadro_sobre((int)o.x, (int)o.y, BLACK), (Color){64, 64, 64, 255}, "scroll: 128·128/255 = 64");
}

/* Rolagem: MainTex = listras (255 em uv < 0,5 e 0 depois). O ponto de x = -0,5 tem uv = 0,25. Com Speed (0,5; 0) e
 * u_time = 1 s (quadro 60), uv = 0,25 + 0,5 = 0,75 e a amostra passa de 255 para 0: o ponto some. */
static int test_scroll_velocidade(void)
{
    char c[600];
    Vector2 p = projetar(camera_padrao(), (Vector3){-0.5f, 0, 0});
    quad(c, sizeof c, "", "\"shader\":\"godot_scroll\",\"uniforms\":{\"MainTex\":\"teste6d_listras.png\","
                          "\"Mask\":\"teste6d_branco.png\",\"Speed\":[0.5,0]}");
    int ok = ck(carregar(NULL, c), "carregar quad com Speed");
    vfx_seek(0);
    ok &= same_rgb(quadro_sobre((int)p.x, (int)p.y, BLACK), WHITE, "rolagem, quadro 0: listra clara (uv 0,25)");
    vfx_seek(60);
    return ok & same_rgb(quadro_sobre((int)p.x, (int)p.y, BLACK), BLACK, "rolagem, quadro 60: uv 0,75 é listra escura");
}

/* Dissolve com amount 0: a cor é a textura principal × COLOR, com alfa 1. Cinza 128 -> 128. */
static int test_dissolve_zero(void)
{
    char c[700];
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    quad(c, sizeof c, "", "\"shader\":\"godot_dissolve\",\"uniforms\":{\"MainTex\":\"teste6d_meio.png\","
                          "\"DissolveTex\":\"teste6d_branco.png\",\"DissolveAmount\":0}");
    int ok = ck(carregar(NULL, c), "carregar quad de dissolve com amount 0");
    vfx_seek(0);
    return ok & same_rgb(quadro_sobre((int)o.x, (int)o.y, BLACK), (Color){128, 128, 128, 255}, "dissolve 0: cor da textura");
}

/* Dissolve com amount 0,5, main = dissolve = cinza 128 (m = 128/255). Mistura: rgb = 0,5·m + 0,5·(m·m, m·m, 0) em r e g
 * e 0,5·m em b; alfa = 0,5. Com fundo preto, a saída é alfa · rgb: r = 0,5·(0,5m + 0,5m²) = 48,06 -> 48; b = 0,25m
 * = 32,0 -> 32. */
static int test_dissolve_meio(void)
{
    char c[700];
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    quad(c, sizeof c, "", "\"shader\":\"godot_dissolve\",\"uniforms\":{\"MainTex\":\"teste6d_meio.png\","
                          "\"DissolveTex\":\"teste6d_meio.png\",\"DissolveAmount\":0.5}");
    int ok = ck(carregar(NULL, c), "carregar quad de dissolve com amount 0,5");
    vfx_seek(0);
    return ok & same_rgb(quadro_sobre((int)o.x, (int)o.y, BLACK), (Color){48, 48, 32, 255}, "dissolve 0,5: mistura calculada");
}

/* Dissolve com amount 1: o alfa vai a 0 (o Godot faz o mesmo), então o fundo verde aparece intacto. O fundo não é
 * branco para que um quad desenhado em branco (como o da 6C) não passe por isso. Controle: com amount 0, o mesmo quad
 * aparece sobre o verde (cinza 128), o que prova que a camada foi desenhada e que "fundo intacto" não é "nada saiu". */
static int test_dissolve_um(void)
{
    char c[700];
    const Color verde = {30, 150, 60, 255};
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    const char *mat = "\"shader\":\"godot_dissolve\",\"uniforms\":{\"MainTex\":\"teste6d_meio.png\","
                      "\"DissolveTex\":\"teste6d_meio.png\",\"DissolveAmount\":%s}";
    char m[300];
    snprintf(m, sizeof m, mat, "0");
    quad(c, sizeof c, "", m);
    int ok = ck(carregar(NULL, c), "carregar quad de dissolve com amount 0 (controle)");
    vfx_seek(0);
    ok &= same_rgb(quadro_sobre((int)o.x, (int)o.y, verde), (Color){128, 128, 128, 255}, "controle: amount 0 cobre o verde com 128");
    snprintf(m, sizeof m, mat, "1");
    quad(c, sizeof c, "", m);
    ok &= ck(carregar(NULL, c), "carregar quad de dissolve com amount 1");
    vfx_seek(0);
    return ok & same_rgb(quadro_sobre((int)o.x, (int)o.y, verde), verde, "dissolve 1: alfa 0, fundo intacto");
}

/* Malha Cylinder.obj (tubo de x e z em ±0,75 e y de 0 a 3,75) na origem, sem material de shader, blend add: o centro
 * do tubo, (0; 1,875; 0), fica coberto pelas paredes e sai branco. */
static int test_malha_centro(void)
{
    const char *camada =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"draw\":{\"mesh\":\"demo/Models/Cylinder.obj\"},\"material\":{\"blend\":\"add\"}}";
    Vector2 p = projetar(camera_padrao(), (Vector3){0, 1.875f, 0});
    int ok = ck(carregar(NULL, camada), "carregar malha Cylinder.obj");
    vfx_seek(0);
    return ok & same_rgb(quadro_sobre((int)p.x, (int)p.y, BLACK), WHITE, "malha: o centro do tubo está coberto");
}

/* Escala x 2 (transform com a base diag(2,1,1)) alarga o tubo até x = ±1,5. O ponto (1,1; 1,875; 0) fica fora com
 * escala 1 (a silhueta vai até ~0,127 do quadro, e o ponto está em 1,1/6 = 0,183) e dentro com escala 2 (até ~0,258). */
static int test_malha_escala(void)
{
    const char *base =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"draw\":{\"mesh\":\"demo/Models/Cylinder.obj\"},\"material\":{\"blend\":\"add\"}%s}";
    char camada[400];
    Vector2 p = projetar(camera_padrao(), (Vector3){1.1f, 1.875f, 0});
    int ok = 1;
    snprintf(camada, sizeof camada, base, "");
    ok &= ck(carregar(NULL, camada), "carregar malha com escala 1");
    vfx_seek(0);
    ok &= same_rgb(quadro_sobre((int)p.x, (int)p.y, BLACK), BLACK, "escala 1: (1,1; 1,875; 0) fica de fora");
    snprintf(camada, sizeof camada, base, ",\"transform\":[2,0,0,0,1,0,0,0,1,0,0,0]");
    ok &= ck(carregar(NULL, camada), "carregar malha com escala x 2");
    vfx_seek(0);
    return ok & same_rgb(quadro_sobre((int)p.x, (int)p.y, BLACK), WHITE, "escala x 2: (1,1; 1,875; 0) fica coberto");
}

/* Billboard com a câmera de lado (em x = 6, olhando a origem): a malha gira para a câmera e o centro do tubo continua
 * coberto. */
static int test_malha_billboard_lado(void)
{
    const char *camada =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"draw\":{\"mesh\":\"demo/Models/Cylinder.obj\"},\"material\":{\"blend\":\"add\",\"billboard\":\"enabled\"}}";
    const char *lado = "{\"position\":[6,1.875,0],\"target\":[0,1.875,0],\"fov\":50}";
    Camera3D cam = {{6, 1.875f, 0}, {0, 1.875f, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
    Vector2 p = projetar(cam, (Vector3){0, 1.875f, 0});
    int ok = ck(carregar(lado, camada), "carregar malha billboard com a câmera de lado");
    vfx_seek(0);
    return ok & same_rgb(quadro_sobre((int)p.x, (int)p.y, BLACK), WHITE, "billboard de lado: centro coberto");
}

/* Quad com a base girada 180° em y (a frente olha para trás) e shader de rolagem com alfa 1: com cull back some; com
 * cull disabled aparece (o material do Godot é cull disabled). */
static int test_quad_cull(void)
{
    char c[700];
    const char *virado = "\"transform\":[-1,0,0,0,1,0,0,0,-1,0,0,0],";
    const char *mat = "\"shader\":\"godot_scroll\",\"cull\":\"%s\",\"uniforms\":{\"MainTex\":\"teste6d_branco.png\","
                      "\"Mask\":\"teste6d_branco.png\"}";
    char m[300];
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    snprintf(m, sizeof m, mat, "back");
    quad(c, sizeof c, virado, m);
    int ok = ck(carregar(NULL, c), "carregar quad virado com cull back");
    vfx_seek(0);
    ok &= same_rgb(quadro_sobre((int)o.x, (int)o.y, BLACK), BLACK, "cull back: a face de trás some");
    snprintf(m, sizeof m, mat, "disabled");
    quad(c, sizeof c, virado, m);
    ok &= ck(carregar(NULL, c), "carregar quad virado com cull disabled");
    vfx_seek(0);
    return ok & same_rgb(quadro_sobre((int)o.x, (int)o.y, BLACK), WHITE, "cull disabled: a face de trás aparece");
}

/* Dois texels: preto à esquerda e branco à direita (2x1). */
static void criar_par(void)
{
    Image p = GenImageColor(2, 1, BLACK);
    ImageDrawPixel(&p, 1, 0, WHITE);
    ExportImage(p, PNG_PAR);
    UnloadImage(p);
}

/* Filtro bilinear: a máscara de 2 px amostrada no meio (uv 0,5, centro do quad em x = 0) dá cinza, a média dos dois
 * texels. Com o filtro nearest o pixel sairia preto (0) ou branco (255). A faixa 64..192 aceita o erro de meio pixel
 * da projeção (uv ± 0,008, que muda o valor em uns 4 níveis). */
static int test_filtro_bilinear(void)
{
    char c[600];
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    quad(c, sizeof c, "", "\"shader\":\"godot_scroll\",\"uniforms\":{\"MainTex\":\"teste6d_branco.png\","
                          "\"Mask\":\"teste6d_par.png\"}");
    int ok = ck(carregar(NULL, c), "carregar quad com máscara de 2 px");
    vfx_seek(0);
    Color got = quadro_sobre((int)o.x, (int)o.y, BLACK);
    return ok & ck(got.r > 64 && got.r < 192 && got.r == got.g && got.g == got.b,
                   "filtro bilinear: o meio de preto e branco dá cinza");
}

/* Mosaico do dissolve: DissolveTex com listras (branco em uv < 0,5). Com main = dissolve = cinza 128 e amount 0,5, o
 * branco dá (64, 64, 32) e o preto dá (32, 32, 32). O ponto x = -0,6 tem uv 0,2: com DissolveTiling [4,1] o uv do
 * dissolve vira 0,8 (preto); com o padrão [1,1] continua 0,2 (branco). */
static int test_dissolve_tiling(void)
{
    char c[700], m[300];
    Vector2 p = projetar(camera_padrao(), (Vector3){-0.6f, 0, 0});
    const char *mat = "\"shader\":\"godot_dissolve\",\"uniforms\":{\"MainTex\":\"teste6d_meio.png\","
                      "\"DissolveTex\":\"teste6d_listras.png\",\"DissolveAmount\":0.5,\"DissolveTiling\":%s,\"DissolveSpeed\":[0,0]}";
    snprintf(m, sizeof m, mat, "[1,1]");
    quad(c, sizeof c, "", m);
    int ok = ck(carregar(NULL, c), "carregar dissolve com listras, tiling padrão");
    vfx_seek(0);
    ok &= same_rgb(quadro_sobre((int)p.x, (int)p.y, BLACK), (Color){64, 64, 32, 255}, "tiling padrão: uv 0,2 é branco");
    snprintf(m, sizeof m, mat, "[4,1]");
    quad(c, sizeof c, "", m);
    ok &= ck(carregar(NULL, c), "carregar dissolve com DissolveTiling [4,1]");
    vfx_seek(0);
    return ok & same_rgb(quadro_sobre((int)p.x, (int)p.y, BLACK), (Color){32, 32, 32, 255}, "DissolveTiling [4,1]: uv 0,8 é preto");
}

/* Movimento do dissolve: DissolveSpeed (0,5; 0) desloca o uv em u_time · Speed. No quadro 60 (u_time 1 s) o uv do
 * ponto vai de 0,2 a 0,7 (preto); no quadro 0 continua branco. */
static int test_dissolve_speed(void)
{
    char c[700];
    Vector2 p = projetar(camera_padrao(), (Vector3){-0.6f, 0, 0});
    quad(c, sizeof c, "", "\"shader\":\"godot_dissolve\",\"uniforms\":{\"MainTex\":\"teste6d_meio.png\","
                          "\"DissolveTex\":\"teste6d_listras.png\",\"DissolveAmount\":0.5,\"DissolveSpeed\":[0.5,0],\"DissolveTiling\":[1,1]}");
    int ok = ck(carregar(NULL, c), "carregar dissolve com DissolveSpeed");
    vfx_seek(0);
    ok &= same_rgb(quadro_sobre((int)p.x, (int)p.y, BLACK), (Color){64, 64, 32, 255}, "DissolveSpeed, quadro 0: uv 0,2 branco");
    vfx_seek(60);
    return ok & same_rgb(quadro_sobre((int)p.x, (int)p.y, BLACK), (Color){32, 32, 32, 255}, "DissolveSpeed, quadro 60: uv 0,7 preto");
}

/* Tint do quad: fragColor (a cor da partícula) multiplica main e mask (brancos): COLOR (1,0,0,1) sai vermelho puro. */
static int test_tint_quad(void)
{
    char c[600];
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    quad(c, sizeof c, "\"color\":[1,0,0,1],", "\"shader\":\"godot_scroll\",\"uniforms\":{\"MainTex\":\"teste6d_branco.png\","
                                                "\"Mask\":\"teste6d_branco.png\"}");
    int ok = ck(carregar(NULL, c), "carregar quad vermelho com shader");
    vfx_seek(0);
    return ok & same_rgb(quadro_sobre((int)o.x, (int)o.y, BLACK), (Color){255, 0, 0, 255}, "tint do quad: vermelho puro");
}

/* Tint da malha: o vértice do Cylinder é branco (sem cor), então colDiffuse (a cor da partícula) dá o verde do centro. */
static int test_malha_tingida(void)
{
    const char *camada =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"color\":[0,1,0,1],\"draw\":{\"mesh\":\"demo/Models/Cylinder.obj\"},"
        "\"material\":{\"shader\":\"godot_scroll\",\"uniforms\":{\"MainTex\":\"teste6d_branco.png\",\"Mask\":\"teste6d_branco.png\"}}}";
    Vector2 p = projetar(camera_padrao(), (Vector3){0, 1.875f, 0});
    int ok = ck(carregar(NULL, camada), "carregar malha tingida de verde com shader");
    vfx_seek(0);
    return ok & same_rgb(quadro_sobre((int)p.x, (int)p.y, BLACK), (Color){0, 255, 0, 255}, "malha tingida: centro verde");
}

/* Controle do cull back: a quad de frente (base identidade, virada para a câmera) aparece. test_quad_cull só prova
 * que a de trás some; este prova que a de frente não some junto. */
static int test_cull_frente(void)
{
    char c[700];
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    quad(c, sizeof c, "", "\"shader\":\"godot_scroll\",\"cull\":\"back\",\"uniforms\":{\"MainTex\":\"teste6d_branco.png\","
                          "\"Mask\":\"teste6d_branco.png\"}");
    int ok = ck(carregar(NULL, c), "carregar quad de frente com cull back");
    vfx_seek(0);
    return ok & same_rgb(quadro_sobre((int)o.x, (int)o.y, BLACK), WHITE, "cull back: a face de frente aparece");
}

int main(void)
{
    if (!gpu_open("test_material3d")) return SKIP_CODE;
    criar_texturas();
    criar_par();
    int ok = ck(carregar_shader("godot_scroll") && carregar_shader("godot_dissolve"), "carregar shaders godot_*.fs");
    ok &= test_scroll_produto();
    ok &= test_scroll_velocidade();
    ok &= test_dissolve_zero();
    ok &= test_dissolve_meio();
    ok &= test_dissolve_um();
    ok &= test_malha_centro();
    ok &= test_malha_escala();
    ok &= test_malha_billboard_lado();
    ok &= test_quad_cull();
    ok &= test_filtro_bilinear();
    ok &= test_dissolve_tiling();
    ok &= test_dissolve_speed();
    ok &= test_tint_quad();
    ok &= test_malha_tingida();
    ok &= test_cull_frente();
    vfx_load_json("{\"id\":\"vazio\",\"duration\":1,\"seed\":1,\"layers\":[]}");
    apagar_texturas();
    CloseWindow();
    return ok ? 0 : 1;
}
