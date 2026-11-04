/* Cor HDR da partícula 3D (Fase 6F): a cor chega à cena sem cortar em 1 (cor/8 no vértice, ×8 no shader).
 * Precisa de GPU: sem ela o teste sai com SKIP. Os esperados são os números do enunciado, escritos à mão. */
#include <stdio.h>
#include <string.h>
#include "harness.h"

/* Uma partícula parada na origem, quad 4x4 (cobre o centro da tela na câmera padrão), sem velocidade nem gravidade. */
#define PARTICULA "{\"type\":\"particles3d\",\"life\":60,\"amount\":1,\"one_shot\":true,\"gravity\":[0,0,0],"          \
                  "\"speed\":{\"min\":0,\"max\":0},\"draw\":{\"mesh\":\"quad\",\"size\":[4,4]},"
#define CABECALHO "{\"id\":\"h\",\"duration\":60,\"seed\":1,\"layers\":["
#define GLOW ",\"glow\":{\"enabled\":true,\"threshold\":1,\"scale\":1.5,\"intensity\":1,\"levels\":[0,1,0,0,0,0,0]}"
/* Textura principal e máscara do godot_scroll como gradientes sólidos (sem arquivo): 0,25 e branco. */
#define GRADIENTE_CINZA "{\"gradient\":[[0,\"#404040ff\"],[1,\"#404040ff\"]],\"from\":[0,0],\"to\":[1,1],\"repeat\":0}"
#define GRADIENTE_BRANCO "{\"gradient\":[[0,\"#ffffffff\"],[1,\"#ffffffff\"]],\"from\":[0,0],\"to\":[1,1],\"repeat\":0}"

static Texture2D sprite;

static int perto(int obtido, int esperado, int tol) { return obtido >= esperado - tol && obtido <= esperado + tol; }

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

/* Cena half float com o efeito json (no frame 5), pós-processada para 8 bits: a imagem sai de cabeça para baixo. */
static Image cena(const char *json)
{
    RenderTexture2D scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(WIDTH, HEIGHT);
    Image img;
    if (vfx_load_json(json)) printf("  carga: %s\n", vfx_last_error());
    vfx_seek(5);
    BeginTextureMode(scene);
    ClearBackground(BLACK);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene, out);
    img = LoadImageFromTexture(out.texture);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return img;
}

static Color no_centro(Image img) { return ((Color *)img.data)[(HEIGHT / 2) * WIDTH + WIDTH / 2]; }

/* Soma do RGB de toda a imagem, em 0..1 por canal: a energia que a cena deixa na tela. */
static double soma(Image img)
{
    double e = 0;
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        Color c = ((Color *)img.data)[i];
        e += (c.r + c.g + c.b) / 255.0;
    }
    return e;
}

/* Quanto o glow acrescenta à tela: mesma cena com e sem o bloco "glow". */
static double ganho_do_glow(const char *com, const char *sem)
{
    Image a = cena(com), b = cena(sem);
    double g = soma(a) - soma(b);
    UnloadImage(a);
    UnloadImage(b);
    return g;
}

/* Partícula [1.5, 3, 4] com textura cinza 0,25 e alfa: 0,25 × [1.5, 3, 4] = (96, 191, 255). Antes: (64, 64, 64).
 * Tolerância ±3: a textura é 64/255 (0,251), e o vértice é quantizado em 8 bits. */
static int test_padrao_cinza(void)
{
    char json[700];
    Image img;
    Color c;
    int ok;
    snprintf(json, sizeof json, CABECALHO PARTICULA "\"color\":[1.5,3,4,1],"
             "\"material\":{\"texture\":\"testes/hdr_cinza.png\",\"blend\":\"alpha\",\"cull\":\"disabled\"}}]}");
    img = cena(json);
    c = no_centro(img);
    ok = ck(perto(c.r, 96, 3) && perto(c.g, 191, 3) && perto(c.b, 255, 3), "material padrão: cor HDR com textura 0,25");
    if (!ok) printf("  obtido (%d,%d,%d), esperado (96,191,255)\n", c.r, c.g, c.b);
    UnloadImage(img);
    return ok;
}

/* Carrega shaders/<nome>.fs, o fonte real do projeto (não uma cópia). 1 = carregou. */
static int carrega_fs(const char *nome)
{
    char caminho[64], fonte[4096];
    FILE *f;
    size_t n;
    snprintf(caminho, sizeof caminho, "shaders/%s.fs", nome);
    f = fopen(caminho, "rb");
    if (!f) return 0;
    n = fread(fonte, 1, sizeof fonte - 1, f);
    fonte[n] = '\0';
    fclose(f);
    return vfx_load_shader(nome, fonte) == 0;
}

/* O godot_scroll dá o mesmo resultado: o alfa 0,25 (main × mask) faz o papel da textura cinza. */
static int test_godot_scroll(void)
{
    char json[900];
    Image img;
    Color c;
    int ok;
    snprintf(json, sizeof json, CABECALHO PARTICULA "\"color\":[1.5,3,4,1],"
             "\"material\":{\"shader\":\"godot_scroll\",\"cull\":\"disabled\",\"blend\":\"alpha\","
             "\"uniforms\":{\"Speed\":[0,0],\"MainTex\":" GRADIENTE_CINZA ",\"Mask\":" GRADIENTE_BRANCO "}}}]}");
    if (!carrega_fs("godot_scroll")) return ck(0, "carregar shaders/godot_scroll.fs");
    img = cena(json);
    c = no_centro(img);
    ok = ck(perto(c.r, 96, 3) && perto(c.g, 191, 3) && perto(c.b, 255, 3), "godot_scroll: cor HDR com main 0,25 e mask branco");
    if (!ok) printf("  obtido (%d,%d,%d), esperado (96,191,255)\n", c.r, c.g, c.b);
    UnloadImage(img);
    return ok;
}

/* Malha com cor HDR (4,4,4): o glow só enxerga a energia acima de 1 se a malha chegou à cena acima de 1. */
static int test_malha_hdr(void)
{
    char json[900];
    double g;
    snprintf(json, sizeof json, CABECALHO "{\"type\":\"particles3d\",\"life\":60,\"amount\":1,\"one_shot\":true,"
             "\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},\"draw\":{\"mesh\":\"demo/Models/Ring.obj\",\"size\":[2,2]},"
             "\"color\":[4,4,4,1],\"material\":{\"blend\":\"alpha\"}}]" GLOW "}");
    g = ganho_do_glow(json, CABECALHO "{\"type\":\"particles3d\",\"life\":60,\"amount\":1,\"one_shot\":true,"
                      "\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},\"draw\":{\"mesh\":\"demo/Models/Ring.obj\",\"size\":[2,2]},"
                      "\"color\":[4,4,4,1],\"material\":{\"blend\":\"alpha\"}}]}");
    return ck(g > 100, "malha com cor HDR chega acima de 1 à cena (glow com threshold 1 acende)");
}

/* Glow alimentado só por HDR: uma partícula [4.5, 3, 2] com threshold 1 acende halo. Antes o máximo era 1 e o halo era nulo. */
static int test_glow_hdr(void)
{
    char com[700], sem[500];
    double g;
    snprintf(com, sizeof com, CABECALHO PARTICULA "\"color\":[4.5,3,2,1],\"material\":{\"blend\":\"alpha\"}}]" GLOW "}");
    snprintf(sem, sizeof sem, CABECALHO PARTICULA "\"color\":[4.5,3,2,1],\"material\":{\"blend\":\"alpha\"}}]}");
    g = ganho_do_glow(com, sem);
    return ck(g > 100, "partícula HDR sozinha acende o glow (threshold 1)");
}

/* Controle LDR: partícula com cor [0.9, 0.6, 0.4] (todo canal abaixo do limiar 1) não acende o glow: ganho exatamente 0,
 * e a partícula aparece (não é vácuo). */
static int test_controle_ldr(void)
{
    char com[700], sem[500];
    Image s;
    int visivel;
    double g;
    snprintf(com, sizeof com, CABECALHO PARTICULA "\"color\":[0.9,0.6,0.4,1],\"material\":{\"blend\":\"alpha\"}}]" GLOW "}");
    snprintf(sem, sizeof sem, CABECALHO PARTICULA "\"color\":[0.9,0.6,0.4,1],\"material\":{\"blend\":\"alpha\"}}]}");
    g = ganho_do_glow(com, sem);
    s = cena(sem);
    visivel = soma(s) > 0;
    UnloadImage(s);
    return ck(g == 0.0 && visivel, "controle LDR: cor abaixo do limiar 1 dá ganho exatamente 0 (a partícula aparece)");
}

/* MEDIUM 1: com a tabela de shaders cheia de shaders do usuário, o slot interno __vfx_hdr ainda tem de existir; sem a
 * reserva, a partícula padrão some em silêncio. Roda depois de test_godot_scroll (que já ocupa um slot de usuário) e antes
 * de qualquer desenho padrão, que é quando o slot interno é criado. */
static int test_slots_usuario(void)
{
    static const char *FONTE = "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\nuniform sampler2D texture0;\n"
                               "void main() { finalColor = texture(texture0, fragTexCoord) * fragColor; }\n";
    char nome[VFX_NAME_LEN], json[700];
    Image img;
    Color c;
    int ok = 1;
    for (int i = 0; i < VFX_MAX_LAYERS - 1; i++) {
        snprintf(nome, sizeof nome, "usuario%d", i);
        ok &= ck(vfx_load_shader(nome, FONTE) == 0, "carregar shader de usuário");
    }
    ok &= ck(vfx_load_shader("__x", FONTE) != 0, "o prefixo __ é reservado aos shaders internos: recusado");
    snprintf(json, sizeof json, CABECALHO PARTICULA "\"color\":[1.5,3,4,1],"
             "\"material\":{\"texture\":\"testes/hdr_cinza.png\",\"blend\":\"alpha\",\"cull\":\"disabled\"}}]}");
    img = cena(json);
    c = no_centro(img);
    ok &= ck(perto(c.r, 96, 3) && perto(c.g, 191, 3) && perto(c.b, 255, 3), "tabela cheia de shaders de usuário: partícula padrão aparece");
    if (!ok) printf("  obtido (%d,%d,%d), esperado (96,191,255)\n", c.r, c.g, c.b);
    UnloadImage(img);
    return ok;
}

/* Malha com cor LDR (0.5, 0.25, 0.125): o canal mais claro da tela é a cor mesma (128, 64, 32). Sem o /8 no colDiffuse da
 * malha, o shader a levaria a 4.0 e o pixel sairia saturado (255). */
static int test_malha_cor(void)
{
    char json[900];
    Image img;
    int r = 0, g = 0, b = 0, ok;
    snprintf(json, sizeof json, CABECALHO "{\"type\":\"particles3d\",\"life\":60,\"amount\":1,\"one_shot\":true,"
             "\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},\"draw\":{\"mesh\":\"demo/Models/Ring.obj\",\"size\":[2,2]},"
             "\"color\":[0.5,0.25,0.125,1],\"material\":{\"blend\":\"alpha\"}}]}");
    img = cena(json);
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        Color c = ((Color *)img.data)[i];
        r = c.r > r ? c.r : r;
        g = c.g > g ? c.g : g;
        b = c.b > b ? c.b : b;
    }
    ok = ck(perto(r, 128, 4) && perto(g, 64, 4) && perto(b, 32, 4), "malha com cor LDR: máximo por canal = a cor (128,64,32)");
    if (!ok) printf("  máximo (%d,%d,%d), esperado (128,64,32)\n", r, g, b);
    UnloadImage(img);
    return ok;
}

int main(void)
{
    int ok;
    if (!gpu_open("test_hdr")) return SKIP_CODE;
    sprite = LoadTexture("sprites/teste.png");
    ok = test_godot_scroll();
    ok &= test_slots_usuario(); /* depois do godot_scroll (16º slot de usuário) e antes de qualquer desenho padrão */
    ok &= test_padrao_cinza();
    ok &= test_malha_hdr();
    ok &= test_glow_hdr() & test_controle_ldr();
    ok &= test_malha_cor();
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
