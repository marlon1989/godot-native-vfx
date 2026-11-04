/* Fase 5 (etapa C): camada screen. Shake (xorshift da seed do efeito, da camada e do quadro) com decaimento
 * A·(1−D)^elapsed, pós-processamento em cadeia sobre a cena, parser, set_param e uniforms vivos, e a tira.
 * Usa GPU (SKIP sem contexto). Palco escuro com o sprite laranja 32x32 em (304, 164): canto de cima à esquerda. */
#include <math.h>
#include <string.h>
#include "harness.h"
#include "vfx_particles.h"
#include "vfx_screen.h"

#define HEAD "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\nuniform sampler2D texture0;\n"
#define SPRITE_X 304
#define SPRITE_Y 164
#define EPS 1e-3f
#define STRIP_CAP (1 << 20)

static const Color DARK = {24, 24, 32, 255};
static const Color LARANJA = {255, 140, 0, 255};
/* Inverte as cores: o escuro (24,24,32) vira (231,231,223) e o laranja vira (0,115,255). */
static const char *INVERTE = HEAD "void main() { vec4 c = texture(texture0, fragTexCoord); finalColor = vec4(1.0 - c.rgb, c.a); }\n";
/* Só o vermelho: o escuro vira (24,0,0). Não comuta com INVERTE. */
static const char *VERMELHO = HEAD "void main() { vec4 c = texture(texture0, fragTexCoord); finalColor = vec4(c.r, 0.0, 0.0, c.a); }\n";
static const char *TINGE = HEAD "uniform vec3 u_c;\nvoid main() { vec4 c = texture(texture0, fragTexCoord); finalColor = vec4(c.rgb * u_c, c.a); }\n";

static Texture2D sprite;

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

/* Estado inicial do xorshift da camada no quadro: seed ^ (camada+1)·0x9E3779B9 ^ quadro·0x85EBCA6B. */
static unsigned int estado(unsigned int seed, int layer, int elapsed)
{
    return seed ^ ((unsigned int)(layer + 1) * 0x9E3779B9u) ^ ((unsigned int)elapsed * 0x85EBCA6Bu);
}

/* Deslocamento esperado a partir do estado, refeito à mão: dois sorteios do xorshift32 em [-1, 1), vezes a
 * amplitude (em float, sem arredondar). */
static void expected_shake_f(unsigned int st, float amp, float *x, float *y)
{
    float ux = ((float)(vfx_rng_next(&st) >> 8) / 16777216.0f) * 2.0f - 1.0f;
    float uy = ((float)(vfx_rng_next(&st) >> 8) / 16777216.0f) * 2.0f - 1.0f;
    *x = amp * ux;
    *y = amp * uy;
}

/* Mesmo deslocamento, arredondado para pixel. */
static void expected_shake(unsigned int st, float amp, int *dx, int *dy)
{
    float x, y;
    expected_shake_f(st, amp, &x, &y);
    *dx = (int)lroundf(x);
    *dy = (int)lroundf(y);
}

/* Compõe como a página: palco e camadas numa cena, pós-processamento para outra render texture; lê (x, y) de cima. */
static Color out_pixel(Texture2D tex, int x, int y)
{
    RenderTexture2D scene = LoadRenderTexture(WIDTH, HEIGHT), out = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(scene);
    stage_draw(tex, WIDTH, HEIGHT);
    vfx_draw(tex, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene, out);
    Image img = LoadImageFromTexture(out.texture);
    Color c = GetImageColor(img, x, HEIGHT - 1 - y); /* a imagem de uma render texture vem de cabeça para baixo */
    UnloadImage(img);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return c;
}

/* O canto de cima à esquerda do sprite está em (x, y) e o pixel à sua esquerda é do palco escuro. */
static int sprite_starts_at(int x, int y)
{
    return same_rgb(out_pixel(sprite, x, y), LARANJA, "canto do sprite") &&
           same_rgb(out_pixel(sprite, x - 1, y), DARK, "palco à esquerda do sprite");
}

/* shake: a mesma seed, camada e quadro dão o mesmo deslocamento, com a direção do sorteio da seed. */
static int test_shake_seed(void)
{
    VfxScreen s = {0};
    s.amplitude = 100;
    s.decay = 0.5f;
    Vector2 a = vfx_screen_shake(&s, 7, 0, 3), b = vfx_screen_shake(&s, 7, 0, 3);
    Vector2 c = vfx_screen_shake(&s, 8, 0, 3), d = vfx_screen_shake(&s, 7, 1, 3);
    int dx, dy;
    expected_shake(estado(7, 0, 3), 12.5f, &dx, &dy);
    int ok = ck(a.x == b.x && a.y == b.y, "mesma seed, camada e quadro: mesmo deslocamento");
    ok &= ck(a.x != c.x || a.y != c.y, "seed diferente: deslocamento diferente");
    ok &= ck(a.x != d.x || a.y != d.y, "camada diferente: deslocamento diferente");
    ok &= ck((int)roundf(a.x) == dx && (int)roundf(a.y) == dy, "direção = sorteio da seed, camada e quadro");
    return ok;
}

/* Amplitude 0: nenhum deslocamento, em nenhum quadro. */
static int test_zero_amplitude(void)
{
    VfxScreen s = {0};
    s.decay = 0.2f;
    Vector2 v = vfx_screen_shake(&s, 7, 0, 5);
    return ck(v.x == 0 && v.y == 0, "amplitude 0: sem deslocamento");
}

/* A·(1−D)^elapsed com valores à mão: 100·0,5² = 25; 80·0,75² = 45; D = 1 zera depois do primeiro quadro. */
static int test_decay(void)
{
    VfxScreen s = {0};
    s.amplitude = 100;
    s.decay = 0.5f;
    int ok = ck(fabsf(vfx_screen_amplitude(&s, 0) - 100) < EPS, "quadro 0: amplitude cheia");
    ok &= ck(fabsf(vfx_screen_amplitude(&s, 2) - 25) < EPS, "D 0,5, quadro 2: 100·0,5² = 25");
    int dx, dy;
    expected_shake(estado(7, 0, 2), 25, &dx, &dy);
    Vector2 v = vfx_screen_shake(&s, 7, 0, 2);
    ok &= ck((int)roundf(v.x) == dx && (int)roundf(v.y) == dy, "deslocamento do quadro 2 = 25 vezes o sorteio");
    s.amplitude = 80;
    s.decay = 0.25f;
    ok &= ck(fabsf(vfx_screen_amplitude(&s, 2) - 45) < EPS, "A 80, D 0,25, quadro 2: 80·0,75² = 45");
    s.amplitude = 100;
    s.decay = 1;
    ok &= ck(vfx_screen_amplitude(&s, 0) == 100 && vfx_screen_amplitude(&s, 1) == 0, "D 1: zero depois do quadro 0");
    v = vfx_screen_shake(&s, 7, 0, 1);
    ok &= ck(v.x == 0 && v.y == 0, "D 1: deslocamento zero no quadro 1");
    ok &= ck(vfx_screen_amplitude(&s, -1) == 0, "antes do start: zero");
    return ok;
}

static const char *LAYER_JSON = "{\"id\":\"p\",\"duration\":30,\"seed\":1,\"layers\":[%s]}";

/* 1 = o parser aceitou a camada; err recebe a mensagem se recusou. */
static int parses(const char *layer, VfxEffect *e, char *err)
{
    static char json[600];
    snprintf(json, sizeof json, LAYER_JSON, layer);
    return vfx_parse(json, e, err, VFX_ERR_LEN) == 0;
}

/* 1 = recusada e a mensagem cita o campo. */
static int rejected_at(const char *layer, const char *campo)
{
    static VfxEffect e;
    char err[VFX_ERR_LEN];
    if (parses(layer, &e, err)) return 0;
    return strstr(err, campo) != NULL;
}

/* Parser: campos, padrões (decay 0,3 e sem shader) e recusas com o nome do campo. */
static int test_parser(void)
{
    static VfxEffect e;
    char err[VFX_ERR_LEN];
    int ok = ck(parses("{\"type\":\"screen\",\"amplitude\":12}", &e, err), "shake mínimo aceito");
    ok &= ck(e.layers[0].type == VFX_LAYER_SCREEN && e.layers[0].start == 0, "tipo screen, start 0");
    ok &= ck(e.layers[0].as.screen.amplitude == 12 && e.layers[0].as.screen.decay == 0.3f, "padrão de decay 0,3");
    ok &= ck(rejected_at("{\"type\":\"screen\",\"amplitude\":5,\"uniforms\":{\"u_c\":1}}", "uniforms"),
             "uniforms sem shader: erro citando o campo");
    ok &= ck(e.layers[0].as.screen.post.shader[0] == '\0', "sem shader: só shake");
    ok &= ck(parses("{\"type\":\"screen\",\"start\":5,\"amplitude\":1000,\"decay\":1,\"shader\":\"inverte\","
                    "\"uniforms\":{\"u_c\":[1,0,0]}}", &e, err), "campos completos aceitos");
    const VfxScreen *s = &e.layers[0].as.screen;
    ok &= ck(e.layers[0].start == 5 && s->amplitude == 1000 && s->decay == 1, "start, amplitude e decay lidos");
    ok &= ck(strcmp(s->post.shader, "inverte") == 0 && s->post.uniform_count == 1, "shader e uniform lidos");
    ok &= ck(rejected_at("{\"type\":\"screen\",\"decay\":0.5}", "amplitude"), "amplitude ausente");
    ok &= ck(rejected_at("{\"type\":\"screen\",\"amplitude\":-1}", "amplitude"), "amplitude -1");
    ok &= ck(rejected_at("{\"type\":\"screen\",\"amplitude\":1000.5}", "amplitude"), "amplitude acima de 1000");
    ok &= ck(rejected_at("{\"type\":\"screen\",\"amplitude\":\"12\"}", "amplitude"), "amplitude como texto");
    ok &= ck(rejected_at("{\"type\":\"screen\",\"amplitude\":5,\"decay\":1.5}", "decay"), "decay 1,5");
    ok &= ck(rejected_at("{\"type\":\"screen\",\"amplitude\":5,\"decay\":-0.1}", "decay"), "decay -0,1");
    ok &= ck(rejected_at("{\"type\":\"screen\",\"amplitude\":5,\"shader\":\"a-b\"}", "shader"), "nome de shader inválido");
    return ok;
}

static const char *SHAKE_ONLY = "{\"id\":\"v\",\"duration\":30,\"seed\":1,\"layers\":["
                                "{\"type\":\"screen\",\"amplitude\":10,\"decay\":1}]}";

/* Shake de amplitude 10 com seed 1: o sprite sai do lugar no quadro 0 (pelo sorteio refeito à mão) e volta no
 * quadro 3 com D = 1. set_param ao vivo de amplitude e de decay muda o que se vê, sem recarregar. */
static int test_shake_draw_and_live(void)
{
    int ok = ck(vfx_load_json(SHAKE_ONLY) == 0, "carregar shake");
    int dx0, dy0, dx3, dy3;
    expected_shake(estado(1, 0, 0), 10, &dx0, &dy0);
    expected_shake(estado(1, 0, 3), 10, &dx3, &dy3);
    ok &= ck(dx0 != 0 || dy0 != 0, "seed 1: o quadro 0 desloca");
    ok &= ck(dx3 != 0 || dy3 != 0, "seed 1: o quadro 3 desloca quando o decay é 0");
    vfx_seek(0);
    ok &= ck(sprite_starts_at(SPRITE_X + dx0, SPRITE_Y + dy0), "quadro 0: o sprite desloca pelo sorteio");
    vfx_set_param(0, "amplitude", 0);
    ok &= ck(vfx_last_error()[0] == '\0', "amplitude 0 aceita ao vivo");
    ok &= ck(sprite_starts_at(SPRITE_X, SPRITE_Y), "amplitude 0 ao vivo: o sprite volta ao lugar");
    vfx_set_param(0, "amplitude", 10);
    vfx_seek(3);
    ok &= ck(sprite_starts_at(SPRITE_X, SPRITE_Y), "decay 1: no quadro 3 não há deslocamento");
    vfx_set_param(0, "decay", 0);
    ok &= ck(vfx_last_error()[0] == '\0', "decay 0 aceito ao vivo");
    ok &= ck(sprite_starts_at(SPRITE_X + dx3, SPRITE_Y + dy3), "decay 0 ao vivo: o quadro 3 ainda desloca");
    return ok;
}

static const char *POST_ONE = "{\"id\":\"p\",\"duration\":30,\"seed\":1,\"layers\":["
                              "{\"type\":\"screen\",\"amplitude\":0,\"shader\":\"inverte\"}]}";

/* Pós-processamento: a cena inteira passa pelo shader; o escuro e o laranja trocam para os valores à mão. */
static int test_post_color(void)
{
    int ok = ck(vfx_load_shader("inverte", INVERTE) == 0, "carregar inverte");
    ok &= ck(vfx_load_json(POST_ONE) == 0, "carregar pós de uma camada");
    ok &= same_rgb(out_pixel(sprite, 10, 10), (Color){231, 231, 223, 255}, "fundo escuro invertido");
    ok &= same_rgb(out_pixel(sprite, 320, 180), (Color){0, 115, 255, 255}, "sprite laranja invertido");
    ok &= ck(vfx_last_error()[0] == '\0', "sem erro de shader");
    return ok;
}

static const char *CHAIN = "{\"id\":\"c\",\"duration\":30,\"seed\":1,\"layers\":["
                           "{\"type\":\"screen\",\"amplitude\":0,\"shader\":\"vermelho\"},"
                           "{\"type\":\"screen\",\"amplitude\":0,\"shader\":\"inverte\"}]}";

/* Duas camadas em ordem: primeiro o vermelho (escuro -> (24,0,0)), depois a inversão ((231,255,255)). Na ordem
 * trocada a inversão viria antes e o resultado seria (231,0,0). */
static int test_chain_order(void)
{
    int ok = ck(vfx_load_shader("vermelho", VERMELHO) == 0, "carregar vermelho");
    ok &= ck(vfx_load_shader("inverte", INVERTE) == 0, "carregar inverte");
    ok &= ck(vfx_load_json(CHAIN) == 0, "carregar cadeia");
    return ok && same_rgb(out_pixel(sprite, 10, 10), (Color){231, 255, 255, 255}, "vermelho e depois inverte");
}

static const char *TINGE_JSON = "{\"id\":\"u\",\"duration\":30,\"seed\":1,\"layers\":["
                                "{\"type\":\"screen\",\"amplitude\":0,\"shader\":\"tinge\",\"uniforms\":{\"u_c\":[1,0,0]}}]}";

/* Uniform de camada screen: vem do JSON, muda ao vivo com vfx_set_uniform e recusa nome inexistente. */
static int test_uniform(void)
{
    int ok = ck(vfx_load_shader("tinge", TINGE) == 0, "carregar tinge");
    ok &= ck(vfx_load_json(TINGE_JSON) == 0, "carregar tinge do JSON");
    ok &= same_rgb(out_pixel(sprite, 10, 10), (Color){24, 0, 0, 255}, "uniform do JSON: u_c = (1,0,0)");
    const float verde[3] = {0, 1, 0};
    vfx_set_uniform(0, "u_c", verde, 3);
    ok &= ck(vfx_last_error()[0] == '\0', "set_uniform em camada screen aceito");
    ok &= same_rgb(out_pixel(sprite, 10, 10), (Color){0, 24, 0, 255}, "uniform vivo: u_c = (0,1,0)");
    vfx_set_uniform(0, "u_nope", verde, 1);
    ok &= ck(strstr(vfx_last_error(), "u_nope") != NULL, "uniform inexistente recusado");
    return ok && same_rgb(out_pixel(sprite, 10, 10), (Color){0, 24, 0, 255}, "recusado não muda o valor");
}

/* Efeito de uma flipbook (sprite inteiro no quadro 0) com shake pequeno e inversão; e o mesmo sem a camada screen. */
static const char *STRIP_SCREEN = "{\"id\":\"t\",\"duration\":24,\"seed\":1,\"layers\":["
                                  "{\"type\":\"flipbook\",\"sheet\":\"teste\",\"frames\":1,\"fps\":30},"
                                  "{\"type\":\"screen\",\"amplitude\":4,\"decay\":0.5,\"shader\":\"inverte\"}]}";
static const char *STRIP_PLAIN = "{\"id\":\"t\",\"duration\":24,\"seed\":1,\"layers\":["
                                 "{\"type\":\"flipbook\",\"sheet\":\"teste\",\"frames\":1,\"fps\":30}]}";

/* Carrega o efeito, captura a tira de 12 em 12 quadros em dst e devolve o tamanho (0 = falhou). */
static int capture_into(const char *json, unsigned char *dst)
{
    int ok = vfx_load_json(json) == 0;
    out_pixel(sprite, 0, 0); /* um vfx_draw: informa o tamanho do alvo */
    int n = vfx_capture_strip(12, 0);
    if (n > 0 && n <= STRIP_CAP) memcpy(dst, vfx_strip_png(), (size_t)n);
    return ok ? n : 0;
}

/* A tira com screen é determinística, contém o shake e o pós-processamento (o centro do quadro 0 fica invertido,
 * com alfa cheio: o shake é de 4 px, então o sprite de 32 px ainda cobre o centro). */
static int test_strip_screen(void)
{
    static unsigned char a[STRIP_CAP], b[STRIP_CAP], plain[STRIP_CAP];
    int ok = ck(vfx_load_shader("inverte", INVERTE) == 0, "carregar inverte");
    int na = capture_into(STRIP_SCREEN, a), nb = capture_into(STRIP_SCREEN, b), np = capture_into(STRIP_PLAIN, plain);
    ok &= ck(na > 0 && na == nb && memcmp(a, b, (size_t)na) == 0, "tira com screen: mesmos bytes nas duas capturas");
    ok &= ck(np > 0 && (np != na || memcmp(plain, a, (size_t)na) != 0), "tira com screen difere da sem screen");
    Image img = LoadImageFromMemory(".png", a, na);
    ok &= same_rgb(GetImageColor(img, WIDTH / 2, HEIGHT / 2), (Color){0, 115, 255, 255}, "centro do quadro 0 invertido");
    ok &= ck(GetImageColor(img, WIDTH / 2, HEIGHT / 2).a == 255, "centro do quadro 0 com alfa cheio");
    UnloadImage(img);
    return ok;
}

static const char *IDENTIDADE = HEAD "void main() { finalColor = texture(texture0, fragTexCoord); }\n";

/* Partícula semitransparente (#ff8000, alfa 128) no centro, no quadro 0; a versão com screen passa por um shader
 * identidade. A cena já tem o pixel misturado (alfa < 255), e o pós não pode mudá-lo. */
static const char *HALF_PLAIN = "{\"id\":\"m\",\"duration\":30,\"seed\":1,\"layers\":[{\"type\":\"particles\",\"burst\":1,"
                                "\"life\":{\"min\":60,\"max\":60},\"speed\":{\"min\":0,\"max\":0},"
                                "\"color\":{\"gradient\":[[0,\"#ff800080\"],[1,\"#ff800080\"]]}}]}";
static const char *HALF_IDENT = "{\"id\":\"m\",\"duration\":30,\"seed\":1,\"layers\":[{\"type\":\"particles\",\"burst\":1,"
                                "\"life\":{\"min\":60,\"max\":60},\"speed\":{\"min\":0,\"max\":0},"
                                "\"color\":{\"gradient\":[[0,\"#ff800080\"],[1,\"#ff800080\"]]}},"
                                "{\"type\":\"screen\",\"amplitude\":0,\"shader\":\"identidade\"}]}";

/* O quadro a testar: o JSON, se o palco escuro entra (senão fundo vazio) e o número do quadro. */
typedef struct { const char *json; int stage; int frame; } Quadro;
/* A cena do quadro e a saída de vfx_post_draw, ambas como imagens de cima para baixo. */
typedef struct { Image cena, saida; } Imagens;

/* Cena do quadro (palco escuro, ou fundo vazio com stage = 0, mais as camadas) e a saída de vfx_post_draw. */
static void frame_images(const Quadro *q, Imagens *im)
{
    RenderTexture2D scene = LoadRenderTexture(WIDTH, HEIGHT), out = LoadRenderTexture(WIDTH, HEIGHT);
    vfx_load_json(q->json);
    vfx_seek(q->frame);
    BeginTextureMode(scene);
    ClearBackground(q->stage ? DARK : BLANK);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene, out);
    im->cena = LoadImageFromTexture(scene.texture);
    im->saida = LoadImageFromTexture(out.texture);
    ImageFlipVertical(&im->cena);
    ImageFlipVertical(&im->saida);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
}

static int same_rgba(Color got, Color want, const char *where)
{
    if (got.r == want.r && got.g == want.g && got.b == want.b && got.a == want.a) return 1;
    printf("FAIL %s: esperado (%d,%d,%d,%d), obtido (%d,%d,%d,%d)\n",
           where, want.r, want.g, want.b, want.a, got.r, got.g, got.b, got.a);
    return 0;
}

/* O pós não muda o pixel (x, y) da cena: cópia exata, com cor e alfa. */
static int copy_keeps(const Quadro *q, int x, int y, const char *what)
{
    Imagens im;
    frame_images(q, &im);
    Color a = GetImageColor(im.cena, x, y), b = GetImageColor(im.saida, x, y);
    UnloadImage(im.cena);
    UnloadImage(im.saida);
    return ck(a.a < 255, "o pixel da cena tem que ser semitransparente") && same_rgba(b, a, what);
}

/* Cópia sem mistura: alfa semitransparente vira o mesmo alfa, em palco opaco e em fundo vazio. */
static int test_copy_alpha(void)
{
    int ok = ck(vfx_load_shader("identidade", IDENTIDADE) == 0, "carregar identidade");
    ok &= copy_keeps(&(Quadro){HALF_PLAIN, 1, 0}, 320, 180, "sem screen, palco escuro");
    ok &= copy_keeps(&(Quadro){HALF_PLAIN, 0, 0}, 320, 180, "sem screen, fundo vazio");
    ok &= copy_keeps(&(Quadro){HALF_IDENT, 1, 0}, 320, 180, "shader identidade, palco escuro");
    ok &= copy_keeps(&(Quadro){HALF_IDENT, 0, 0}, 320, 180, "shader identidade, fundo vazio");
    return ok;
}

/* A tira com fundo vazio: o centro do quadro 0 é o da cena, com o mesmo alfa. */
static int test_strip_alpha(void)
{
    static unsigned char buf[STRIP_CAP];
    Imagens im;
    frame_images(&(Quadro){HALF_PLAIN, 0, 0}, &im);
    Image cena = im.cena, saida = im.saida;
    Color want = GetImageColor(cena, WIDTH / 2, HEIGHT / 2);
    UnloadImage(cena);
    UnloadImage(saida);
    int n = capture_into(HALF_PLAIN, buf);
    if (!ck(n > 0, "captura da tira falhou")) return 0;
    Image img = LoadImageFromMemory(".png", buf, n);
    int ok = same_rgba(GetImageColor(img, WIDTH / 2, HEIGHT / 2), want, "tira, quadro 0: igual à cena");
    UnloadImage(img);
    return ok;
}

/* Partícula subindo 60 px (quadro 60, centro em y 120): o pós mantém cada pixel no lugar, sem espelhar y. */
static const char *FALL = "{\"id\":\"q\",\"duration\":90,\"seed\":1,\"layers\":["
                          "{\"type\":\"particles\",\"burst\":1,\"life\":{\"min\":120,\"max\":120},\"speed\":{\"min\":60,\"max\":60},"
                          "\"angle\":{\"min\":270,\"max\":270},\"color\":{\"gradient\":[[0,\"#ff8000\"],[1,\"#ff8000\"]]}},"
                          "{\"type\":\"screen\",\"amplitude\":0,\"shader\":\"identidade\"}]}";

static int test_post_keeps_orientation(void)
{
    Imagens im;
    frame_images(&(Quadro){FALL, 1, 60}, &im);
    Image cena = im.cena, saida = im.saida;
    Color topo = GetImageColor(cena, 320, 120), base = GetImageColor(cena, 320, 240);
    int ok = ck(topo.r == 255 && topo.g == 128, "cena: partícula em y 120");
    ok &= same_rgba(GetImageColor(saida, 320, 120), topo, "pós: partícula no mesmo lugar");
    ok &= same_rgba(GetImageColor(saida, 320, 240), base, "pós: y 240 igual à cena (sem espelho)");
    UnloadImage(cena);
    UnloadImage(saida);
    return ok;
}

/* A camada screen começa no quadro 5: o shake é o do quadro 0 da camada, não o do quadro absoluto. */
static const char *LATE = "{\"id\":\"l\",\"duration\":30,\"seed\":1,\"layers\":["
                          "{\"type\":\"screen\",\"start\":5,\"amplitude\":10,\"decay\":1}]}";

static int test_shake_from_start(void)
{
    int dx, dy;
    int ok = ck(vfx_load_json(LATE) == 0, "carregar shake que começa no quadro 5");
    expected_shake(estado(1, 0, 0), 10, &dx, &dy);
    ok &= ck(dx != 0 || dy != 0, "seed 1: o primeiro quadro do shake desloca");
    vfx_seek(5);
    return ok && sprite_starts_at(SPRITE_X + dx, SPRITE_Y + dy);
}

/* Duas camadas screen somam os deslocamentos: a soma em float arredondada, não o de uma camada só. */
static const char *DUAS = "{\"id\":\"d\",\"duration\":30,\"seed\":1,\"layers\":["
                          "{\"type\":\"screen\",\"amplitude\":10,\"decay\":1},"
                          "{\"type\":\"screen\",\"amplitude\":10,\"decay\":1}]}";

static int test_two_shakes_sum(void)
{
    float x0, y0, x1, y1;
    int ok = ck(vfx_load_json(DUAS) == 0, "carregar duas telas");
    expected_shake_f(estado(1, 0, 0), 10, &x0, &y0);
    expected_shake_f(estado(1, 1, 0), 10, &x1, &y1);
    int dx = (int)roundf(x0 + x1), dy = (int)roundf(y0 + y1);
    ok &= ck(dx != (int)roundf(x0) || dy != (int)roundf(y0), "soma diferente do shake da camada 0");
    ok &= ck(dx != (int)roundf(x1) || dy != (int)roundf(y1), "soma diferente do shake da camada 1");
    vfx_seek(0);
    return ok && sprite_starts_at(SPRITE_X + dx, SPRITE_Y + dy);
}

/* Antes do start a camada não existe: o shader não pode passar a cena, nem com u_time negativo. */
static const char *ANTES = "{\"id\":\"a\",\"duration\":30,\"seed\":1,\"layers\":["
                           "{\"type\":\"screen\",\"start\":10,\"amplitude\":0,\"shader\":\"inverte\"}]}";

static int test_no_post_before_start(void)
{
    int ok = ck(vfx_load_json(ANTES) == 0, "carregar camada que começa no quadro 10");
    vfx_seek(0);
    ok &= same_rgb(out_pixel(sprite, 10, 10), DARK, "quadro 0: palco sem inverter");
    return ok;
}

/* vfx_present (o blit da tela) copia o pixel semitransparente sem mudá-lo: cor e alfa iguais à fonte. */
static int test_present_copy(void)
{
    RenderTexture2D src = LoadRenderTexture(WIDTH, HEIGHT), dst = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(src);
    ClearBackground(DARK);
    DrawRectangle(300, 150, 40, 60, (Color){255, 255, 255, 128});
    EndTextureMode();
    BeginTextureMode(dst);
    ClearBackground(BLANK);
    vfx_present(src);
    EndTextureMode();
    Image a = LoadImageFromTexture(src.texture), b = LoadImageFromTexture(dst.texture);
    ImageFlipVertical(&a);
    ImageFlipVertical(&b);
    Color want = GetImageColor(a, 320, 180);
    int ok = ck(want.a < 255, "fonte semitransparente");
    ok &= same_rgba(GetImageColor(b, 320, 180), want, "vfx_present: pixel igual à fonte");
    UnloadImage(a);
    UnloadImage(b);
    UnloadRenderTexture(src);
    UnloadRenderTexture(dst);
    return ok;
}

int main(void)
{
    if (!gpu_open("test_screen")) return SKIP_CODE;
    sprite = LoadTexture("sprites/teste.png");
    int ok = sprite.id != 0;
    ok &= test_shake_seed();
    ok &= test_zero_amplitude();
    ok &= test_decay();
    ok &= test_parser();
    ok &= test_shake_draw_and_live();
    ok &= test_post_color();
    ok &= test_chain_order();
    ok &= test_uniform();
    ok &= test_strip_screen();
    ok &= test_copy_alpha();
    ok &= test_strip_alpha();
    ok &= test_post_keeps_orientation();
    ok &= test_shake_from_start();
    ok &= test_two_shakes_sum();
    ok &= test_no_post_before_start();
    ok &= test_present_copy();
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
