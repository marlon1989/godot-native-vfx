/* R1: recarga não herda estado (test-policy, regra 3), num contrato só para todas as camadas.
 * Para cada efeito B com camadas do corpus (efeito sem camadas só serve de A), duas histórias
 * têm de dar o mesmo quadro, byte a byte, pelo caminho do main.c:
 *   H2: carrega A (outro efeito), toca e desenha m quadros, carrega B sem seek (o frame fica) e desenha T quadros;
 *   H1: carrega B, toca, vai ao mesmo frame por seek e desenha T quadros.
 * O oráculo é o determinismo por seed: nenhuma fixture gravada. Usa GPU (SKIP só com VFX_ALLOW_GL_SKIP). */
#include <stdlib.h>
#include <string.h>
#include "harness.h"
#include "rlgl.h"
#include "cJSON.h"

#define T 4 /* quadros de B depois da recarga */
/* Quadros de A antes da recarga, dois casos:
 *   m = 5: A toca 5 quadros; o frame de B fica 5 se B dura mais que 5 (o frame cai dentro dos efeitos curtos).
 *   m = 30: cobre camadas com start alto. O frame de A é 30 mod a duração de A. Quando esse frame é >= a duração de B,
 *   o vfx_load_json volta ao frame 0 e esse B é pulado: o número do frame do reset já é conferido em check_frame_zerado,
 *   e refazer H1 e a referência custava tempo (o teste reload caiu de ~57 s para ~27 s no CTest). Quando A dá a volta,
 *   B começa do frame 0 e é comparado normalmente. */
#define M_RESET 30
static const int ANTES[] = {5, M_RESET};
#define MAX_EFEITOS 64
#define BYTES (WIDTH * HEIGHT * 4)

static Texture2D sprite;
static RenderTexture2D scene, shown, final_rt;
static char *efeitos[MAX_EFEITOS];
static int n_efeitos;
static int com_camadas[MAX_EFEITOS];
static int ok = 1;
static int pulos; /* B pulados pelo reset de M_RESET (ver main) */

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

/* 1 se o efeito tem camadas (layer_count > 0) pelo parser do produto; falha (ok = 0) com a mensagem do parser
 * se o arquivo não ler ou não parsear. */
static int tem_camadas(const char *path)
{
    static VfxEffect efeito;
    char err[VFX_ERR_LEN] = "arquivo não lê";
    char *text = LoadFileText(path);
    int rc = text ? vfx_parse(text, &efeito, err, sizeof err) : -1;
    UnloadFileText(text);
    check(rc == 0, err, path);
    return rc == 0 && efeito.layer_count > 0;
}

/* Põe no corpus os JSON do diretório com o prefixo; devolve quantos deles têm camadas. */
static int add_dir(const char *dir, const char *prefix)
{
    FilePathList files = LoadDirectoryFilesEx(dir, ".json", false);
    int com = 0;
    for (unsigned i = 0; i < files.count && n_efeitos < MAX_EFEITOS; i++) {
        if (strncmp(GetFileName(files.paths[i]), prefix, strlen(prefix)) != 0) continue;
        size_t len = strlen(files.paths[i]) + 1;
        efeitos[n_efeitos] = malloc(len);
        memcpy(efeitos[n_efeitos], files.paths[i], len);
        com_camadas[n_efeitos] = tem_camadas(files.paths[i]);
        com += com_camadas[n_efeitos++];
    }
    UnloadDirectoryFiles(files);
    return com;
}

/* Falha se o diretório tem menos efeitos com camadas que o mínimo (diretório vazio ou quebrado conta aqui). */
static void check_minimo(const char *dir, int com, int minimo)
{
    if (com >= minimo) return;
    printf("FAIL %s: %d efeitos com camadas, mínimo %d\n", dir, com, minimo);
    ok = 0;
}

/* Linha final: quantos efeitos ficaram só como A (sem camadas) e quais são. */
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

/* Frame de A logo antes do load de B (antes) e o frame em que B ficou depois dele (frame). */
typedef struct { int antes, frame; } Recarga;

/* H2 com A por m quadros antes de B; devolve o quadro e, em *r, os frames de A e de B na recarga. */
static Image historia_recarga(const char *a, const char *b, int m, Recarga *r)
{
    load(a);
    vfx_play(1);
    run_frames(m);
    r->antes = vfx_frame();
    load(b);
    r->frame = vfx_frame();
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

/* Texto de B sem "motion" e com "layers" vazio (vfx_load_json exige o array); NULL se o arquivo ou o cJSON falhar. */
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

/* Mesmo palco e mesma linha do tempo de B, sem camadas nem movimento: o quadro que B teria se nada fosse desenhado. */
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

/* Um efeito que não muda o quadro deixaria o contrato vazio para ele: o de B tem de diferir da referência sem camadas. */
static void check_visivel(Image img, Image sem_camadas, const char *efeito)
{
    check(diff_pixels(img, sem_camadas, NULL) > 0, "efeito não aparece no quadro comparado", efeito);
}

static void check_efeito(int i, int m)
{
    const char *b = efeitos[i], *a = efeitos[(i + 1) % n_efeitos];
    Recarga r;
    Image h2 = historia_recarga(a, b, m, &r);
    if (r.antes > 0 && r.frame == 0 && m == M_RESET) {
        pulos++;
        printf("pulado: %s (o reset veio do vfx_load_json: frame de A era %d, >= duração de B; "
               "o número do frame é conferido em check_frame_zerado)\n", b, r.antes);
        UnloadImage(h2);
        return;
    }
    Image h1 = historia_limpa(b, r.frame);
    Image sem_camadas = historia_sem_camadas(b, r.frame);
    int n = diff_pixels(h2, h1, b);
    check(n == 0, "recarga sobre outro efeito muda o quadro", b);
    check_visivel(h1, sem_camadas, b);
    printf("%s %s (A = %s, A tocou %d, frame %d): %d pixels diferentes\n", n ? "FAIL" : "ok", b, a, m, r.frame, n);
    UnloadImage(h2);
    UnloadImage(h1);
    UnloadImage(sem_camadas);
}

/* H1 e H2 seguem o frame que o runtime reporta, então não veem se ele estiver errado: este confere o próprio frame.
 * curto.json dura 3 quadros; carregá-lo com o frame em m >= 3 tem de voltar ao frame 0 (vfx_load_json). */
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

/* O outro lado do contrato: com o frame dentro da duração de B (curto em 1 ou 2, B = trail3d), o load mantém o frame. */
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

int main(void)
{
    if (!gpu_open("test_reload")) return SKIP_CODE;
    open_targets();
    test_reload_2d();
    load_shaders();
    /* Dos 9 imports de 6g, AoE e Projectile ficam sem camadas por fidelidade ao Godot.
     * Mudar a contagem exige mudar o mínimo de propósito. */
    check_minimo("vfx", add_dir("vfx", ""), 4);
    check_minimo("tests/fixtures/6g", add_dir("tests/fixtures/6g", "import_"), 7);
    check_minimo("tests/fixtures/recarga", add_dir("tests/fixtures/recarga", ""), 2); /* trail3d.json e curto.json */
    check(n_efeitos < MAX_EFEITOS, "corpus atingiu MAX_EFEITOS e foi truncado", "corpus");
    check(n_efeitos >= 2, "corpus com menos de 2 efeitos", "corpus");
    for (size_t k = 0; k < sizeof ANTES / sizeof ANTES[0]; k++) {
        for (int i = 0; i < n_efeitos; i++) {
            if (com_camadas[i]) check_efeito(i, ANTES[k]);
        }
    }
    /* Só projetil (A=teste, frame 30 >= duração 10) e curto (A=trail3d, frame 30 >= duração 3) têm o reset vindo do load;
     * mudar o corpus muda esse número de propósito, como os mínimos por diretório. */
    char msg[128];
    snprintf(msg, sizeof msg, "%d B pulado(s) com M_RESET, esperado 2 (projetil e curto)", pulos);
    check(pulos == 2, msg, "corpus");
    check_frame_zerado(M_RESET);
    check_frame_mantido();
    print_so_a();
    CloseWindow();
    printf("%s: %d efeitos\n", ok ? "PASS" : "FAIL", n_efeitos);
    return ok ? 0 : 1;
}
