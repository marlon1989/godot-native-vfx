/* Fase 6G: "end" nas camadas que desenham (flipbook, flash, screen com shake e pós, rastro 3D). Depois do end a camada não
 * desenha, então o quadro é o do efeito vazio. Os esperados são escritos à mão (a fórmula fica no comentário de cada
 * teste); o controle sem end prova que a diferença vem do end. Precisa de GPU: sem ela o teste sai com SKIP. */
#include <string.h>
#include "harness.h"

#define INVERTE_FS "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\nuniform sampler2D texture0;\n" \
                   "void main() { vec4 c = texture(texture0, fragTexCoord); finalColor = vec4(1.0 - c.rgb, c.a); }\n"
#define VAZIO "{\"id\":\"v\",\"duration\":60,\"seed\":1,\"layers\":[]}"
static const Color LARANJA = {255, 140, 0, 255};

static int ok = 1;
static Texture2D sprite;

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

/* Carrega o efeito e leva ao quadro 0 (carga seguida de seek). Erro de carga derruba ok. */
static void carrega(const char *json)
{
    if (vfx_load_json(json) != 0) {
        printf("FAIL carga: %s\n", vfx_last_error());
        ok = 0;
    }
    vfx_seek(0);
}

/* Cor do pixel (x, y), de cima para baixo. Imagem sem dados derruba ok e devolve magenta, que nenhum esperado usa. */
static Color pixel_de(Image img, int x, int y)
{
    if (!img.data) {
        ok = 0;
        return (Color){255, 0, 255, 255};
    }
    return ((Color *)img.data)[(HEIGHT - 1 - y) * WIDTH + x];
}

/* Imagem inteira do quadro atual pelo caminho da página: palco e efeito numa cena, pós-processada para 8 bits. */
static Image quadro_pos(void)
{
    RenderTexture2D scene = LoadRenderTexture(WIDTH, HEIGHT), out = LoadRenderTexture(WIDTH, HEIGHT);
    Image img;
    BeginTextureMode(scene);
    stage_draw(sprite, WIDTH, HEIGHT);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene, out);
    img = LoadImageFromTexture(out.texture);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return img;
}

/* Imagem inteira do quadro atual sobre fundo preto, só com vfx_draw (o mesmo caminho do teste de rastro 3D). */
static Image quadro_preto(void)
{
    RenderTexture2D rt = LoadRenderTexture(WIDTH, HEIGHT);
    Image img;
    BeginTextureMode(rt);
    ClearBackground(BLACK);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    img = LoadImageFromTexture(rt.texture);
    UnloadRenderTexture(rt);
    return img;
}

/* Cor de um pixel do quadro pós-processado, sem deixar imagem para trás. */
static Color pos_em(int x, int y)
{
    Image img = quadro_pos();
    Color c = pixel_de(img, x, y);
    UnloadImage(img);
    return c;
}

/* Igualdade byte a byte de duas imagens inteiras; imagem sem dados ou de outro tamanho é diferente. */
static int mesma_imagem(Image a, Image b)
{
    if (!a.data || !b.data || a.width != WIDTH || b.width != WIDTH || a.height != HEIGHT || b.height != HEIGHT) return 0;
    return memcmp(a.data, b.data, (size_t)WIDTH * HEIGHT * 4) == 0;
}

static const char *FLIP_END =
    "{\"id\":\"f\",\"duration\":24,\"seed\":1,\"layers\":[{\"type\":\"flipbook\",\"start\":0,\"end\":3,"
    "\"sheet\":\"fx_teste\",\"frames\":8,\"fps\":30}]}";
static const char *FLIP_SEM =
    "{\"id\":\"f\",\"duration\":24,\"seed\":1,\"layers\":[{\"type\":\"flipbook\",\"start\":0,"
    "\"sheet\":\"fx_teste\",\"frames\":8,\"fps\":30}]}";

/* C-A01: flipbook, quadro = elapsed·fps/60. No quadro 2: 2·30/60 = 1, verde. No quadro 3 (= end): só o palco laranja.
 * Controle sem end: no quadro 3, 3·30/60 = 1,5 -> 1, verde. */
static void test_flipbook_end(void)
{
    carrega(FLIP_END);
    vfx_seek(2);
    ok &= ck(same_rgb(center_pixel(sprite), (Color){0, 255, 0, 255}, "flipbook: quadro 2 é o verde"), "flipbook quadro 2");
    vfx_seek(3);
    ok &= ck(same_rgb(center_pixel(sprite), LARANJA, "flipbook: no end, só o palco"), "flipbook end");
    carrega(FLIP_SEM);
    vfx_seek(2);
    ok &= ck(same_rgb(center_pixel(sprite), (Color){0, 255, 0, 255}, "controle: quadro 2 verde"), "controle flipbook 2");
    vfx_seek(3);
    ok &= ck(same_rgb(center_pixel(sprite), (Color){0, 255, 0, 255}, "controle: quadro 3 ainda verde sem end"), "controle flipbook 3");
}

static const char *FLASH_END =
    "{\"id\":\"f\",\"duration\":24,\"seed\":1,\"layers\":[{\"type\":\"flash\",\"start\":0,\"end\":1,"
    "\"color\":\"#ffffff\",\"intensity\":1,\"frames\":4}]}";
static const char *FLASH_SEM =
    "{\"id\":\"f\",\"duration\":24,\"seed\":1,\"layers\":[{\"type\":\"flash\",\"start\":0,"
    "\"color\":\"#ffffff\",\"intensity\":1,\"frames\":4}]}";

/* C-A02: flash com intensidade 1 no quadro 0: (255,255,0), como em test_flash. No quadro 1 (= end): palco laranja.
 * Controle sem end: no quadro 1 a intensidade é 0,75 (alfa 191), G = 140 + 140·191/255 = 244,9. */
static void test_flash_end(void)
{
    Color c;
    carrega(FLASH_END);
    ok &= ck(same_rgb(pos_em(320, 180), (Color){255, 255, 0, 255}, "flash: quadro 0 claro"), "flash quadro 0");
    vfx_seek(1);
    ok &= ck(same_rgb(pos_em(320, 180), LARANJA, "flash: no end (quadro 1), só o palco"), "flash end");
    carrega(FLASH_SEM);
    vfx_seek(1);
    c = pos_em(320, 180);
    ok &= ck(same_rgb(c, (Color){255, 245, 0, 255}, "controle: quadro 1 sem end ainda clareia"), "controle flash");
}

static const char *POST_END =
    "{\"id\":\"p\",\"duration\":30,\"seed\":1,\"layers\":[{\"type\":\"screen\",\"amplitude\":0,\"shader\":\"inverte\","
    "\"end\":10}]}";

/* C-A03(i): pós-processamento com end 10. No quadro 9 o escuro (24,24,32) vira (231,231,223); no quadro 10 o pós sai
 * da cadeia e o pixel volta ao escuro. */
static void test_screen_post_end(void)
{
    carrega(POST_END);
    vfx_seek(9);
    ok &= ck(same_rgb(pos_em(10, 10), (Color){231, 231, 223, 255}, "pós: quadro 9 invertido"), "pós quadro 9");
    vfx_seek(10);
    ok &= ck(same_rgb(pos_em(10, 10), (Color){24, 24, 32, 255}, "pós: quadro 10 (= end) sem inversão"), "pós end");
}

static const char *SHAKE_END =
    "{\"id\":\"s\",\"duration\":30,\"seed\":1,\"layers\":[{\"type\":\"screen\",\"amplitude\":10,\"decay\":0,\"end\":4}]}";

/* C-A03(ii): shake de amplitude 10 com seed 1 e end 4. No quadro 3 a imagem difere do efeito vazio (o shake desloca);
 * no quadro 4 (= end) é igual ao efeito vazio, byte a byte. */
static void test_screen_shake_end(void)
{
    Image vazio3, vazio4, shake3, shake4;
    carrega(VAZIO);
    vfx_seek(3);
    vazio3 = quadro_pos();
    vfx_seek(4);
    vazio4 = quadro_pos();
    carrega(SHAKE_END);
    vfx_seek(3);
    shake3 = quadro_pos();
    vfx_seek(4);
    shake4 = quadro_pos();
    ok &= ck(!mesma_imagem(vazio3, shake3), "shake: no quadro 3 a imagem difere do vazio");
    ok &= ck(mesma_imagem(vazio4, shake4), "shake: no quadro 4 (= end) a imagem é a do vazio");
    UnloadImage(vazio3);
    UnloadImage(vazio4);
    UnloadImage(shake3);
    UnloadImage(shake4);
}

static const char *TRAIL_END =
    "{\"id\":\"t\",\"duration\":60,\"seed\":1,\"motion\":{\"velocity\":[6,0,0]},\"layers\":[{\"type\":\"trail3d\","
    "\"length_seconds\":0.5,\"end\":20}]}";
static const char *TRAIL_SEM =
    "{\"id\":\"t\",\"duration\":60,\"seed\":1,\"motion\":{\"velocity\":[6,0,0]},\"layers\":[{\"type\":\"trail3d\","
    "\"length_seconds\":0.5}]}";

/* Câmera padrão do efeito, escrita à mão (como em test_draw_trail3d): position (0,2,6), target (0,-0.5,0), fov 50. */
static Camera3D camera_padrao(void) { return (Camera3D){{0, 2, 6}, {0, -0.5f, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE}; }

/* C-A04: a fita cobre (1,0,0) no quadro 19 e, com end 20, some no quadro 20: a imagem é a do efeito vazio. O controle
 * sem end cobre o ponto no quadro 20, então o teste distingue. */
static void test_trail_end(void)
{
    Vector2 p = GetWorldToScreenEx((Vector3){1, 0, 0}, camera_padrao(), WIDTH, HEIGHT);
    int x = (int)p.x, y = (int)p.y;
    Image img19, img20, vazio, sem20;
    carrega(TRAIL_END);
    vfx_seek(19);
    img19 = quadro_preto();
    ok &= ck(pixel_de(img19, x, y).r == 255, "rastro: quadro 19 cobre (1,0,0)");
    vfx_seek(20);
    img20 = quadro_preto();
    ok &= ck(pixel_de(img20, x, y).r == 0, "rastro: quadro 20 (= end) não cobre (1,0,0)");
    carrega(VAZIO);
    vfx_seek(20);
    vazio = quadro_preto();
    ok &= ck(mesma_imagem(img20, vazio), "rastro: quadro 20 é a imagem do efeito vazio");
    carrega(TRAIL_SEM);
    vfx_seek(20);
    sem20 = quadro_preto();
    ok &= ck(pixel_de(sem20, x, y).r == 255, "controle: sem end, o quadro 20 ainda cobre (1,0,0)");
    UnloadImage(img19);
    UnloadImage(img20);
    UnloadImage(vazio);
    UnloadImage(sem20);
}

int main(void)
{
    if (!gpu_open("layer_end_draw")) return SKIP_CODE;
    sprite = LoadTexture("sprites/teste.png");
    ok = ok && sprite.id != 0 && vfx_load_shader("inverte", INVERTE_FS) == 0;
    if (!ok) printf("FAIL: sprite ou shader não carregou\n");
    test_flipbook_end();
    test_flash_end();
    test_screen_post_end();
    test_screen_shake_end();
    test_trail_end();
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
