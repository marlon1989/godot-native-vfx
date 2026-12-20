#include <stdlib.h>
#include <string.h>
#include "harness.h"
#include "rlgl.h"
#include "cJSON.h"

#define T 4
#define M_RESET 30
static const int ANTES[] = {5, M_RESET};
#define MAX_EFEITOS 64
#define BYTES (WIDTH * HEIGHT * 4)

static Texture2D sprite;
static RenderTexture2D scene, shown, final_rt;
static char *efeitos[MAX_EFEITOS];
static int n_efeitos;
static int com_camadas[MAX_EFEITOS];
static int duracoes[MAX_EFEITOS];
static int ok = 1;
static int resets;
static int resets_esperados;

static void check(int cond, const char *what, const char *efeito)
{
    if (cond) return;
    printf("FAIL %s: %s\n", efeito, what);
    ok = 0;
}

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

static int tem_camadas(const char *path, int *dur)
{
    static VfxEffect efeito;
    char err[VFX_ERR_LEN] = "arquivo não lê";
    char *text = LoadFileText(path);
    int rc = text ? vfx_parse(text, &efeito, err, sizeof err) : -1;
    UnloadFileText(text);
    check(rc == 0, err, path);
    if (dur) *dur = rc == 0 ? efeito.duration : 0;
    return rc == 0 && efeito.layer_count > 0;
}

static int cmp_path(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static int add_dir(const char *dir, const char *prefix)
{
    FilePathList files = LoadDirectoryFilesEx(dir, ".json", false);
    int com = 0;
    qsort(files.paths, files.count, sizeof(char *), cmp_path);
    for (unsigned i = 0; i < files.count && n_efeitos < MAX_EFEITOS; i++) {
        if (strncmp(GetFileName(files.paths[i]), prefix, strlen(prefix)) != 0) continue;
        size_t len = strlen(files.paths[i]) + 1;
        efeitos[n_efeitos] = malloc(len);
        memcpy(efeitos[n_efeitos], files.paths[i], len);
        com_camadas[n_efeitos] = tem_camadas(files.paths[i], &duracoes[n_efeitos]);
        com += com_camadas[n_efeitos++];
    }
    UnloadDirectoryFiles(files);
    return com;
}

static void check_minimo(const char *dir, int com, int minimo)
{
    if (com >= minimo) return;
    printf("FAIL %s: %d efeitos com camadas, mínimo %d\n", dir, com, minimo);
    ok = 0;
}

static void print_so_a(void)
{
    int n = 0;
    for (int i = 0; i < n_efeitos; i++) n += !com_camadas[i];
    printf("%d efeito(s) só como A (sem camadas):", n);
    for (int i = 0; i < n_efeitos; i++) {
        if (!com_camadas[i]) printf(" %s", GetFileName(efeitos[i]));
    }
    printf("\n");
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

static Image capture(void)
{
    render();
    return LoadImageFromTexture(final_rt.texture);
}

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

typedef struct { int antes, frame; Image q0; } Recarga;

static Image historia_recarga(const char *a, const char *b, int m, Recarga *r)
{
    load(a);
    vfx_play(1);
    run_frames(m);
    r->antes = vfx_frame();
    load(b);
    r->frame = vfx_frame();
    r->q0 = (r->antes > 0 && r->frame == 0 && m == M_RESET) ? capture() : (Image){0};
    run_frames(T);
    return capture();
}

static Image historia_limpa(const char *b, int frame, Image *q0)
{
    load(b);
    vfx_play(1);
    vfx_seek(frame);
    if (q0) *q0 = capture();
    run_frames(T);
    return capture();
}

static char *json_sem_camadas(const char *path)
{
    char *text = LoadFileText(path);
    cJSON *root = text ? cJSON_Parse(text) : NULL;
    UnloadFileText(text);
    char *out = NULL;
    if (root) {
        cJSON_DeleteItemFromObjectCaseSensitive(root, "motion");
        cJSON_DeleteItemFromObjectCaseSensitive(root, "layers");
        if (cJSON_AddArrayToObject(root, "layers")) out = cJSON_PrintUnformatted(root);
        cJSON_Delete(root);
    }
    return out;
}

static Image historia_sem_camadas(const char *b, int frame)
{
    char *json = json_sem_camadas(b);
    int rc = json ? vfx_load_json(json) : -1;
    check(rc == 0, json ? vfx_last_error() : "JSON de B sem texto ou cJSON falhou", b);
    cJSON_free(json);
    vfx_play(1);
    vfx_seek(frame);
    run_frames(T);
    return capture();
}

static void check_visivel(Image img, Image sem_camadas, const char *efeito)
{
    check(diff_pixels(img, sem_camadas, NULL) > 0, "efeito não aparece no quadro comparado", efeito);
}

static void check_efeito(int i, int m)
{
    const char *b = efeitos[i], *a = efeitos[(i + 1) % n_efeitos];
    Recarga r = {0};
    Image h2 = historia_recarga(a, b, m, &r), h1_q0 = {0};
    int reset = r.antes > 0 && r.frame == 0 && m == M_RESET;
    if (m == M_RESET && r.antes >= duracoes[i]) resets_esperados++;
    Image h1 = historia_limpa(b, r.frame, reset ? &h1_q0 : NULL);
    Image sem_camadas = historia_sem_camadas(b, r.frame);
    int n = diff_pixels(h2, h1, b);
    check(n == 0, "recarga sobre outro efeito muda o quadro", b);
    if (reset) {
        resets++;
        int n0 = diff_pixels(r.q0, h1_q0, b);
        check(n0 == 0, "recarga com reset muda o quadro 0", b);
        UnloadImage(r.q0);
        UnloadImage(h1_q0);
    }
    check_visivel(h1, sem_camadas, b);
    printf("%s %s (A = %s, A tocou %d, frame %d): %d pixels diferentes\n", n ? "FAIL" : "ok", b, a, m, r.frame, n);
    UnloadImage(h2);
    UnloadImage(h1);
    UnloadImage(sem_camadas);
}

static void check_frame_zerado(int m)
{
    const char *longo = "tests/fixtures/recarga/trail3d.json", *curto = "tests/fixtures/recarga/curto.json";
    load(longo);
    vfx_play(1);
    run_frames(m);
    check(vfx_frame() >= 3, "pré-condição: o frame antes de carregar curto.json tem de ser >= 3", longo);
    load(curto);
    check(vfx_frame() == 0, "efeito mais curto que o frame atual não voltou ao frame 0", curto);
}

static void check_frame_mantido(void)
{
    const char *longo = "tests/fixtures/recarga/trail3d.json", *curto = "tests/fixtures/recarga/curto.json";
    load(curto);
    vfx_play(1);
    run_frames(2);
    int f = vfx_frame();
    check(f > 0 && f < 3, "pré-condição: o frame de curto.json tem de estar em 1 ou 2", curto);
    load(longo);
    check(vfx_frame() == f, "efeito mais longo que o frame atual não manteve o frame", longo);
}

static void open_targets(void)
{
    sprite = LoadTexture("sprites/teste.png");
    scene = LoadRenderTextureEx(WIDTH, HEIGHT, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    check(rlFramebufferComplete(scene.id), "framebuffer R16G16B16A16 incompleto", "cena");
    shown = LoadRenderTexture(WIDTH, HEIGHT);
    final_rt = LoadRenderTexture(WIDTH, HEIGHT);
}

static void check_reload_2d(const char *layer, const char *extra)
{
    check(load_2d(layer, ""), "carga inicial", layer);
    vfx_seek(5);
    Image clean = capture();
    check(load_2d(layer, extra), "carga com posição", layer);
    vfx_play(1);
    run_frames(5);
    Image changed = capture();
    check(diff_pixels(clean, changed, NULL) > 0, "posição/blend invisíveis", layer);
    check(load_2d(layer, ""), "recarga sem posição e blend", layer);
    Image reloaded = capture();
    check(vfx_frame() == 5 && diff_pixels(clean, reloaded, layer) == 0, "estado 2D residual", layer);
    UnloadImage(reloaded);
    UnloadImage(changed);
    UnloadImage(clean);
}

static void test_reload_2d(void)
{
    check_reload_2d(FLIPBOOK_2D, ",\"x\":7,\"y\":-3");
    check_reload_2d(TRAIL_2D, ",\"x\":7,\"y\":-3");
    check_reload_2d(PARTICLES_2D, ",\"x\":7,\"y\":-3,\"blend\":\"add\"");
}

static int parse_modo(int argc, char **argv)
{
    if (argc == 1) return 0;
    if (argc != 3 || strcmp(argv[1], "--antes") != 0) return -1;
    if (strcmp(argv[2], "5") == 0) return 5;
    if (strcmp(argv[2], "30") == 0) return M_RESET;
    return -1;
}

static void run_corpus(int modo)
{
    check_minimo("vfx", add_dir("vfx", ""), 4);
    check_minimo("tests/fixtures/6g", add_dir("tests/fixtures/6g", "import_"), 7);
    check_minimo("tests/fixtures/recarga", add_dir("tests/fixtures/recarga", ""), 2);
    check(n_efeitos < MAX_EFEITOS, "corpus atingiu MAX_EFEITOS e foi truncado", "corpus");
    check(n_efeitos >= 2, "corpus com menos de 2 efeitos", "corpus");
    for (size_t k = 0; k < sizeof ANTES / sizeof ANTES[0]; k++) {
        if (modo && ANTES[k] != modo) continue;
        for (int i = 0; i < n_efeitos; i++) {
            if (com_camadas[i]) check_efeito(i, ANTES[k]);
        }
    }
}

static void check_resets(void)
{
    char msg[128];
    snprintf(msg, sizeof msg, "%d B com reset em M_RESET, esperado %d (pares com r.antes >= duration)",
             resets, resets_esperados);
    check(resets == resets_esperados && resets_esperados >= 2, msg, "corpus");
    check_frame_zerado(M_RESET);
    check_frame_mantido();
}

int main(int argc, char **argv)
{
    int modo = parse_modo(argc, argv);
    if (modo < 0) {
        printf("uso: test_reload [--antes 5|30]\n");
        return 2;
    }
    if (!gpu_open("test_reload")) return SKIP_CODE;
    open_targets();
    if (modo == 0 || modo == 5) test_reload_2d();
    load_shaders();
    run_corpus(modo);
    if (modo == 0 || modo == M_RESET) check_resets();
    print_so_a();
    CloseWindow();
    printf("%s: %d efeitos\n", ok ? "PASS" : "FAIL", n_efeitos);
    return ok ? 0 : 1;
}
