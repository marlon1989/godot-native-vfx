/* Fase 3: shaders na GPU. Compilação, erro que mantém o anterior, uniforms do JSON e de
 * vfx_set_uniform, uniform inexistente, u_time e u_frame vindos do frame do runtime. */
#include <string.h>
#include "harness.h"
#include "vfx_shader.h"

#define HEAD "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\n"

static const char *SOLID = HEAD "uniform vec3 u_c;\nvoid main() { finalColor = vec4(u_c, 1.0); }\n";
/* falta o ';' da linha 5 do arquivo */
static const char *BROKEN = HEAD "uniform vec3 u_c;\nvoid main() { finalColor = vec4(u_c, 1.0) }\n";
static const char *CLOCK = HEAD "uniform float u_time;\nuniform float u_frame;\n"
                           "void main() { finalColor = vec4(u_time, u_frame / 255.0, 0.0, 1.0); }\n";

static Texture2D sprite;

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

/* Efeito de 48 frames com uma camada shader; `uniforms` é o objeto JSON dos uniforms. */
static int load_effect(const char *shader, const char *uniforms)
{
    char json[400];
    snprintf(json, sizeof json, "{\"id\":\"s\",\"duration\":48,\"seed\":1,\"layers\":["
             "{\"type\":\"shader\",\"shader\":\"%s\",\"uniforms\":%s}]}", shader, uniforms);
    return ck(vfx_load_json(json) == 0, "efeito não carregou");
}

static int test_repo_shaders(void)
{
    FilePathList files = LoadDirectoryFilesEx("shaders", ".fs", false);
    int ok = ck(files.count >= 1, "nenhum shaders/*.fs no repositório");
    for (unsigned i = 0; i < files.count && ok; i++) {
        char *text = LoadFileText(files.paths[i]);
        const char *name = GetFileNameWithoutExt(files.paths[i]);
        ok = ck(text && vfx_load_shader(name, text) == 0, "vfx_load_shader") && load_effect(name, "{}");
        center_pixel(sprite);
        ok = ok && ck(vfx_last_error()[0] == '\0', files.paths[i]);
        if (!ok) printf("  erro: \"%s\"\n", vfx_last_error());
        UnloadFileText(text);
    }
    UnloadDirectoryFiles(files);
    return ok;
}

static int test_uniforms(void)
{
    const float v[3] = {1.0f, 0.0f, 0.8f};
    int ok = ck(vfx_load_shader("solido", SOLID) == 0, "carregar solido");
    ok = ok && load_effect("solido", "{\"u_c\":[0.2,0.4,0.6]}");
    ok = ok && same_rgb(center_pixel(sprite), (Color){51, 102, 153, 255}, "uniform do JSON");
    vfx_set_uniform(0, "u_c", v, 5);
    ok = ok && ck(vfx_last_error()[0] != '\0', "n = 5 deveria ser recusado");
    vfx_set_uniform(0, "1x", v, 3);
    ok = ok && ck(vfx_last_error()[0] != '\0', "nome inválido deveria ser recusado");
    vfx_set_uniform(0, "u_c", v, 0);
    ok = ok && ck(vfx_last_error()[0] != '\0', "n = 0 deveria ser recusado");
    ok = ok && ck(vfx_load_shader("a-b", SOLID) != 0 && vfx_load_shader("a/b", SOLID) != 0, "nome de shader inválido");
    ok = ok && same_rgb(center_pixel(sprite), (Color){51, 102, 153, 255}, "set_uniform recusado não muda o valor");
    vfx_set_uniform(0, "u_c", v, 3);
    ok = ok && ck(vfx_last_error()[0] == '\0', "set_uniform válido limpa o erro");
    ok = ok && same_rgb(center_pixel(sprite), (Color){255, 0, 204, 255}, "uniform de vfx_set_uniform");
    vfx_set_uniform(0, "u_nope", v, 1);
    ok = ok && ck(vfx_last_error()[0] != '\0', "uniform que o shader não tem deveria ser recusado");
    return ok && same_rgb(center_pixel(sprite), (Color){255, 0, 204, 255}, "uniform recusado não entra na camada");
}

static int test_broken_keeps_previous(void)
{
    int ok = ck(vfx_load_shader("solido", SOLID) == 0, "carregar solido");
    ok = ok && load_effect("solido", "{\"u_c\":[0.2,0.4,0.6]}");
    center_pixel(sprite);
    ok = ok && ck(vfx_load_shader("solido", BROKEN) == 0, "fonte quebrado ainda é guardado");
    ok = ok && same_rgb(center_pixel(sprite), (Color){51, 102, 153, 255}, "shader anterior continua");
    /* O cabeçalho ocupa 1 linha no desktop: o driver cita a linha 6 do GLSL montado. */
    const char *e = vfx_last_error(); /* "0:6:" (Mesa/ANGLE) ou "0(6)" (NVIDIA) */
    ok = ok && ck(strstr(e, "solido.fs") && (strstr(e, "0:6:") || strstr(e, "0(6)")), "erro cita arquivo e linha");
    if (!ok) printf("  erro: \"%s\"\n", vfx_last_error());
    ok = ok && ck(vfx_load_shader("solido", SOLID) == 0, "consertar");
    ok = ok && same_rgb(center_pixel(sprite), (Color){51, 102, 153, 255}, "volta a desenhar");
    ok = ok && ck(vfx_last_error()[0] == '\0', "erro some depois de consertar");
    if (!ok) printf("  erro: \"%s\"\n", vfx_last_error());
    return ok;
}

static int test_missing_uniform(void)
{
    int ok = ck(vfx_load_shader("solido", SOLID) == 0, "carregar solido");
    ok = ok && load_effect("solido", "{\"u_nope\":1}");
    Color c = pixel_at(sprite, 10, 10); /* canto: o sprite não cobre */
    ok = ok && ck(strstr(vfx_last_error(), "u_nope") != NULL, "erro cita o uniform inexistente");
    ok = ok && same_rgb(c, (Color){24, 24, 32, 255}, "sem shader desenhado, só o palco");
    return ok && ck(strstr(vfx_last_error(), "solido") != NULL, "erro cita o shader");
}

static int test_clock(void)
{
    int ok = ck(vfx_load_shader("relogio", CLOCK) == 0, "carregar relogio") && load_effect("relogio", "{}");
    vfx_seek(12);
    ok = ok && same_rgb(center_pixel(sprite), (Color){51, 12, 0, 255}, "u_time = 0,2 e u_frame = 12 no frame 12");
    vfx_seek(24);
    ok = ok && same_rgb(center_pixel(sprite), (Color){102, 24, 0, 255}, "u_time = 0,4 e u_frame = 24 no frame 24");
    return ok;
}

/* u_time e u_frame contam desde o start da camada. */
static int test_start(void)
{
    const char *json = "{\"id\":\"s\",\"duration\":48,\"seed\":1,\"layers\":["
                       "{\"type\":\"shader\",\"start\":10,\"shader\":\"relogio\"}]}";
    int ok = ck(vfx_load_shader("relogio", CLOCK) == 0, "carregar relogio") && ck(vfx_load_json(json) == 0, "json");
    vfx_seek(5);
    ok = ok && same_rgb(pixel_at(sprite, 10, 10), (Color){24, 24, 32, 255}, "antes do start só o palco");
    vfx_seek(10);
    ok = ok && same_rgb(center_pixel(sprite), (Color){0, 0, 0, 255}, "no start u_time e u_frame são 0");
    vfx_seek(22);
    return ok && same_rgb(center_pixel(sprite), (Color){51, 12, 0, 255}, "12 frames depois do start");
}

/* Shader quebrado que o efeito atual não usa não pode prender o erro. */
static int test_unused_error(void)
{
    int ok = ck(vfx_load_shader("roto", BROKEN) == 0, "carregar roto") && load_effect("roto", "{}");
    center_pixel(sprite);
    ok = ok && ck(vfx_last_error()[0] != '\0', "roto usado deveria dar erro");
    ok = ok && ck(vfx_load_shader("solido", SOLID) == 0, "carregar solido") && load_effect("solido", "{}");
    center_pixel(sprite);
    return ok && ck(vfx_last_error()[0] == '\0', "erro de shader não usado continua na tela");
}

/* A falha tem de ser vista mesmo se o host silenciar o log do raylib. */
static int test_silent_log(void)
{
    int ok = ck(vfx_load_shader("mudo", SOLID) == 0, "carregar mudo");
    ok = ok && load_effect("mudo", "{\"u_c\":[0.2,0.4,0.6]}");
    center_pixel(sprite);
    SetTraceLogLevel(LOG_NONE);
    ok = ok && ck(vfx_load_shader("mudo", BROKEN) == 0, "fonte quebrado guardado");
    Color c = center_pixel(sprite);
    SetTraceLogLevel(TEST_LOG_LEVEL);
    ok = ok && ck(vfx_last_error()[0] != '\0', "falha sem log deveria dar erro");
    return ok && same_rgb(c, (Color){51, 102, 153, 255}, "shader anterior continua sem log");
}

/* Pós de shaders/aberracao.fs no quadro 0 (força cheia, u_intensity 0,15) sobre fundo vazio com um retângulo branco
 * opaco em x >= 480. Em (470, 180) o deslocamento é ~+22,6 px: o R vem do branco (x ~493), o G e o B do vazio; o pixel
 * tem de ser vermelho opaco, não sumir com o alfa do vazio. Em (100, 180) nenhuma amostra pega o branco: continua vazio. */
static int test_aberration_alpha(void)
{
    char *text = LoadFileText("shaders/aberracao.fs");
    int ok = ck(text && vfx_load_shader("aberracao", text) == 0, "carregar aberracao");
    UnloadFileText(text);
    ok = ok && ck(vfx_load_json("{\"id\":\"a\",\"duration\":30,\"seed\":1,\"layers\":[{\"type\":\"screen\",\"amplitude\":0,"
                                "\"shader\":\"aberracao\",\"uniforms\":{\"u_intensity\":0.15}}]}") == 0, "efeito");
    vfx_seek(0); /* o quadro do teste anterior sobrevive ao load */
    RenderTexture2D scene = LoadRenderTexture(WIDTH, HEIGHT), out = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(scene);
    ClearBackground(BLANK);
    DrawRectangle(480, 0, WIDTH - 480, HEIGHT, WHITE);
    EndTextureMode();
    vfx_post_draw(scene, out);
    Image img = LoadImageFromTexture(out.texture);
    Color red = GetImageColor(img, 470, HEIGHT - 1 - 180), empty = GetImageColor(img, 100, HEIGHT - 1 - 180);    UnloadImage(img);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    ok = ok && same_rgb(red, (Color){255, 0, 0, 255}, "franja vermelha") && ck(red.a == 255, "franja vermelha opaca");
    return ok && ck(empty.a == 0, "longe do branco continua transparente");
}

/* Desenha só o shader `name` (compila se preciso) num alvo de 8x8. */
static void draw_named(const char *name)
{
    VfxShader s = {0};
    RenderTexture2D rt = LoadRenderTexture(8, 8);
    strcpy(s.shader, name);
    BeginTextureMode(rt);
    vfx_shader_draw(&s, 0, sprite, (Vector2){8, 8});
    EndTextureMode();
    UnloadRenderTexture(rt);
}

/* Slots internos ("__...", ex. __vfx_glow) reportam erro de compilação em vfx_last_error. Precedência: erro de camada
 * > interno > uniform. Shader de usuário quebrado sem camada que o use não entra. */
static int test_internal_precedence(void);

static int test_internal_errors(void)
{
    char err[VFX_ERR_LEN];
    int ok = ck(vfx_shader_store("__bad", BROKEN, err, sizeof err) == 0, "guardar __bad");
    ok = ok && ck(vfx_last_error()[0] == '\0', "antes de desenhar não há erro");
    draw_named("__bad");
    ok = ok && ck(strstr(vfx_last_error(), "__bad.fs") != NULL, "erro do slot interno aparece");
    ok = ok && ck(vfx_shader_store("__bad", SOLID, err, sizeof err) == 0, "__bad consertado");
    draw_named("__bad");
    ok = ok && ck(vfx_last_error()[0] == '\0', "recarregar o slot interno limpa o erro");
    return ok && test_internal_precedence();
}

/* Precedência (camada antes do interno), nome interno de 63 caracteres e shader de usuário sem camada. */
static int test_internal_precedence(void)
{
    char err[VFX_ERR_LEN], longo[VFX_NAME_LEN];
    memset(longo, 'n', sizeof longo - 1);
    longo[sizeof longo - 1] = '\0';
    longo[0] = longo[1] = '_'; /* 63 caracteres, nome interno */
    int ok = ck(vfx_shader_store("__bad", BROKEN, err, sizeof err) == 0, "__bad quebrado de novo");
    ok = ok && ck(vfx_load_shader("broken", BROKEN) == 0, "carregar broken") && load_effect("broken", "{}");
    vfx_seek(0);
    center_pixel(sprite);
    draw_named("__bad");
    ok = ok && ck(strncmp(vfx_last_error(), "broken.fs", 9) == 0, "erro de camada vem antes do interno");
    ok = ok && ck(vfx_load_shader("broken", SOLID) == 0, "broken consertado") && load_effect("broken", "{}");
    vfx_seek(0);
    center_pixel(sprite);
    ok = ok && ck(vfx_shader_store("__bad", SOLID, err, sizeof err) == 0, "__bad consertado de novo");
    draw_named("__bad");
    ok = ok && ck(vfx_last_error()[0] == '\0', "sem erro antes do nome longo");
    ok = ok && ck(vfx_shader_store(longo, BROKEN, err, sizeof err) == 0, "nome longo guardado");
    draw_named(longo);
    const char *e = vfx_last_error();
    ok = ok && ck(strlen(e) < VFX_ERR_LEN && strncmp(e, longo, VFX_NAME_LEN - 1) == 0, "nome de 63 caracteres sem estourar");
    ok = ok && ck(vfx_load_shader("sobra", BROKEN) == 0, "carregar sobra");
    draw_named("sobra");
    ok = ok && ck(vfx_shader_store(longo, SOLID, err, sizeof err) == 0, "nome longo consertado");
    draw_named(longo);
    return ok && ck(vfx_last_error()[0] == '\0', "shader do usuário sem camada não prende o erro");
}

static int test_internal_error_does_not_leak(void)
{
    char err[VFX_ERR_LEN];
    int ok = ck(vfx_shader_store("__bad_leak", BROKEN, err, sizeof err) == 0, "guardar __bad_leak");
    draw_named("__bad_leak");
    ok = ok && ck(strstr(vfx_last_error(), "__bad_leak.fs") != NULL, "erro apareceu apos draw");
    ok = ok && ck(vfx_load_json("{\"id\":\"limpo\",\"duration\":10,\"seed\":1,\"layers\":[]}") == 0, "carregar efeito limpo");
    ok = ok && ck(vfx_last_error()[0] == '\0', "vfx_last_error vazio apos carregar efeito limpo");
    return ok;
}

int main(void)
{
    if (!gpu_open("test_shader")) return SKIP_CODE;
    sprite = LoadTexture("sprites/teste.png");
    int ok = sprite.id != 0 && test_repo_shaders() && test_uniforms() && test_broken_keeps_previous();
    ok = ok && test_missing_uniform() && test_clock() && test_start() && test_unused_error() && test_silent_log();
    ok = ok && test_aberration_alpha() && test_internal_errors() && test_internal_error_does_not_leak();
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
