/* Fase 6F: glow (bloom aditivo). Parser da raiz "glow" (sem GPU) e passe de pós-processamento (GPU, SKIP sem contexto).
 * O esperado é escrito à mão ou vem da mesma cena sem glow; nenhuma fórmula do glow é copiada para cá. */
#include <math.h>
#include <string.h>
#include "harness.h"

#define SEM_GLOW "{\"id\":\"g\",\"duration\":60,\"seed\":1,\"layers\":[]}"
#define COM_GLOW(g) "{\"id\":\"g\",\"duration\":60,\"seed\":1,\"layers\":[],\"glow\":" g "}"
/* Parâmetros fortes (contrato 6H-H2, 6.3): o nível de índice 1 (peso 1) com limiar 0,5 e largura 0,5. */
#define LIGADO "{\"enabled\":true}"
#define FORTE2 "{\"enabled\":true,\"threshold\":0.5,\"scale\":0.5,\"intensity\":1,\"levels\":[0,1,0,0,0,0,0]}"
/* Campo uniforme 0,25 com os parâmetros de U (contrato 4): a energia de um bloco 8x8 fica abaixo de 1/255 nos níveis
 * longos, então a medida é o próprio valor do pixel. Pesos 4.7.2 explícitos (o padrão do parser é só o do demo). */
#define LV47 "[0,0.8,0.4,0.1,0,0.13,0.25]"
#define U_ESC(i, lv) "{\"enabled\":true,\"threshold\":0.1,\"scale\":0.3,\"intensity\":" i ",\"levels\":" lv "}"
#define BX 316 /* bloco 8x8 no centro da cena */
#define BY 176
#define BN 8
#define SX 312 /* bloco 16x16 do shader de camada (tira) */
#define SY 172

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

/* ---- parser (sem GPU) ---- */

static int parse_glow(const char *glow, VfxEffect *e, char *err)
{
    char json[400];
    snprintf(json, sizeof json, "{\"id\":\"g\",\"duration\":60,\"seed\":1,\"layers\":[],\"glow\":%s}", glow);
    return vfx_parse(json, e, err, VFX_ERR_LEN);
}

/* Sem a chave: desligado. Parcial: só o campo presente muda. Completo com valores fora do padrão. */
static int test_parse_valores(void)
{
    static VfxEffect e;
    char err[VFX_ERR_LEN];
    int ok = ck(vfx_parse(SEM_GLOW, &e, err, sizeof err) == 0 && !e.has_glow, "sem a chave glow: desligado");
    ok &= ck(parse_glow("{\"intensity\":0.37}", &e, err) == 0 && !e.has_glow, "glow sem enabled: desligado (padrão false)");
    ok &= ck(e.glow.intensity == (float)0.37 && e.glow.threshold == 0.5f && e.glow.scale == 1.5f &&
                 e.glow.levels[5] == 0.13f && e.glow.levels[6] == 0.25f && e.glow.levels[0] == 0 && e.glow.blend == 0,
             "parcial: só intensity muda, o resto é o padrão 0.5/1.5/níveis 6 e 7 (0,13 e 0,25)/aditivo");
    ok &= ck(parse_glow("{\"enabled\":true,\"threshold\":0.62,\"scale\":2.25,\"intensity\":0.37,\"levels\":[0.3,0.4],\"blend\":0}",
                        &e, err) == 0, "glow completo carrega");
    ok &= ck(e.has_glow && e.glow.threshold == (float)0.62 && e.glow.scale == 2.25f && e.glow.intensity == (float)0.37 &&
                 e.glow.levels[5] == (float)0.3 && e.glow.levels[6] == (float)0.4 && e.glow.blend == 0,
             "completo: cada campo guarda o seu valor (2 números = níveis 6 e 7)");
    ok &= ck(parse_glow("{\"enabled\":true,\"levels\":[0,0.8,0.4,0.1,0,0.13,0.25]}", &e, err) == 0 &&
                 e.glow.levels[1] == 0.8f && e.glow.levels[2] == 0.4f && e.glow.levels[3] == 0.1f && e.glow.levels[6] == 0.25f,
             "7 números: cada nível no seu índice");
    ok &= ck(parse_glow("{\"enabled\":false,\"scale\":3}", &e, err) == 0 && !e.has_glow && e.glow.scale == 3.0f,
             "enabled:false desliga e guarda os parâmetros");
    return ok & ck(parse_glow("null", &e, err) == 0 && !e.has_glow, "glow null: desligado");
}

/* Recusa citando o campo (e não por JSON inválido): 1e999 vira infinito no strtod do cJSON. */
static int rejeita(const char *glow, const char *campo)
{
    static VfxEffect e;
    char err[VFX_ERR_LEN] = "";
    int rc = parse_glow(glow, &e, err);
    if (rc == 0 || !strstr(err, campo)) printf("  recusa esperada de %s: rc=%d err=\"%s\"\n", glow, rc, err);
    return rc != 0 && strstr(err, campo) != NULL;
}

static int test_parse_recusas(void)
{
    int ok = ck(rejeita("{\"threshold\":1e999}", "glow.threshold"), "+infinito em threshold");
    ok &= ck(rejeita("{\"scale\":-1e999}", "glow.scale"), "-infinito em scale");
    ok &= ck(rejeita("{\"intensity\":1e999}", "glow.intensity"), "+infinito em intensity");
    ok &= ck(rejeita("{\"levels\":[1e999,1]}", "glow.levels"), "infinito em levels");
    ok &= ck(rejeita("{\"threshold\":-0.1}", "glow.threshold"), "threshold negativo");
    ok &= ck(rejeita("{\"scale\":\"2\"}", "glow.scale"), "scale em texto");
    ok &= ck(rejeita("{\"levels\":[0.1]}", "glow.levels"), "levels com um número só");
    ok &= ck(rejeita("{\"blend\":1}", "glow.blend"), "blend diferente de 0");
    ok &= ck(rejeita("{\"enabled\":\"sim\"}", "glow.enabled"), "enabled que não é booleano");
    return ok & ck(rejeita("[]", "glow"), "glow que não é objeto");
}

/* ---- passe de glow (GPU) ---- */

typedef struct { int x, y, w, h; } Box;

static const char *HDR_FS = "#version 330\nin vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\n"
                            "uniform vec3 u_c;\nuniform float u_a;\nvoid main() { finalColor = vec4(u_c, u_a); }\n";
/* G = NaN (0x7fc00000), o resto 0.3: um pixel inválido na cena half float. */
static const char *NAN_FS = "#version 330\nin vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\n"
                            "void main() { finalColor = vec4(0.3, uintBitsToFloat(0x7fc00000u), 0.3, 1.0); }\n";
static const char *INVERTE = "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\nuniform sampler2D texture0;\n"
                             "void main() { vec4 c = texture(texture0, fragTexCoord); finalColor = vec4(1.0 - c.rgb, c.a); }\n";
/* Camada shader: quadrado 16x16 no centro com u_v HDR (cinza), resto preto opaco. */
static const char *BLOCO = "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\nuniform sampler2D texture0;\n"
                           "uniform float u_v; // @range 0 10\n"
                           "void main() { vec2 d = abs(fragTexCoord - vec2(0.5)); "
                           "finalColor = (d.x < 0.0125 && d.y < 0.0222) ? vec4(u_v, u_v, u_v, 1.0) : vec4(0.0, 0.0, 0.0, 1.0); }\n";

static Shader hdr, nan_sh, zero_g;
static float g_c[3] = {1, 1, 1}; /* cor do bloco de scene_block */
static Texture2D sprite;

static void fill_hdr(Box b, const float c[3], float a)
{
    SetShaderValue(hdr, GetShaderLocation(hdr, "u_c"), c, SHADER_UNIFORM_VEC3);
    SetShaderValue(hdr, GetShaderLocation(hdr, "u_a"), &a, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(hdr);
    DrawRectangle(b.x, b.y, b.w, b.h, WHITE);
    EndShaderMode();
}

static void scene_block(void) { fill_hdr((Box){BX, BY, BN, BN}, g_c, 1.0f); }

static void scene_nan(void)
{
    DrawRectangle(0, 0, WIDTH, HEIGHT, (Color){77, 77, 77, 255});
    BeginShaderMode(nan_sh);
    DrawRectangle(320, 180, 1, 1, WHITE);
    EndShaderMode();
}

/* Laranja translúcido, bloco saturado (4.0, alfa 1) e bloco HDR com alfa 0.5, sobre fundo transparente. */
static void scene_alpha(void)
{
    const float v[3] = {4, 4, 4};
    DrawRectangle(100, 100, 100, 100, (Color){255, 128, 0, 128});
    fill_hdr((Box){300, 100, 100, 100}, v, 1.0f);
    fill_hdr((Box){450, 100, 100, 100}, v, 0.5f);
}

static void scene_known(void)
{
    DrawRectangle(50, 50, 100, 100, (Color){10, 200, 30, 255});
    DrawRectangle(200, 50, 100, 100, (Color){255, 128, 64, 255});
    DrawRectangle(350, 50, 100, 100, (Color){1, 2, 3, 255});
}

/* Cena half float desenhada por draw, pós-processamento com o efeito json (NULL = mantém o carregado); out em 8 bits. */
static Image render(const char *json, void (*draw)(void), Color clear)
{
    RenderTexture2D scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(WIDTH, HEIGHT);
    Image img;
    if (json) vfx_load_json(json);
    BeginTextureMode(scene);
    ClearBackground(clear);
    draw();
    EndTextureMode();
    vfx_post_draw(scene, out);
    img = LoadImageFromTexture(out.texture);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return img;
}

/* Pixel (x, y) de cima para baixo: a imagem de uma render texture vem de cabeça para baixo. */
static Color px(Image img, int x, int y) { return ((Color *)img.data)[(HEIGHT - 1 - y) * WIDTH + x]; }

static int mesmo_pixel(Color a, Color b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; }

/* Soma do RGB (0..1) fora do bloco: a energia que o glow espalhou ao redor. */
static double halo(Image img)
{
    double e = 0;
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++) {
            Color c = px(img, x, y);
            if (x >= BX && x < BX + BN && y >= BY && y < BY + BN) continue;
            e += (c.r + c.g + c.b) / 255.0;
        }
    return e;
}

static double energy(const char *json, float r, float g, float b)
{
    Image img;
    double e;
    g_c[0] = r;
    g_c[1] = g;
    g_c[2] = b;
    img = render(json, scene_block, BLACK);
    e = halo(img);
    UnloadImage(img);
    return e;
}

/* E(1) = 0 (pico borrado 0,468 abaixo do limiar 0,5); E(2) e E(4) = somas de SUM em tests/fixtures/6h2/glow_ref.txt, ±5%. */
static int test_monotonia(void)
{
    double e1 = energy(COM_GLOW(FORTE2), 1, 1, 1), e2 = energy(COM_GLOW(FORTE2), 2, 2, 2), e4 = energy(COM_GLOW(FORTE2), 4, 4, 4);
    int ok = ck(e1 == 0.0, "E(1) == 0: o pico borrado fica abaixo do limiar");
    if (!(fabs(e2 - 53.22) <= 0.05 * 53.22 && fabs(e4 - 308.71) <= 0.05 * 308.71))
        printf("  E(2)=%f (esperado 53,22) E(4)=%f (esperado 308,71)\n", e2, e4);
    ok &= ck(fabs(e2 - 53.22) <= 0.05 * 53.22, "E(2) = 53,22 ±5% (glow_ref SUM B8c2)");
    ok &= ck(fabs(e4 - 308.71) <= 0.05 * 308.71, "E(4) = 308,71 ±5% (glow_ref SUM B8c4)");
    return ok & ck(e2 < e4, "E(2) < E(4) com a cena half float");
}

/* Cena cheia com g_c (campo uniforme). */
static void scene_cheio(void) { fill_hdr((Box){0, 0, WIDTH, HEIGHT}, g_c, 1.0f); }

/* Limiar sobre o campo uniforme (o limiar é aplicado ao pixel já borrado): abaixo dele, glow exatamente zero;
 * lum = max(r,g,b): o campo (0,25; 0; 0) recebe o glow do canal R sem a luma, e G e B continuam 0. */
static int imagem_igual(Image a, Image b);

#define T_PARAMS "{\"enabled\":true,\"threshold\":0.1,\"scale\":0.3,\"intensity\":0.5,\"levels\":[0,1,0,0,0,0,0]}"
static int test_limiar(void)
{
    Image sem, com, rgb;
    int ok;
    g_c[0] = g_c[1] = g_c[2] = 0.0625f;
    sem = render(SEM_GLOW, scene_cheio, BLACK);
    com = render(COM_GLOW(T_PARAMS), scene_cheio, BLACK);
    ok = ck(imagem_igual(sem, com), "campo 0,0625 abaixo do limiar 0,1: glow exatamente zero");
    UnloadImage(sem);
    UnloadImage(com);
    g_c[0] = 0.25f;
    g_c[1] = g_c[2] = 0.0f;
    rgb = render(COM_GLOW(U_ESC("1", LV47)), scene_cheio, BLACK);
    ok &= ck(fabs(px(rgb, 320, 180).r - 117.2) <= 2.5 && px(rgb, 320, 180).g == 0 && px(rgb, 320, 180).b == 0,
             "campo (0,25;0;0): R = 117 (luma não serve: fb sai de max), G e B = 0");
    UnloadImage(rgb);
    return ok;
}

/* intensity 0 é a cena; 0,2 e 0,4 dão 0,29191 e 0,33381 (linear) = 74,4 e 85,1 em 8 bits (contas à mão de U). */
static int test_intensidade(void)
{
    Image cena, zero, a, b;
    int ok;
    g_c[0] = g_c[1] = g_c[2] = 0.25f;
    cena = render(SEM_GLOW, scene_cheio, BLACK);
    zero = render(COM_GLOW(U_ESC("0", LV47)), scene_cheio, BLACK);
    a = render(COM_GLOW(U_ESC("0.2", LV47)), scene_cheio, BLACK);
    b = render(COM_GLOW(U_ESC("0.4", LV47)), scene_cheio, BLACK);
    ok = ck(imagem_igual(cena, zero), "intensity 0: saída idêntica à sem glow");
    ok &= ck(fabs(px(a, 320, 180).r - 74.4) <= 2.5, "intensity 0,2: 0,29191 linear (74,4 em 8 bits)");
    ok &= ck(fabs(px(b, 320, 180).r - 85.1) <= 2.5, "intensity 0,4: 0,33381 linear (85,1 em 8 bits)");
    UnloadImage(cena);
    UnloadImage(zero);
    UnloadImage(a);
    UnloadImage(b);
    return ok;
}

/* C-04: os pesos dos níveis 6 e 7 (dois números) e os sete números com os mesmos pesos dão a mesma imagem; campo 0,25:
 * 0,25 + (0,2·0,9996^5 + 0,3·0,9996^6)·0,12484 = 0,31228 (79,6 em 8 bits); peso zero é a cena; [0.4,0.6] dobra o glow. */
static int test_levels(void)
{
    Image zero, dois, sete, dobro, cena;
    int ok;
    double esp = 0.25 + (0.2 * pow(0.9996, 5) + 0.3 * pow(0.9996, 6)) * 0.12484;
    g_c[0] = g_c[1] = g_c[2] = 0.25f;
    cena = render(SEM_GLOW, scene_cheio, BLACK);
    zero = render(COM_GLOW(U_ESC("1", "[0,0,0,0,0,0,0]")), scene_cheio, BLACK);
    dois = render(COM_GLOW(U_ESC("1", "[0.2,0.3]")), scene_cheio, BLACK);
    sete = render(COM_GLOW(U_ESC("1", "[0,0,0,0,0,0.2,0.3]")), scene_cheio, BLACK);
    dobro = render(COM_GLOW(U_ESC("1", "[0.4,0.6]")), scene_cheio, BLACK);
    ok = ck(imagem_igual(cena, zero), "pesos todos zero: a cena");
    ok &= ck(imagem_igual(dois, sete), "[a,b] e [0,0,0,0,0,a,b] dão a mesma imagem");
    ok &= ck(fabs(px(dois, 320, 180).r - 255 * esp) <= 2.5, "pesos [0,2;0,3]: 0,31228 linear em 8 bits");
    ok &= ck(fabs(px(dobro, 320, 180).r - 255 * (0.25 + 2 * (esp - 0.25))) <= 2.5, "pesos dobrados: o glow dobra");
    UnloadImage(cena);
    UnloadImage(zero);
    UnloadImage(dois);
    UnloadImage(sete);
    UnloadImage(dobro);
    return ok;
}

static int alfa_igual(Image a, Image b)
{
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            if (px(a, x, y).a != px(b, x, y).a) return 0;
    return 1;
}

static int imagem_igual(Image a, Image b)
{
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            if (!mesmo_pixel(px(a, x, y), px(b, x, y))) return 0;
    return 1;
}

/* O glow soma só RGB: o alfa de saída é o da cena (aqui: 64 = 0.25 do bloco com alfa 0.5 em BLEND_ALPHA, 255 no saturado). */
static int test_alfa(void)
{
    Image sem = render(SEM_GLOW, scene_alpha, BLANK), com = render(COM_GLOW(LIGADO), scene_alpha, BLANK);
    Image zero = render(COM_GLOW("{\"enabled\":true,\"intensity\":0}"), scene_alpha, BLANK);
    int ok = ck(alfa_igual(sem, com), "alfa com glow == alfa sem glow (bloco saturado e bloco com alfa 0.5)");
    ok &= ck(alfa_igual(sem, zero) && imagem_igual(sem, zero), "intensity 0: saída idêntica à sem glow, nos 4 canais");
    ok &= ck(px(com, 500, 150).a == 64 && px(com, 350, 150).a == 255, "alfa literal: 64 no bloco 0.5 e 255 no saturado");
    ok &= ck(!imagem_igual(sem, com), "o glow mexeu no RGB (o teste de alfa não é vácuo)");
    UnloadImage(sem);
    UnloadImage(com);
    UnloadImage(zero);
    return ok;
}

/* Sem glow a saída é a cena: blocos opacos com cores conhecidas voltam byte a byte. */
static int test_sem_glow(void)
{
    Image a = render(SEM_GLOW, scene_known, BLANK);
    int ok = same_rgb(px(a, 100, 100), (Color){10, 200, 30, 255}, "bloco 1");
    ok &= same_rgb(px(a, 250, 100), (Color){255, 128, 64, 255}, "bloco 2");
    ok &= same_rgb(px(a, 400, 100), (Color){1, 2, 3, 255}, "bloco 3");
    ok &= ck(px(a, 100, 100).a == 255 && mesmo_pixel(px(a, 10, 10), (Color){0, 0, 0, 0}), "alfa 255 nos blocos e fundo transparente");
    UnloadImage(a);
    return ok;
}

/* Todos os pixels iguais entre a e b, exceto (ex, ey). */
static int imagem_igual_exceto(Image a, Image b, int ex, int ey)
{
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            if (!(x == ex && y == ey) && !mesmo_pixel(px(a, x, y), px(b, x, y))) return 0;
    return 1;
}

/* No pixel do NaN, r, b e alfa devem bater com a cena sem glow; o G não é afirmado: NaN convertido para 8 bits é
 * indefinido na GPU. */
static int mesmo_pixel_nan(Color a, Color b) { return a.r == b.r && a.b == b.b && a.a == b.a; }

/* NaN em um pixel da cena contribui 0 para toda a imagem: só o próprio pixel do NaN pode diferir da cena sem glow. */
static int test_nan(void)
{
    Image com = render(COM_GLOW(LIGADO), scene_nan, BLACK), sem = render(SEM_GLOW, scene_nan, BLACK);
    int ok = ck(imagem_igual_exceto(com, sem, 320, 180), "NaN na cena não muda nenhum outro pixel do glow");
    ok &= ck(mesmo_pixel_nan(px(com, 320, 180), px(sem, 320, 180)), "pixel do NaN: r, b e alfa iguais à cena sem glow");
    UnloadImage(com);
    UnloadImage(sem);
    return ok;
}

/* Cena do halo: o bloco 8x8 (cor 4) e um NaN a 3 px da borda dele. O kernel do glow amostra ±2 px, então o NaN fica
 * dentro do alcance: os pixels que o bloco ilumina (x = 314, 315) são vizinhos do NaN. */
#define NAN_HALO_X 313
static void scene_block_e_nan(void)
{
    scene_block();
    BeginShaderMode(nan_sh);
    DrawRectangle(NAN_HALO_X, 180, 1, 1, WHITE);
    EndShaderMode();
}

/* Mesmo pixel sem o NaN: R e B iguais (0,3), G = 0. O R e o B são valores legítimos da cena, então a referência os mantém:
 * o experimento isola só o que o NaN faz no canal G (contribui 0). */
#define ZERO_G_FS "#version 330\nin vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\n" \
                  "void main() { finalColor = vec4(0.3, 0.0, 0.3, 1.0); }\n"
static void scene_block_e_zero(void)
{
    scene_block();
    BeginShaderMode(zero_g);
    DrawRectangle(NAN_HALO_X, 180, 1, 1, WHITE);
    EndShaderMode();
}

/* Com halo presente, o NaN contribui 0: a cena com o NaN e a referência dão a mesma imagem, salvo o pixel do NaN.
 * Não vácuo: sem o NaN, o halo chega ao pixel (314,180), vizinho direto do NaN. */
static int test_nan_com_halo(void)
{
    Image a, b;
    Color v;
    int ok;
    g_c[0] = g_c[1] = g_c[2] = 4;
    a = render(COM_GLOW(FORTE2), scene_block_e_nan, BLACK);
    b = render(COM_GLOW(FORTE2), scene_block_e_zero, BLACK);
    v = px(b, NAN_HALO_X + 1, 180);
    ok = ck(halo(b) > 0 && v.r + v.g + v.b > 0, "sem NaN: o halo chega ao pixel (314,180), vizinho do NaN");
    ok &= ck(imagem_igual_exceto(a, b, NAN_HALO_X, 180), "NaN dentro do halo não muda nenhum pixel, salvo o dele");
    UnloadImage(a);
    UnloadImage(b);
    return ok;
}

/* Determinismo: o mesmo quadro duas vezes dá os mesmos bytes. */
static int test_determinismo(void)
{
    Image a, b;
    int igual;
    g_c[0] = g_c[1] = g_c[2] = 4;
    a = render(COM_GLOW(LIGADO), scene_block, BLACK);
    b = render(COM_GLOW(LIGADO), scene_block, BLACK);
    igual = memcmp(a.data, b.data, (size_t)WIDTH * HEIGHT * 4) == 0;
    UnloadImage(a);
    UnloadImage(b);
    return ck(igual, "duas renderizações do mesmo quadro: bytes idênticos");
}

#define COM_GLOW_E_INVERTE \
    "{\"id\":\"g\",\"duration\":60,\"seed\":1,\"layers\":[{\"type\":\"screen\",\"amplitude\":0,\"shader\":\"inverte\"}],\"glow\":" FORTE2 "}"

/* Ordem: cena, glow, shaders de tela. Com a inversão depois do glow, o halo vira 255 - halo. */
static int test_ordem(void)
{
    Image solo, inv;
    Color g, i;
    g_c[0] = g_c[1] = g_c[2] = 4;
    solo = render(COM_GLOW(FORTE2), scene_block, BLACK);
    inv = render(COM_GLOW_E_INVERTE, scene_block, BLACK);
    g = px(solo, BX + BN, BY + 3);
    i = px(inv, BX + BN, BY + 3);
    UnloadImage(solo);
    UnloadImage(inv);
    if (!(g.r > 0 && i.r == 255 - g.r)) printf("  halo=%d invertido=%d\n", g.r, i.r);
    return ck(g.r > 0 && i.r == 255 - g.r && i.g == 255 - g.g && i.b == 255 - g.b, "o shader de tela inverte o que o glow já somou");
}

/* Uma carga recusada (infinito em intensity) mantém o efeito anterior: a energia não muda. */
static int test_carga_recusada(void)
{
    double antes = energy(COM_GLOW("{\"enabled\":true,\"threshold\":0.5,\"scale\":0.5,\"intensity\":0.3,\"levels\":[0,1,0,0,0,0,0]}"), 4, 4, 4), depois;
    int rc = vfx_load_json(COM_GLOW("{\"intensity\":1e999}"));
    Image img;
    g_c[0] = g_c[1] = g_c[2] = 4;
    img = render(NULL, scene_block, BLACK);
    depois = halo(img);
    UnloadImage(img);
    return ck(rc != 0 && depois == antes && antes > 0, "carga recusada mantém o glow anterior");
}

/* ---- tira (mesmo caminho da página) ---- */

static double strip_halo(float v)
{
    char json[300];
    int n;
    double e = 0;
    RenderTexture2D rt = LoadRenderTexture(WIDTH, HEIGHT);
    snprintf(json, sizeof json, "{\"id\":\"s\",\"duration\":60,\"seed\":1,\"glow\":" FORTE2 ",\"layers\":[{\"type\":\"shader\","
             "\"shader\":\"bloco\",\"uniforms\":{\"u_v\":%g}}]}", v);
    vfx_load_json(json);
    BeginTextureMode(rt);
    vfx_draw(sprite, WIDTH, HEIGHT); /* informa o tamanho do alvo à tira */
    EndTextureMode();
    UnloadRenderTexture(rt);
    n = vfx_capture_strip(60, 0);
    Image png = n > 0 ? LoadImageFromMemory(".png", vfx_strip_png(), n) : (Image){0};
    for (int y = 0; png.data && y < png.height; y++)
        for (int x = 0; x < png.width; x++) {
            Color c = GetImageColor(png, x, y);
            if (!(x >= SX && x < SX + 16 && y >= SY && y < SY + 16)) e += (c.r + c.g + c.b) / 255.0;
        }
    if (png.data) UnloadImage(png);
    return n > 0 ? e : -1.0;
}

/* A tira passa pelo mesmo glow, com a cena half float (rts[0]); e continua aceitando 48 quadros de 640x360. */
static int test_tira(void)
{
    static const char *E48 = "{\"id\":\"s\",\"duration\":48,\"seed\":1,\"layers\":[{\"type\":\"particles\",\"burst\":5,"
                             "\"life\":{\"min\":20,\"max\":40},\"speed\":{\"min\":40,\"max\":120}}]}";
    double e1 = strip_halo(1), e2 = strip_halo(2), e4 = strip_halo(4);
    int ok = ck(e1 > 0 && e1 < e2 && e2 < e4, "tira: E(1) < E(2) < E(4)");
    ok &= ck(fabs(e1 - 115.06) <= 0.05 * 115.06 && fabs(e2 - 598.92) <= 0.05 * 598.92 && fabs(e4 - 1444.52) <= 0.05 * 1444.52,
             "tira: somas fora do bloco 16x16 = 115,06 / 598,92 / 1444,52 (contrato §4, ±5%)");
    RenderTexture2D rt = LoadRenderTexture(WIDTH, HEIGHT);
    vfx_load_json(E48);
    BeginTextureMode(rt);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    UnloadRenderTexture(rt);
    return ok & ck(vfx_capture_strip(1, 0) > 0, "tira de 48 quadros 640x360 (44 MB de pixels) continua aceita");
}

int main(void)
{
    int ok = test_parse_valores() & test_parse_recusas();
    if (!ok) return 1;
    if (!gpu_open("test_glow")) return SKIP_CODE;
    sprite = LoadTexture("sprites/teste.png");
    hdr = LoadShaderFromMemory(NULL, HDR_FS);
    nan_sh = LoadShaderFromMemory(NULL, NAN_FS);
    zero_g = LoadShaderFromMemory(NULL, ZERO_G_FS);
    ok = ck(vfx_load_shader("inverte", INVERTE) == 0 && vfx_load_shader("bloco", BLOCO) == 0, "carregar shaders de apoio");
    ok &= test_monotonia() & test_limiar() & test_intensidade() & test_levels();
    ok &= test_alfa() & test_sem_glow() & test_nan() & test_nan_com_halo() & test_determinismo();
    ok &= test_ordem() & test_carga_recusada() & test_tira();
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
