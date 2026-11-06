/* Dissolve com cor HDR (Fase 6F, godot_dissolve): o vértice leva rgb/8, a mistura multiplica e o shader volta ×8, então
 * a cor chega à cena sem cortar em 1. O shader é o fonte real shaders/godot_dissolve.fs. Os esperados são os números
 * do enunciado, escritos à mão. Precisa de GPU: sem ela o teste sai com SKIP. */
#include <stdio.h>
#include <string.h>
#include "harness.h"

/* Uma partícula parada na origem, quad 4x4 (cobre o centro da tela), sem velocidade nem gravidade. */
#define PARTICULA "{\"type\":\"particles3d\",\"life\":60,\"amount\":1,\"one_shot\":true,\"gravity\":[0,0,0],"  \
                  "\"speed\":{\"min\":0,\"max\":0},\"draw\":{\"mesh\":\"quad\",\"size\":[4,4]},"
#define CABECALHO "{\"id\":\"h\",\"duration\":60,\"seed\":1,\"layers\":["
#define GLOW ",\"glow\":{\"enabled\":true,\"threshold\":1,\"scale\":1.5,\"intensity\":1,\"levels\":[0,1,0,0,0,0,0]}"
/* Gradientes sólidos (sem arquivo): 0,25 (#404040 = 64/255) e branco opaco. */
#define GRADIENTE_CINZA "{\"gradient\":[[0,\"#404040ff\"],[1,\"#404040ff\"]],\"from\":[0,0],\"to\":[1,1],\"repeat\":0}"
#define GRADIENTE_BRANCO "{\"gradient\":[[0,\"#ffffffff\"],[1,\"#ffffffff\"]],\"from\":[0,0],\"to\":[1,1],\"repeat\":0}"
/* Material dissolve com DissolveAmount 0: a textura principal passa inteira. `TEX` é o gradiente da MainTex. */
#define MATERIAL(TEX) "\"material\":{\"shader\":\"godot_dissolve\",\"cull\":\"disabled\",\"blend\":\"alpha\",\"uniforms\":{" \
                       "\"MainTex\":" TEX ",\"DissolveTex\":" GRADIENTE_BRANCO ",\"DissolveAmount\":0,"                  \
                       "\"DissolveTiling\":[1,1],\"DissolveSpeed\":[0,0]}}"

/* A conta do vértice (rgb/VFX_HDR_SCALE) e a do shader (×8) são o mesmo número: mudar a escala quebra a compilação. */
typedef char assert_hdr_scale[(VFX_HDR_SCALE == 8) ? 1 : -1];

static Texture2D sprite;
static int cena_ok = 1;

static int perto(int obtido, int esperado, int tol) { return obtido >= esperado - tol && obtido <= esperado + tol; }

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

/* Cena half float com o efeito json (no quadro 5), pós-processada para 8 bits. Erro de carga derruba cena_ok. */
static Image cena(const char *json)
{
    RenderTexture2D scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(WIDTH, HEIGHT);
    Image img;
    if (vfx_load_json(json) != 0) {
        printf("FAIL carga: %s\n", vfx_last_error());
        cena_ok = 0;
    }
    vfx_seek(0);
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

/* Pixel central da imagem de cena(), sem dados = falha. A imagem sai de cabeça para baixo. */
static Color no_centro(Image img)
{
    if (!img.data) {
        cena_ok = 0;
        return (Color){0, 0, 0, 0};
    }
    return ((Color *)img.data)[(HEIGHT / 2) * WIDTH + WIDTH / 2];
}

/* Soma do RGB da imagem inteira, em 0..1 por canal: a energia que a cena deixa na tela. */
static double soma(Image img)
{
    double e = 0;
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        Color c = ((Color *)img.data)[i];
        e += (c.r + c.g + c.b) / 255.0;
    }
    return e;
}

/* Quanto o glow acrescenta à tela: a mesma cena com e sem o bloco "glow". Libera as duas imagens. */
static double ganho_do_glow(const char *com, const char *sem)
{
    Image a = cena(com), b = cena(sem);
    double g = soma(a) - soma(b);
    UnloadImage(a);
    UnloadImage(b);
    return g;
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

/* Partícula [1.5, 3, 4] com MainTex 0,25: 0,25 × [1.5, 3, 4] = (96, 191, 255). Tolerância ±3 (a textura é 64/255 e o
 * vértice é quantizado em 8 bits). Os três canais são distintos, então é cor HDR e não saturação. */
static int test_padrao_dissolve(void)
{
    char json[1200];
    Image img;
    Color c;
    int ok;
    snprintf(json, sizeof json, CABECALHO PARTICULA "\"color\":[1.5,3,4,1]," MATERIAL(GRADIENTE_CINZA) "}]}");
    img = cena(json);
    if (!ck(img.data != NULL, "img.data nulo")) return 0;
    c = no_centro(img);
    ok = ck(perto(c.r, 96, 3) && perto(c.g, 191, 3) && perto(c.b, 255, 3), "dissolve: cor HDR com MainTex 0,25");
    if (!ok) printf("  obtido (%d,%d,%d), esperado (96,191,255)\n", c.r, c.g, c.b);
    UnloadImage(img);
    return ok;
}

/* Energia acima de 1 sobrevive ao dissolve: partícula [4.5, 3, 2] com MainTex branco acende o glow (threshold 1). */
static int test_ganho_glow(void)
{
    char com[1200], sem[1200];
    snprintf(com, sizeof com, CABECALHO PARTICULA "\"color\":[4.5,3,2,1]," MATERIAL(GRADIENTE_BRANCO) "}]" GLOW "}");
    snprintf(sem, sizeof sem, CABECALHO PARTICULA "\"color\":[4.5,3,2,1]," MATERIAL(GRADIENTE_BRANCO) "}]}");
    return ck(ganho_do_glow(com, sem) > 100, "dissolve preserva energia > 1: o glow acende com a cor HDR");
}

int main(void)
{
    int ok;
    if (!gpu_open("test_hdr_dissolve")) return SKIP_CODE;
    sprite = LoadTexture("sprites/teste.png");
    ok = ck(sprite.id != 0 && carrega_fs("godot_dissolve"), "carregar shaders/godot_dissolve.fs");
    ok &= test_padrao_dissolve();
    ok &= test_ganho_glow();
    UnloadTexture(sprite);
    CloseWindow();
    return (ok && cena_ok) ? 0 : 1;
}
