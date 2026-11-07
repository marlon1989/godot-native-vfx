/* Lote F (M9): a degradação do alvo float aparece em vfx_last_error, não só no log. Sem float completo, a cadeia linear
 * cai para 8 bits e o glow fica desligado. O desktop tem float completo, então os ganchos vfx_*_test_force_incomplete
 * fingem alvo incompleto. Esperados escritos à mão: cena 0,5 linear -> 188 em 8 bits; 0,001 -> 0 em 8 bits e 3 em float.
 * Sem GPU, SKIP. */
#include <stdlib.h>
#include <string.h>
#include "harness.h"
#include "vfx_glow.h"
#include "vfx_screen.h"

#define AQ_W (WIDTH / 2)
#define AQ_H (HEIGHT / 2)
#define LIN "\"color_space\":\"linear\","
#define SEM_GLOW "{\"id\":\"d\",\"duration\":60,\"seed\":1,\"layers\":[]}"
#define COM_GLOW "{\"id\":\"d\",\"duration\":60,\"seed\":1,\"layers\":[],\"glow\":{\"enabled\":true,\"threshold\":0.5," \
                 "\"scale\":0.5,\"intensity\":1,\"levels\":[0,1,0,0,0,0,0]}}"
#define POST_LIN "{\"id\":\"d\",\"duration\":60,\"seed\":1," LIN "\"layers\":[{\"type\":\"screen\",\"amplitude\":0," \
                 "\"shader\":\"passa\"}]}"
#define POST_SRGB "{\"id\":\"d\",\"duration\":60,\"seed\":1,\"layers\":[{\"type\":\"screen\",\"amplitude\":0," \
                  "\"shader\":\"passa\"}]}"
#define COM_UNIFORME "{\"id\":\"d\",\"duration\":60,\"seed\":1," LIN "\"layers\":[{\"type\":\"screen\",\"amplitude\":0," \
                     "\"shader\":\"com_u\"}]}"
#define COM_FLASH "{\"id\":\"d\",\"duration\":60,\"seed\":1,\"layers\":[{\"type\":\"flash\",\"color\":\"#ffffff\"," \
                  "\"frames\":3}],\"glow\":{\"enabled\":true,\"threshold\":0.5,\"scale\":0.5,\"intensity\":1," \
                  "\"levels\":[0,1,0,0,0,0,0]}}"
#define PASSA "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\nuniform sampler2D texture0;\n" \
              "void main() { finalColor = texture(texture0, fragTexCoord) * fragColor; }\n"
#define U_K "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\nuniform sampler2D texture0;\nuniform float u_k;\n" \
            "void main() { finalColor = texture(texture0, fragTexCoord) * fragColor * u_k; }\n"
#define HDR_FS "#version 330\nin vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\n" \
               "uniform vec3 u_c;\nuniform float u_a;\nvoid main() { finalColor = vec4(u_c, u_a); }\n"

static int ok = 1;
static Shader hdr;

static void ck(int cond, const char *what)
{
    if (!cond) {
        ok = 0;
        printf("FAIL %s\n", what);
    }
}

static int contem(const char *s, const char *trecho) { return strstr(s, trecho) != NULL; }

static int perto(Color c, int want, int tol)
{
    return abs(c.r - want) <= tol && abs(c.g - want) <= tol && abs(c.b - want) <= tol;
}

static Color px(Image img, int x, int y) { return ((Color *)img.data)[y * img.width + x]; }

static int iguais(Image a, Image b)
{
    return a.width == b.width && a.height == b.height &&
           memcmp(a.data, b.data, (size_t)a.width * a.height * sizeof(Color)) == 0;
}

/* Liga ou desliga os ganchos: 1 = o alvo daquela feature é tratado como incompleto. */
static void incompleto(int tela, int glow)
{
    vfx_screen_test_force_incomplete(tela);
    vfx_glow_test_force_incomplete(glow);
}

/* Bloco de cor linear v no retângulo r, com o shader HDR (a cena é float). */
static void bloco(Rectangle r, float v)
{
    const float c[3] = {v, v, v}, a = 1.0f;
    SetShaderValue(hdr, GetShaderLocation(hdr, "u_c"), c, SHADER_UNIFORM_VEC3);
    SetShaderValue(hdr, GetShaderLocation(hdr, "u_a"), &a, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(hdr);
    DrawRectangleRec(r, WHITE);
    EndShaderMode();
}

static void cena_vazia(void) { }

/* Metade esquerda 0,5 linear, direita 0,001 linear. */
static void cena_dois(void)
{
    bloco((Rectangle){0, 0, WIDTH / 2, HEIGHT}, 0.5f);
    bloco((Rectangle){WIDTH / 2, 0, WIDTH / 2, HEIGHT}, 0.001f);
}

/* Um bloco 8x8 de cor 8,0 linear no centro (acima do limiar 0,5), para o glow espalhar. */
static void cena_bloco(void) { bloco((Rectangle){WIDTH / 2 - 4, HEIGHT / 2 - 4, 8, 8}, 8.0f); }

/* Cena float desenhada por `draw` com o efeito json, pós em w x h; a imagem sai na ordem da tela. Quem chama descarrega. */
static Image render(const char *json, void (*draw)(void), int w, int h)
{
    RenderTexture2D scene = LoadRenderTextureEx(w, h, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(w, h);
    Image img;
    if (vfx_load_json(json)) {
        printf("  carga: %s\n", vfx_last_error());
        ok = 0;
    }
    vfx_seek(0);
    BeginTextureMode(scene);
    ClearBackground(BLACK);
    draw();
    EndTextureMode();
    vfx_post_draw(scene, out);
    img = LoadImageFromTexture(out.texture);
    ImageFlipVertical(&img);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return img;
}

static void rende(const char *json, void (*draw)(void), int w, int h) { UnloadImage(render(json, draw, w, h)); }

/* Tamanho novo de alvo: a próxima renderização em WIDTH x HEIGHT recria os alvos (só recriam em mudança de tamanho). */
static void aquece(const char *json) { rende(json, cena_vazia, AQ_W, AQ_H); }

/* C1: cadeia linear com alvo incompleto avisa e desenha em 8 bits; sem o gancho, o mesmo efeito fica float. */
static void test_c1(void)
{
    Image a, b;
    incompleto(1, 0);
    aquece(SEM_GLOW);
    a = render(POST_LIN, cena_dois, WIDTH, HEIGHT);
    ck(contem(vfx_last_error(), "cadeia linear"), "C1: vfx_last_error diz cadeia linear");
    ck(perto(px(a, WIDTH / 4, 100), 188, 1), "C1: metade clara desenhada em 8 bits (188)");
    ck(px(a, 3 * WIDTH / 4, 100).r <= 1, "C1: metade escura em 8 bits (0, não o 3 do float)");
    UnloadImage(a);
    incompleto(0, 0);
    aquece(SEM_GLOW);
    b = render(POST_LIN, cena_dois, WIDTH, HEIGHT);
    ck(perto(px(b, 3 * WIDTH / 4, 100), 3, 1), "C1 controle: sem o gancho a escura vale 3 (float)");
    ck(!contem(vfx_last_error(), "cadeia linear"), "C1 controle: sem o gancho não há aviso");
    UnloadImage(b);
}

/* C2: glow com alvo incompleto avisa e fica desligado (imagem igual à da cena sem glow). */
static void test_c2(void)
{
    Image sem, com;
    incompleto(0, 1);
    aquece(COM_GLOW);
    sem = render(SEM_GLOW, cena_bloco, WIDTH, HEIGHT);
    com = render(COM_GLOW, cena_bloco, WIDTH, HEIGHT);
    ck(contem(vfx_last_error(), "glow"), "C2: vfx_last_error diz glow");
    ck(iguais(sem, com), "C2: glow desligado (igual à cena sem glow)");
    UnloadImage(com);
    incompleto(0, 0);
    aquece(COM_GLOW);
    com = render(COM_GLOW, cena_bloco, WIDTH, HEIGHT);
    ck(!iguais(sem, com), "C2 controle: sem o gancho o glow muda a imagem");
    ck(!contem(vfx_last_error(), "glow"), "C2 controle: sem o gancho não há aviso");
    UnloadImage(sem);
    UnloadImage(com);
}

/* C3: set_param e set_uniform ok não apagam o aviso de degradação. set_param é testado com glow (linear não aceita flash). */
static void test_c3(void)
{
    float u = 1.0f, grande = 1e7f;
    incompleto(0, 1);
    aquece(COM_GLOW);
    rende(COM_FLASH, cena_bloco, WIDTH, HEIGHT);
    ck(contem(vfx_last_error(), "glow"), "C3: aviso do glow antes do set_param");
    vfx_set_param(0, "intensity", 99);
    ck(strncmp(vfx_last_error(), "set_param(", 10) == 0, "C3: set_param recusado (fora de faixa) vence o aviso");
    vfx_set_param(0, "intensity", 2);
    ck(!contem(vfx_last_error(), "set_param"), "C3: set_param ok");
    ck(contem(vfx_last_error(), "glow"), "C3: set_param ok mantém o aviso");
    incompleto(1, 0);
    aquece(SEM_GLOW);
    rende(COM_UNIFORME, cena_dois, WIDTH, HEIGHT);
    ck(contem(vfx_last_error(), "cadeia linear"), "C3: aviso da cadeia antes do set_uniform");
    vfx_set_uniform(0, "u_k", &grande, 1);
    ck(strncmp(vfx_last_error(), "set_uniform(", 12) == 0, "C3: set_uniform recusado (fora de faixa) vence o aviso");
    vfx_set_uniform(0, "u_k", &u, 1);
    ck(!contem(vfx_last_error(), "set_uniform"), "C3: set_uniform ok");
    ck(contem(vfx_last_error(), "cadeia linear"), "C3: set_uniform ok mantém o aviso");
}

/* C4a: o aviso da cadeia some quando o linear deixa de ser pedido ou o alvo volta a ser completo. */
static void test_c4_linear(void)
{
    incompleto(1, 0);
    aquece(SEM_GLOW);
    rende(POST_LIN, cena_dois, WIDTH, HEIGHT);
    ck(contem(vfx_last_error(), "cadeia linear"), "C4a precondição: aviso com linear incompleto");
    rende(POST_SRGB, cena_dois, WIDTH, HEIGHT);
    ck(vfx_last_error()[0] == '\0', "C4a: linear deixou de ser pedido, aviso some");
    incompleto(1, 0);
    aquece(SEM_GLOW);
    rende(POST_LIN, cena_dois, WIDTH, HEIGHT);
    incompleto(0, 0);
    aquece(SEM_GLOW);
    rende(POST_LIN, cena_dois, WIDTH, HEIGHT);
    ck(vfx_last_error()[0] == '\0', "C4a: alvo voltou a ser completo, aviso some");
}

/* C4b: o aviso do glow some quando o glow deixa de ser pedido ou o alvo volta a ser completo. */
static void test_c4_glow(void)
{
    incompleto(0, 1);
    aquece(COM_GLOW);
    rende(COM_GLOW, cena_bloco, WIDTH, HEIGHT);
    ck(contem(vfx_last_error(), "glow"), "C4b precondição: aviso com glow incompleto");
    rende(SEM_GLOW, cena_bloco, WIDTH, HEIGHT);
    ck(vfx_last_error()[0] == '\0', "C4b: glow deixou de ser pedido, aviso some");
    incompleto(0, 1);
    aquece(COM_GLOW);
    rende(COM_GLOW, cena_bloco, WIDTH, HEIGHT);
    incompleto(0, 0);
    aquece(COM_GLOW);
    rende(COM_GLOW, cena_bloco, WIDTH, HEIGHT);
    ck(vfx_last_error()[0] == '\0', "C4b: alvo do glow voltou a ser completo, aviso some");
}

/* C5: efeitos saudáveis (linear e glow, sem gancho) não têm aviso e a escura segue em float (3). */
static void test_c5(void)
{
    Image a;
    incompleto(0, 0);
    aquece(SEM_GLOW);
    a = render(POST_LIN, cena_dois, WIDTH, HEIGHT);
    ck(vfx_last_error()[0] == '\0', "C5: linear saudável sem aviso");
    ck(perto(px(a, 3 * WIDTH / 4, 100), 3, 1), "C5: alvo float, escura vale 3");
    UnloadImage(a);
    aquece(COM_GLOW);
    rende(COM_GLOW, cena_bloco, WIDTH, HEIGHT);
    ck(vfx_last_error()[0] == '\0', "C5: glow saudável sem aviso");
}

int main(void)
{
    if (!gpu_open("test_degradacao")) return SKIP_CODE;
    hdr = LoadShaderFromMemory(NULL, HDR_FS);
    ck(vfx_load_shader("passa", PASSA) == 0, "shader passa carrega");
    ck(vfx_load_shader("com_u", U_K) == 0, "shader com_u carrega");
    test_c1();
    test_c2();
    test_c3();
    test_c4_linear();
    test_c4_glow();
    test_c5();
    CloseWindow();
    return ok ? 0 : 1;
}
