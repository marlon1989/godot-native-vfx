/* R1: recarga não herda estado (test-policy, regra 3), num contrato só para todas as camadas.
 * Para cada efeito B do corpus, duas histórias têm de dar o mesmo quadro, byte a byte, pelo caminho do main.c:
 *   H2: carrega A (outro efeito), toca e desenha M quadros, carrega B sem seek (o frame fica) e desenha T quadros;
 *   H1: carrega B, toca, vai ao mesmo frame por seek e desenha T quadros.
 * O oráculo é o determinismo por seed: nenhuma fixture gravada. Usa GPU (SKIP só com VFX_ALLOW_GL_SKIP). */
#include <stdlib.h>
#include <string.h>
#include "harness.h"
#include "rlgl.h"

#define M 5 /* quadros de A antes da recarga */
#define T 4 /* quadros de B depois dela */
#define MAX_EFEITOS 64
#define BYTES (WIDTH * HEIGHT * 4)

static Texture2D sprite;
static RenderTexture2D scene, shown, final_rt;
static char *efeitos[MAX_EFEITOS];
static int n_efeitos;
static int ok = 1;

static void check(int cond, const char *what, const char *efeito)
{
    if (cond) return;
    printf("FAIL %s: %s\n", efeito, what);
    ok = 0;
}

/* Mesmo quadro do main.c: palco e camadas na cena HDR, pós-processamento, apresentação com shake. */
static void render(void)
{
    BeginTextureMode(scene);
    stage_draw(sprite, WIDTH, HEIGHT);
    vfx_draw(sprite, WIDTH, HEIGHT);
    EndTextureMode();
    vfx_post_draw(scene, shown);
    BeginTextureMode(final_rt);
    ClearBackground(BLACK);
    vfx_present(shown);
    EndTextureMode();
}

static void run_frames(int n)
{
    for (int i = 0; i < n; i++) {
        render();
        vfx_tick();
    }
}

static int load(const char *path)
{
    char *text = LoadFileText(path);
    int rc = text ? vfx_load_json(text) : -1;
    UnloadFileText(text);
    check(rc == 0, vfx_last_error(), path);
    return rc == 0;
}

static void add_dir(const char *dir, const char *prefix)
{
    FilePathList files = LoadDirectoryFilesEx(dir, ".json", false);
    for (unsigned i = 0; i < files.count && n_efeitos < MAX_EFEITOS; i++) {
        if (strncmp(GetFileName(files.paths[i]), prefix, strlen(prefix)) != 0) continue;
        size_t len = strlen(files.paths[i]) + 1;
        efeitos[n_efeitos] = malloc(len);
        memcpy(efeitos[n_efeitos++], files.paths[i], len);
    }
    UnloadDirectoryFiles(files);
}

static void load_shaders(void)
{
    FilePathList files = LoadDirectoryFilesEx("shaders", ".fs", false);
    for (unsigned i = 0; i < files.count; i++) {
        char *text = LoadFileText(files.paths[i]);
        check(text && vfx_load_shader(GetFileNameWithoutExt(files.paths[i]), text) == 0, "shader", files.paths[i]);
        UnloadFileText(text);
    }
    UnloadDirectoryFiles(files);
}

/* Quadro final como bytes RGBA8 (o chamador libera com UnloadImage). */
static Image capture(void)
{
    render();
    return LoadImageFromTexture(final_rt.texture);
}

/* Conta os pixels diferentes; com efeito != NULL, mostra o primeiro. */
static int diff_pixels(Image a, Image b, const char *efeito)
{
    const unsigned char *pa = a.data, *pb = b.data;
    int n = 0;
    for (int i = 0; i < BYTES; i += 4) {
        if (memcmp(pa + i, pb + i, 4) == 0) continue;
        if (n++ == 0 && efeito) printf("  %s: 1o pixel diferente em (%d,%d): H2 (%d,%d,%d,%d) H1 (%d,%d,%d,%d)\n", efeito,
                            (i / 4) % WIDTH, (i / 4) / WIDTH, pa[i], pa[i + 1], pa[i + 2], pa[i + 3],
                            pb[i], pb[i + 1], pb[i + 2], pb[i + 3]);
    }
    return n;
}

/* H2 com A antes de B; devolve o quadro e, em *frame, o frame em que B ficou depois da recarga. */
static Image historia_recarga(const char *a, const char *b, int *frame)
{
    load(a);
    vfx_play(1);
    run_frames(M);
    load(b);
    *frame = vfx_frame();
    run_frames(T);
    return capture();
}

static Image historia_limpa(const char *b, int frame)
{
    load(b);
    vfx_play(1);
    vfx_seek(frame);
    run_frames(T);
    return capture();
}

/* Um efeito que não muda o quadro deixaria o contrato vazio para ele. */
static void check_visivel(Image img, Image palco, const char *efeito)
{
    check(diff_pixels(img, palco, NULL) > 0, "efeito não aparece no quadro comparado", efeito);
}

static void check_efeito(int i, Image palco)
{
    const char *b = efeitos[i], *a = efeitos[(i + 1) % n_efeitos];
    int frame;
    Image h2 = historia_recarga(a, b, &frame);
    Image h1 = historia_limpa(b, frame);
    int n = diff_pixels(h2, h1, b);
    check(n == 0, "recarga sobre outro efeito muda o quadro", b);
    check_visivel(h1, palco, b);
    printf("%s %s (A = %s, frame %d): %d pixels diferentes\n", n ? "FAIL" : "ok", b, a, frame, n);
    UnloadImage(h2);
    UnloadImage(h1);
}

static Image quadro_do_palco(void)
{
    vfx_load_json("{\"id\":\"vazio\",\"duration\":60,\"seed\":1,\"layers\":[]}");
    check(vfx_last_error()[0] == 0, vfx_last_error(), "vazio");
    vfx_play(1);
    return capture();
}

static void open_targets(void)
{
    sprite = LoadTexture("sprites/teste.png");
    scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    check(rlFramebufferComplete(scene.id), "framebuffer R16G16B16A16 incompleto", "cena");
    shown = LoadRenderTexture(WIDTH, HEIGHT);
    final_rt = LoadRenderTexture(WIDTH, HEIGHT);
}

int main(void)
{
    if (!gpu_open("test_reload")) return SKIP_CODE;
    open_targets();
    load_shaders();
    add_dir("vfx", "");
    add_dir("tests/fixtures/6g", "import_");
    add_dir("tests/fixtures/recarga", "");
    check(n_efeitos >= 2, "corpus com menos de 2 efeitos", "corpus");
    Image palco = quadro_do_palco();
    for (int i = 0; i < n_efeitos; i++) check_efeito(i, palco);
    UnloadImage(palco);
    CloseWindow();
    printf("%s: %d efeitos\n", ok ? "PASS" : "FAIL", n_efeitos);
    return ok ? 0 : 1;
}
