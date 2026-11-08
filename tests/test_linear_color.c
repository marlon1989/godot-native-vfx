/* Fase 6H-H3, dupla conversão sRGB->linear da cor da partícula (GPU, C-H3-01..09). Os esperados vêm de
 * tests/fixtures/6h3/h3_tabela.txt (gen_h3.py, independente do código). Dois oráculos: o arquivo contra um powf deste teste
 * (±1, antes da GPU) e a GPU contra o arquivo (±2). S1: R1..R6 no padrão e no godot_scroll, R7 no padrão; S3: godot_dissolve = godot_scroll;
 * S2: duas camadas com modos diferentes no mesmo efeito; U: shader do usuário sem u_hdr vê só a rampa; N: a borda com o teto
 * não vira NaN. Sem GPU, SKIP (depois do oráculo, que roda sem GPU). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "harness.h"

#define CENA 1024 /* alvo quadrado: com fov 50 e a câmera do contrato, uma unidade de altura cobre 1024 px */
#define CENTRO 512
#define TOL 2 /* GPU contra o arquivo (bilinear, half float, byte): não aumentar */
#define TOL_ORACULO 1.0f /* powf deste teste contra o arquivo */
#define LINHAS 7
#define MODOS 4
#define ENTRADAS 26 /* R1..R6 em 4 modos, R7 só nos padrão (o godot_scroll não tem R7: gen_h3.py) */
#define IDX_R1 0
#define IDX_R2 1
#define PADRAO_TRUE 0
#define PADRAO_FALSE 1
#define SCROLL_TRUE 2
#define SCROLL_FALSE 3
#define TABELA_ARQ "tests/fixtures/6h3/h3_tabela.txt"
#define TEX_R7 ",\"texture\":\"testes/hdr_quase_preto.png\"" /* sprites/testes/hdr_quase_preto.png: RGB 2/255 */
#define GRAD_BRANCO "{\"gradient\":[[0,\"#ffffffff\"],[1,\"#ffffffff\"]],\"from\":[0,0],\"to\":[1,1],\"repeat\":0}"
#define FONTE_USUARIO "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\nuniform vec4 colDiffuse;\n" \
                      "void main() { finalColor = fragColor * colDiffuse; }\n"

/* Uma linha de gen_h3.py: cor da camada, rampa (bytes RGB), alfa (byte) e albedo (byte; 255 = quad branco). */
typedef struct { const char *nome; double cor[3]; int rampa[3]; int alfa; int tex; } Linha;
static const Linha LINHAS_IN[LINHAS] = {
    {"R1", {0.9, 0.7, 0.5}, {204, 153, 102}, 153, 255},
    {"R2", {2.0, 1.5, 1.0}, {64, 48, 32}, 128, 255},
    {"R3", {1.7, 2.3, 3.4}, {64, 64, 64}, 74, 255},
    {"R4", {1.7, 2.3, 3.4}, {255, 255, 255}, 255, 255},
    {"R5", {8, 8, 8}, {1, 1, 1}, 255, 255},
    {"R6", {16, 16, 16}, {1, 1, 1}, 255, 255},
    {"R7", {8, 8, 8}, {255, 255, 255}, 3, 2}, /* tint 107 061 > 65504; 65504 x s2l(2/255) x 3/255 < 1: o teto aparece */
};
static const char *const MODO_NOME[MODOS] = {"padrao_vtx_true", "padrao_vtx_false", "portado_vtx_true", "portado_vtx_false"};

/* Uma linha do arquivo: índice da linha e do modo, e o RGB esperado (bytes). */
typedef struct { int linha, modo, rgb[3]; } Esperado;
static Esperado esperados[ENTRADAS];
static int n_esperados;
static int ok = 1;
static int carga_falhou;

static void ck(int cond, const char *what)
{
    if (!cond) {
        ok = 0;
        printf("FAIL %s\n", what);
    }
}

/* Oráculo 2 (powf, sem o código de produção): s2l sem teto superior, l2s com clamp em [0, 1] (C-H3-01). */
static float s2l_c(float x)
{
    x = x > 0 ? x : 0;
    return x < 0.04045f ? x / 12.92f : powf((x + 0.055f) / 1.055f, 2.4f);
}

static float l2s_c(float x)
{
    x = x > 0 ? (x > 1 ? 1 : x) : 0;
    return x < 0.0031308f ? 12.92f * x : 1.055f * powf(x, 1 / 2.4f) - 0.055f;
}

/* Cor da camada limitada a [0, 8] no canal sRGB de entrada (C-H3-02): NaN e negativo caem em 0. */
static float clamp8(float x) { return x > 0 ? (x > 8 ? 8 : x) : 0; }

/* Canal de uma linha no modo, em 0..255 sem arredondar (C-H3-02..07, a mesma conta do gen_h3.py, em C). */
static float pixel_ref(const Linha *l, int c, int modo)
{
    float tint = s2l_c(clamp8((float)l->cor[c])) * (l->rampa[c] / 255.0f);
    float alb = s2l_c(l->tex / 255.0f), a = l->alfa / 255.0f;
    if (modo == PADRAO_TRUE) tint = fminf(s2l_c(tint), 65504.0f); /* C-H3-07: máximo do half float */
    return 255.0f * l2s_c(alb * tint * a);
}

static int indice_linha(const char *nome)
{
    for (int i = 0; i < LINHAS; i++)
        if (strcmp(LINHAS_IN[i].nome, nome) == 0) return i;
    return -1;
}

static int indice_modo(const char *nome)
{
    for (int i = 0; i < MODOS; i++)
        if (strcmp(MODO_NOME[i], nome) == 0) return i;
    return -1;
}

/* Lê h3_tabela.txt ("nome modo r g b" por linha; '#' é comentário). 1 = as 28 entradas no formato. */
static int le_tabela(void)
{
    FILE *f = fopen(TABELA_ARQ, "r");
    char linha[160], nome[8], modo[32];
    int formato_ok = 1;
    n_esperados = 0;
    if (!f) return 0;
    while (formato_ok && fgets(linha, sizeof linha, f)) {
        Esperado e;
        if (linha[0] == '#') continue;
        if (sscanf(linha, "%7s %31s %d %d %d", nome, modo, &e.rgb[0], &e.rgb[1], &e.rgb[2]) != 5) break;
        e.linha = indice_linha(nome);
        e.modo = indice_modo(modo);
        if (e.linha < 0 || e.modo < 0 || n_esperados == ENTRADAS) break;
        esperados[n_esperados++] = e;
    }
    formato_ok = !ferror(f) && feof(f);
    fclose(f);
    return formato_ok && n_esperados == ENTRADAS;
}

static const Esperado *esperado(int linha, int modo)
{
    for (int k = 0; k < n_esperados; k++)
        if (esperados[k].linha == linha && esperados[k].modo == modo) return &esperados[k];
    return NULL;
}

/* O arquivo contra o powf deste teste, nas 28 entradas (±1). 1 = todas batem. */
static int confere_oraculo(void)
{
    int todas = 1;
    for (int k = 0; k < n_esperados; k++) {
        const Esperado *e = &esperados[k];
        for (int c = 0; c < 3; c++) {
            float ref = pixel_ref(&LINHAS_IN[e->linha], c, e->modo);
            if (fabsf(ref - e->rgb[c]) > TOL_ORACULO) {
                printf("  %s %s canal %d: arquivo %d, powf %.2f\n", LINHAS_IN[e->linha].nome, MODO_NOME[e->modo], c,
                       e->rgb[c], ref);
                todas = 0;
            }
        }
    }
    ck(todas, "H3 oráculo 2 (powf) contra h3_tabela.txt, ±1");
    return todas;
}

/* Camada 3D de um quad de 1x1: cor HDR (alfa 1), rampa de dois stops iguais e `rest` (chaves extras, terminadas em vírgula:
 * transform e material). */
static void camada(char *buf, size_t n, const Linha *l, const char *rest)
{
    snprintf(buf, n, "{\"type\":\"particles3d\",\"life\":60,\"amount\":1,\"one_shot\":true,\"gravity\":[0,0,0],"
             "\"speed\":{\"min\":0,\"max\":0},\"color\":[%.6g,%.6g,%.6g,1],"
             "\"color_ramp\":[[0,\"#%02x%02x%02x%02x\"],[1,\"#%02x%02x%02x%02x\"]],%s"
             "\"draw\":{\"mesh\":\"quad\",\"size\":[1,1]}}",
             l->cor[0], l->cor[1], l->cor[2], l->rampa[0], l->rampa[1], l->rampa[2], l->alfa, l->rampa[0], l->rampa[1],
             l->rampa[2], l->alfa, rest);
}

/* Efeito com as camadas dadas: câmera de N1 (1024 px), espaço linear, frame 0. */
static void efeito(char *json, size_t n, const char *camadas)
{
    snprintf(json, n, "{\"id\":\"c\",\"duration\":60,\"seed\":1,\"color_space\":\"linear\","
             "\"camera\":{\"position\":[0,0,1.0722535],\"target\":[0,0,0],\"fov\":50},\"layers\":[%s]}", camadas);
}

/* Material padrão (sem shader): aditivo, sem cull, quad plano. `tex` = "" ou TEX_R7 ou outra textura, com a vírgula. */
static void mat_padrao(char *b, size_t n, int vtx, const char *tex)
{
    snprintf(b, n, "\"material\":{\"blend\":\"add\",\"cull\":\"disabled\",\"billboard\":\"none\",\"vertex_srgb\":%s%s},",
             vtx ? "true" : "false", tex);
}

/* Material godot_scroll (MainTex e Mask brancos): a cor do vértice entra como a do padrão. */
static void mat_scroll(char *b, size_t n, int vtx)
{
    snprintf(b, n, "\"material\":{\"shader\":\"godot_scroll\",\"cull\":\"disabled\",\"blend\":\"add\",\"billboard\":\"none\","
             "\"vertex_srgb\":%s,\"uniforms\":{\"Speed\":[0,0],\"MainTex\":" GRAD_BRANCO ",\"Mask\":" GRAD_BRANCO "}},",
             vtx ? "true" : "false");
}

/* Material godot_dissolve com DissolveAmount 0 (MainTex e DissolveTex brancos). */
static void mat_dissolve(char *b, size_t n)
{
    snprintf(b, n, "\"material\":{\"shader\":\"godot_dissolve\",\"cull\":\"disabled\",\"blend\":\"add\",\"billboard\":\"none\","
             "\"vertex_srgb\":false,\"uniforms\":{\"MainTex\":" GRAD_BRANCO ",\"DissolveTex\":" GRAD_BRANCO
             ",\"DissolveAmount\":0,\"DissolveTiling\":[1,1],\"DissolveSpeed\":[0,0]}},");
}

/* Cena do efeito json no frame 0 sobre preto, pós para 8 bits, na ordem da tela (a imagem sai de cabeça para baixo). */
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

static int perto(int obtido, int esperado) { return abs(obtido - esperado) <= TOL; }

/* O pixel contra a linha esperada (±TOL); sem linha (NULL), falha. Imprime o obtido e o esperado quando falha. */
static int casa(Color p, const Esperado *e, const char *nome)
{
    int r = e && perto(p.r, e->rgb[0]) && perto(p.g, e->rgb[1]) && perto(p.b, e->rgb[2]);
    if (!r && e) printf("  %s: obtido (%d,%d,%d), esperado (%d,%d,%d)\n", nome, p.r, p.g, p.b, e->rgb[0], e->rgb[1], e->rgb[2]);
    ck(r, nome);
    return r;
}

/* S1: uma linha da tabela no modo, centro do quad contra o arquivo. */
static int roda_linha(const Esperado *e)
{
    const Linha *l = &LINHAS_IN[e->linha];
    const char *tex = l->tex == 255 ? "" : TEX_R7;
    char mat[512], cam[1024], json[1400], nome[96];
    Image img;
    int r;
    if (e->modo < SCROLL_TRUE) mat_padrao(mat, sizeof mat, e->modo == PADRAO_TRUE, tex);
    else mat_scroll(mat, sizeof mat, e->modo == SCROLL_TRUE);
    camada(cam, sizeof cam, l, mat);
    efeito(json, sizeof json, cam);
    img = render(json);
    snprintf(nome, sizeof nome, "S1 %s %s", l->nome, MODO_NOME[e->modo]);
    r = casa(px(img, CENTRO, CENTRO), e, nome);
    UnloadImage(img);
    return r;
}

static int test_tabela(void)
{
    int todas = 1;
    for (int k = 0; k < n_esperados; k++) todas &= roda_linha(&esperados[k]);
    return todas;
}

/* S3: godot_dissolve com DissolveAmount 0 dá o pixel do godot_scroll (R2, portado vtx false: (207,134,71)). */
static int test_dissolve(void)
{
    char mat[512], cam[1024], json[1400];
    Image img;
    int r;
    mat_dissolve(mat, sizeof mat);
    camada(cam, sizeof cam, &LINHAS_IN[IDX_R2], mat);
    efeito(json, sizeof json, cam);
    img = render(json);
    r = casa(px(img, CENTRO, CENTRO), esperado(IDX_R2, SCROLL_FALSE), "S3 godot_dissolve R2 = godot_scroll R2");
    UnloadImage(img);
    return r;
}

/* S2: duas camadas no mesmo efeito, mesmo shader padrão: a da esquerda é R1 com vtx true e a da direita, R2 com vtx false.
 * Cada metade é a sua linha. O transform leva a base em x (0,5) e a origem em ±0,25. */
static int test_duas_camadas(void)
{
    char m1[512], m2[512], t1[600], t2[600], c1[1024], c2[1024], cam[2112], json[2400];
    Image img;
    int r1, r2;
    mat_padrao(m1, sizeof m1, 1, "");
    mat_padrao(m2, sizeof m2, 0, "");
    snprintf(t1, sizeof t1, "\"transform\":[0.5,0,0,0,1,0,0,0,1,-0.25,0,0],%s", m1);
    snprintf(t2, sizeof t2, "\"transform\":[0.5,0,0,0,1,0,0,0,1,0.25,0,0],%s", m2);
    camada(c1, sizeof c1, &LINHAS_IN[IDX_R1], t1);
    camada(c2, sizeof c2, &LINHAS_IN[IDX_R2], t2);
    snprintf(cam, sizeof cam, "%s,%s", c1, c2);
    efeito(json, sizeof json, cam);
    img = render(json);
    r1 = casa(px(img, CENTRO / 2, CENTRO), esperado(IDX_R1, PADRAO_TRUE), "S2 metade esquerda = R1 vtx true");
    r2 = casa(px(img, CENTRO + CENTRO / 2, CENTRO), esperado(IDX_R2, PADRAO_FALSE), "S2 metade direita = R2 vtx false");
    UnloadImage(img);
    return r1 && r2;
}

/* Shader do usuário sem u_hdr (fonte inline): vê o vértice só com a rampa (C-H3-06 e seção 2). Duas cores diferentes, a mesma
 * rampa cinza 128: o pixel é o mesmo, (188,188,188). */
static int test_usuario(void)
{
    static const char *const MAT = "\"material\":{\"shader\":\"u_sem_hdr\",\"cull\":\"disabled\",\"blend\":\"add\","
                                   "\"billboard\":\"none\"},";
    const Linha cinza[2] = {{"U1", {0.5, 0.2, 0.1}, {128, 128, 128}, 255, 255}, {"U2", {2, 2, 2}, {128, 128, 128}, 255, 255}};
    Esperado v = {0, 0, {0, 0, 0}};
    char cam[1024], json[1400], nome[64];
    Image img;
    int r = 1;
    ck(vfx_load_shader("u_sem_hdr", FONTE_USUARIO) == 0, "shader do usuário sem u_hdr carrega");
    v.rgb[0] = v.rgb[1] = v.rgb[2] = (int)(255.0f * l2s_c(128.0f / 255.0f) + 0.5f);
    for (int k = 0; k < 2; k++) {
        camada(cam, sizeof cam, &cinza[k], MAT);
        efeito(json, sizeof json, cam);
        img = render(json);
        snprintf(nome, sizeof nome, "U shader sem u_hdr, cor %s, rampa cinza 128", cinza[k].nome);
        r &= casa(px(img, CENTRO, CENTRO), &v, nome);
        UnloadImage(img);
    }
    return r;
}

/* N: camada 1 branca (255) e camada 2 [8,8,8] com a Beam01 e vertex_srgb. A linha de centro, da borda ao centro (r = 0..511),
 * fica em 255: sem NaN nem Inf (um deles sairia 0 ou outra cor). Regressão do teto (o caso sem teto é R7 em S1). */
static int test_borda(void)
{
    const Linha b1 = {"N1", {1, 1, 1}, {255, 255, 255}, 255, 255}, b2 = {"N2", {8, 8, 8}, {255, 255, 255}, 255, 255};
    char m1[512], m2[512], c1[1024], c2[1024], cam[2112], json[2400];
    Esperado branco = {0, 0, {255, 255, 255}};
    Image img;
    int ruins = 0, r;
    mat_padrao(m1, sizeof m1, 0, "");
    mat_padrao(m2, sizeof m2, 1, ",\"texture\":\"demo/Textures/Beam01.png\"");
    camada(c1, sizeof c1, &b1, m1);
    camada(c2, sizeof c2, &b2, m2);
    snprintf(cam, sizeof cam, "%s,%s", c1, c2);
    efeito(json, sizeof json, cam);
    img = render(json);
    for (int x = CENTRO; x < CENA; x++) {
        Color p = px(img, x, CENTRO);
        if (p.r != 255 || p.g != 255 || p.b != 255) ruins++;
    }
    if (ruins) printf("  %d pixels fora de 255 na linha de centro\n", ruins);
    ck(ruins == 0, "N borda sem NaN nem Inf (linha de centro, r = 0..511, tudo 255)");
    r = casa(px(img, CENTRO, CENTRO), &branco, "N centro com a camada 2 = 255");
    UnloadImage(img);
    return ruins == 0 && r;
}

/* Carrega shaders/<nome>.fs, o fonte real do projeto. */
static int carrega_shader(const char *nome)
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

int main(void)
{
    int tabela = le_tabela();
    ck(tabela, "h3_tabela.txt: 26 linhas no formato nome modo r g b");
    ok &= tabela && confere_oraculo();
    if (!gpu_open("test_linear_color")) return ok ? SKIP_CODE : 1;
    ck(carrega_shader("godot_scroll") && carrega_shader("godot_dissolve"), "shaders godot_scroll e godot_dissolve carregam");
    ok &= test_tabela();
    ok &= test_dissolve();
    ok &= test_duas_camadas();
    ok &= test_usuario();
    ok &= test_borda();
    ck(!carga_falhou, "todas as cargas do teste foram aceitas");
    CloseWindow();
    return ok ? 0 : 1;
}
