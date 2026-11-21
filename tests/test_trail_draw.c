#include <string.h>
#include "harness.h"
#include "vfx_trail.h"

static const Color DARK = {24, 24, 32, 255};
static const Color VERMELHO = {255, 0, 0, 255};
static const Color AZUL = {0, 0, 255, 255};
static const Color LARANJA = {255, 140, 0, 255};

static Color frame_pixel(int x, int y)
{
    Texture2D none = {0};
    RenderTexture2D target = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(target);
    ClearBackground(DARK);
    vfx_draw(none, WIDTH, HEIGHT);
    EndTextureMode();
    Image img = LoadImageFromTexture(target.texture);
    Color c = GetImageColor(img, x, HEIGHT - 1 - y);
    UnloadImage(img);
    UnloadRenderTexture(target);
    return c;
}

static int lit(Color c)
{
    return !(c.r == DARK.r && c.g == DARK.g && c.b == DARK.b);
}

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

static const char *RIBBON =
    "{\"id\":\"r\",\"duration\":200,\"seed\":1,\"layers\":["
    "{\"type\":\"trail\",\"width\":12,\"duration\":200,\"velocity\":{\"x\":60,\"y\":0},"
    "\"gradient\":[[0,\"#ff0000\"],[1,\"#0000ff\"]]}]}";

static int test_ribbon(void)
{
    int ok = ck(vfx_load_json(RIBBON) == 0, "carregar fita");
    vfx_seek(200);
    ok &= same_rgb(frame_pixel(519, 180), VERMELHO, "cabeça: cor do gradiente 0 (vermelho)");
    ok &= ck(lit(frame_pixel(510, 176)), "perto da cabeça: largura quase cheia (meia largura 5,7 px)");
    ok &= ck(!lit(frame_pixel(510, 150)), "acima da fita: palco");
    ok &= ck(!lit(frame_pixel(321, 180)), "cauda: largura zero, nada desenhado");
    ok &= ck(lit(frame_pixel(420, 182)), "meio da fita: 2,5 px abaixo do centro está dentro (meia largura 3 px)");
    ok &= ck(!lit(frame_pixel(420, 184)), "meio da fita: 4,5 px abaixo está fora");
    Color mid = frame_pixel(420, 180);
    ok &= ck(mid.r < 200 && mid.b > 60, "meio do rastro: mistura entre vermelho (cabeça) e azul (cauda)");
    return ok;
}

static const char *STILL =
    "{\"id\":\"z\",\"duration\":20,\"seed\":1,\"layers\":[{\"type\":\"trail\",\"width\":12,\"duration\":10}]}";

static int test_still(void)
{
    int ok = ck(vfx_load_json(STILL) == 0, "carregar fita parada");
    vfx_seek(10);
    ok &= ck(!lit(frame_pixel(WIDTH / 2, HEIGHT / 2)), "velocidade 0: fita sem área, palco intacto");
    vfx_seek(0);
    ok &= ck(!lit(frame_pixel(WIDTH / 2, HEIGHT / 2)), "quadro 0 (um só ponto): palco intacto");
    return ok;
}

static const char *TEXTURED =
    "{\"id\":\"x\",\"duration\":200,\"seed\":1,\"layers\":["
    "{\"type\":\"trail\",\"width\":12,\"duration\":200,\"velocity\":{\"x\":60,\"y\":0},\"texture\":\"teste\"}]}";
static const char *MISSING =
    "{\"id\":\"x\",\"duration\":200,\"seed\":1,\"layers\":["
    "{\"type\":\"trail\",\"width\":12,\"duration\":200,\"velocity\":{\"x\":60,\"y\":0},\"texture\":\"nao_existe\"}]}";

static int test_texture(void)
{
    int ok = ck(vfx_load_json(TEXTURED) == 0, "carregar fita com textura");
    vfx_seek(200);
    ok &= same_rgb(frame_pixel(510, 176), LARANJA, "textura teste: a fita sai com o texel laranja (sem vértice colorido)");
    ok &= ck(vfx_load_json(MISSING) == 0, "carregar fita com textura ausente");
    vfx_seek(200);
    ok &= ck(!lit(frame_pixel(510, 176)), "textura ausente: nada desenhado");
    return ok;
}

static const char *CUT =
    "{\"id\":\"c\",\"duration\":200,\"seed\":1,\"layers\":[{\"type\":\"trail\",\"width\":120,\"duration\":60,"
    "\"velocity\":{\"x\":60,\"y\":0}}]}";

static int test_tail_cut(void)
{
    int ok = ck(vfx_load_json(CUT) == 0, "carregar fita com cauda cortada");
    vfx_seek(200);
    ok &= ck(!lit(frame_pixel(340, 180)) && !lit(frame_pixel(400, 180)) && !lit(frame_pixel(440, 180)),
             "quadros antes da janela de 60: sem fita entre x 330 e 440");
    ok &= ck(!lit(frame_pixel(457, 180)), "logo atrás da cauda nova (x 460): palco");
    ok &= ck(lit(frame_pixel(462, 180)), "cauda nova em x 460: a fita começa ali (meia largura 2,5 px)");
    ok &= ck(lit(frame_pixel(519, 180)), "cabeça ainda desenhada");
    return ok;
}

static const char *LIVE =
    "{\"id\":\"f\",\"duration\":200,\"seed\":1,\"layers\":[{\"type\":\"trail\",\"width\":12,\"duration\":200,"
    "\"velocity\":{\"x\":60,\"y\":0}}]}";

static int set_live(const char *path, float v)
{
    int ok = ck(vfx_load_json(LIVE) == 0, "carregar fita viva");
    vfx_seek(200);
    vfx_set_param(0, path, v);
    return ck(vfx_last_error()[0] == '\0', path) && ok;
}

static int test_live_fields(void)
{
    int ok = set_live("velocity.x", 30);
    ok &= ck(lit(frame_pixel(415, 180)), "velocity.x 30: a fita chega até x 420");
    ok &= ck(!lit(frame_pixel(510, 176)), "velocity.x 30: nada em x 510 (vx mudou, não vy)");
    ok &= set_live("velocity.y", 30);
    ok &= ck(lit(frame_pixel(420, 230)), "velocity.y 30: a fita desce na diagonal (x 420 -> y 230)");
    ok &= ck(!lit(frame_pixel(420, 180)), "velocity.y 30: sem fita na horizontal (vy mudou, não vx)");
    ok &= set_live("gravity", 30);
    ok &= ck(lit(frame_pixel(420, 221)), "gravity 30: a fita curva para baixo (x 420 -> y 221,7)");
    ok &= ck(!lit(frame_pixel(420, 180)), "gravity 30: sem fita reta na horizontal");
    return ok;
}

static int test_texture_v(void)
{
    Image img = GenImageColor(4, 4, VERMELHO);
    ImageDrawRectangle(&img, 0, 2, 4, 2, AZUL);
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    VfxTrail t = {0};
    t.width = 40;
    t.duration = 200;
    t.vx = 60;
    RenderTexture2D target = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(target);
    ClearBackground(DARK);
    vfx_trail_draw(&t, 200, (Vector2){WIDTH / 2.0f, HEIGHT / 2.0f}, tex);
    EndTextureMode();
    Image out = LoadImageFromTexture(target.texture);
    Color abaixo = GetImageColor(out, 510, HEIGHT - 1 - 189), acima = GetImageColor(out, 510, HEIGHT - 1 - 170);
    int ok = same_rgb(abaixo, VERMELHO, "v 0,25 (metade de cima da textura): vermelho");
    ok &= same_rgb(acima, AZUL, "v 0,75 (metade de baixo da textura): azul");
    UnloadImage(out);
    UnloadRenderTexture(target);
    UnloadTexture(tex);
    return ok;
}

static int test_live_width(void)
{
    int ok = ck(vfx_load_json(RIBBON) == 0, "carregar fita");
    vfx_seek(200);
    ok &= ck(lit(frame_pixel(510, 176)), "antes: largura 12");
    vfx_set_param(0, "width", 4);
    ok &= ck(vfx_last_error()[0] == '\0', "width vivo aceito");
    ok &= ck(vfx_frame() == 200, "set_param não muda o quadro");
    ok &= ck(!lit(frame_pixel(510, 176)), "depois: largura 4, a fita encolheu");
    return ok;
}

static const char *STRIP =
    "{\"id\":\"t\",\"duration\":60,\"seed\":1,\"layers\":[{\"type\":\"trail\",\"width\":8,\"duration\":30,"
    "\"velocity\":{\"x\":90,\"y\":-60},\"gravity\":120}]}";
static unsigned char copy[1 << 20];

static int capture(void)
{
    int n = vfx_capture_strip(12, 0);
    if (n > 0 && n <= (int)sizeof copy) memcpy(copy, vfx_strip_png(), (size_t)n);
    return n;
}

static int has_opaque_pixel(const unsigned char *png, int n)
{
    Image img = LoadImageFromMemory(".png", png, n);
    int found = 0;
    for (int x = 0; x < img.width && !found; x++)
        for (int y = 0; y < img.height && !found; y++) found = GetImageColor(img, x, y).a > 0;
    UnloadImage(img);
    return found;
}

static int test_strip(void)
{
    static unsigned char first[1 << 20];
    int ok = ck(vfx_load_json(STRIP) == 0, "carregar fita para a tira");
    vfx_play(1);
    ticks(30);
    frame_pixel(0, 0);
    int a = capture();
    if (!ck(a > 0 && a <= (int)sizeof first, "captura da fita falhou")) return 0;
    memcpy(first, copy, (size_t)a);
    ok &= ck(has_opaque_pixel(first, a), "tira da fita vazia");
    ok &= ck(capture() == a && memcmp(first, copy, (size_t)a) == 0, "duas capturas da fita diferem");
    ok &= ck(vfx_frame() == 30, "frame não restaurado depois da tira");
    return ok;
}

int main(void)
{
    if (!gpu_open("test_trail_draw")) return SKIP_CODE;
    int ok = 1;
    ok &= test_ribbon();
    ok &= test_still();
    ok &= test_texture();
    ok &= test_texture_v();
    ok &= test_tail_cut();
    ok &= test_live_fields();
    ok &= test_live_width();
    ok &= test_strip();
    CloseWindow();
    return ok ? 0 : 1;
}
