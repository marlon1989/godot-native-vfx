/* Fase 6G: "end" e "follow" da camada (C-07, C-10) e o efeito de end no runtime (C-15): depois do fim a camada não
 * simula, não desenha, não emite e não conta partículas vivas; o estado é função do quadro (seek, loop e load). */
#include <stdio.h>
#include <string.h>
#include "harness.h"
#include "vfx_particles.h"

static int ok = 1;
static void check(int cond, const char *what)
{
    if (!cond) {
        ok = 0;
        printf("FAIL %s\n", what);
    }
}

static VfxEffect fx;
static char err[VFX_ERR_LEN];

/* Uma camada 2D (particles) ou 3D (particles3d) com os campos `campos`; o resto é mínimo e válido. */
static int parse2d(const char *campos)
{
    char json[512];
    snprintf(json, sizeof json,
             "{\"id\":\"e\",\"duration\":60,\"seed\":1,\"layers\":[{\"type\":\"particles\",%s,"
             "\"burst\":1,\"life\":{\"min\":5,\"max\":5}}]}", campos);
    return vfx_parse(json, &fx, err, sizeof err);
}

static int parse3d(const char *campos)
{
    char json[512];
    snprintf(json, sizeof json,
             "{\"id\":\"e\",\"duration\":60,\"seed\":1,\"layers\":[{\"type\":\"particles3d\",%s,"
             "\"amount\":1,\"life\":10}]}", campos);
    return vfx_parse(json, &fx, err, sizeof err);
}

/* Recusa com mensagem que cita a camada e o campo. */
static void recusa2d(const char *campos, const char *campo, const char *what)
{
    int rc = parse2d(campos);
    check(rc != 0 && strstr(err, "layers[0]") && strstr(err, campo), what);
}

static void recusa3d(const char *campos, const char *campo, const char *what)
{
    int rc = parse3d(campos);
    check(rc != 0 && strstr(err, "layers[0]") && strstr(err, campo), what);
}

/* T-05: end com tipo errado, não inteiro, <= start, > 1e6 ou não finito é recusado com a camada e o campo. */
static void test_end_rejects(void)
{
    recusa2d("\"start\":0,\"end\":0", "end", "T-05 end = 0 (não é > start 0)");
    recusa2d("\"start\":5,\"end\":5", "end", "T-05 end = start");
    recusa2d("\"start\":5,\"end\":4", "end", "T-05 end < start");
    recusa2d("\"start\":0,\"end\":1000001", "end", "T-05 end = 1e6+1");
    recusa2d("\"start\":0,\"end\":2.5", "end", "T-05 end não inteiro");
    recusa2d("\"start\":0,\"end\":\"3\"", "end", "T-05 end string");
    recusa2d("\"start\":0,\"end\":null", "end", "T-05 end null");
    recusa2d("\"start\":0,\"end\":1e400", "end", "T-05 end infinito");
    recusa3d("\"start\":0,\"end\":true", "end", "T-05 end booleano na 3D");
}

/* T-05: end = 1e6 passa; ausente = nunca (0). */
static void test_end_accepts(void)
{
    check(parse2d("\"start\":0,\"end\":1000000") == 0, "T-05 end = 1e6 passa");
    check(fx.layers[0].end == 1000000, "T-05 end guardado");
    check(parse2d("\"start\":0") == 0 && fx.layers[0].end == 0, "T-05 end ausente = nunca (0)");
}

/* C-A05: start é inteiro em [0, 1e6] (cada limite é individual); end é inteiro em (start, 1e6]. Os dois limites são
 * testados nos valores exatos da fronteira: 1e6 passa, 1e6+1 e -1 são recusados. */
static void test_start_fronteira(void)
{
    check(parse2d("\"start\":999999,\"end\":1000000") == 0, "C-A05 start 999999 e end 1e6 passam");
    check(fx.layers[0].start == 999999 && fx.layers[0].end == 1000000, "C-A05 start e end guardados nos limites");
    check(vfx_parse("{\"id\":\"e\",\"duration\":60,\"seed\":1,\"layers\":[{\"type\":\"shader\",\"shader\":\"onda\",\"start\":1000000}]}", &fx, err, sizeof err) == 0 && fx.layers[0].start == 1000000, "C-A05 start = 1e6 passa");
    recusa2d("\"start\":1000000,\"end\":1000000", "end", "C-A05 end = start = 1e6 recusado");
    recusa2d("\"start\":1000001", "start", "C-A05 start = 1e6+1 recusado");
    recusa2d("\"start\":2.5", "start", "C-A05 start não inteiro recusado");
    recusa2d("\"start\":-1", "start", "C-A05 start negativo recusado");
}

/* C-A06 (caracterização, sem mutante de produção): start 1e6 com life 1e6 na 3D parseia e a soma 2e6 cabe em int. O
 * parser não checa start + vida; se isso virar requisito, é mudança de produção fora do Lote A. */
static void test_start_com_vida(void)
{
    static const char *J = "{\"id\":\"e\",\"duration\":60,\"seed\":1,\"layers\":[{\"type\":\"particles3d\","
                           "\"start\":1000000,\"amount\":1,\"life\":1000000}]}";
    int rc = vfx_parse(J, &fx, err, sizeof err);
    check(rc != 0 && strstr(err, "life") != NULL,
          "C-A06 start 1e6 + life 1e6 recusado pelo parser");
}

/* T-05: follow não booleano é recusado; em camada 2D também; padrão true na 3D. */
static void test_follow(void)
{
    recusa3d("\"follow\":1", "follow", "T-05 follow = 1 (não é booleano)");
    recusa3d("\"follow\":\"true\"", "follow", "T-05 follow string");
    recusa3d("\"follow\":null", "follow", "T-05 follow null");
    recusa2d("\"follow\":true", "follow", "T-05 follow em camada 2D");
    check(parse3d("\"follow\":false") == 0 && fx.layers[0].follow == 0, "T-05 follow false guardado");
    check(parse3d("\"follow\":true") == 0 && fx.layers[0].follow == 1, "T-05 follow true guardado");
    check(parse3d("\"start\":0") == 0 && fx.layers[0].follow == 1, "T-05 follow ausente = true");
}

/* T-09 (parser): mais de 32 camadas é recusado, sem truncar. */
static void test_layer_cap(void)
{
    char json[8192];
    int n = 33, len = snprintf(json, sizeof json, "{\"id\":\"e\",\"duration\":60,\"seed\":1,\"layers\":[");
    for (int i = 0; i < n; i++)
        len += snprintf(json + len, sizeof json - (size_t)len,
                        "%s{\"type\":\"particles\",\"burst\":1,\"life\":{\"min\":5,\"max\":5}}", i ? "," : "");
    snprintf(json + len, sizeof json - (size_t)len, "]}");
    check(vfx_parse(json, &fx, err, sizeof err) != 0 && strstr(err, "32"), "T-09 33 camadas recusadas com o limite");
}

/* Contagem de partículas vivas e estado 2D completo de uma camada, para comparar. */
static int same2d(const VfxSim *a, const VfxSim *b)
{
    return a->count == b->count && memcmp(a->p, b->p, (size_t)a->count * sizeof a->p[0]) == 0;
}

static const char *CENA =
    "{\"id\":\"f\",\"duration\":60,\"seed\":7,\"layers\":[{\"type\":\"particles\",\"start\":0,\"end\":20,"
    "\"burst\":3,\"life\":{\"min\":100,\"max\":100},\"speed\":{\"min\":0,\"max\":0}}]}";
static const char *VAZIO = "{\"id\":\"v\",\"duration\":60,\"seed\":1,\"layers\":[]}";

static int load(const char *json)
{
    return vfx_load_json(json) == 0;
}

/* T-11: um quadro antes do end tem partículas e pixel; no end, nenhuma, e o pixel é o do efeito vazio. */
static void test_end_pixels(Texture2D sprite)
{
    Color vazio, quadro19, quadro20;
    check(load(VAZIO), "T-11 carga do efeito vazio");
    vfx_seek(20);
    vazio = center_pixel(sprite);
    check(load(CENA), "T-11 carga da cena com end 20");
    vfx_seek(19);
    check(vfx_layer_sim(0)->count == 3, "T-11 quadro 19: 3 vivas");
    quadro19 = center_pixel(sprite);
    check(quadro19.r == 255 && quadro19.g == 255 && quadro19.b == 255, "T-11 quadro 19: pixel desenhado");
    vfx_seek(20);
    check(vfx_layer_sim(0)->count == 0, "T-11 quadro 20 (end): nenhuma viva");
    quadro20 = center_pixel(sprite);
    check(same_rgb(quadro20, vazio, "T-11 quadro 20 igual ao efeito vazio"), "T-11 end não desenha");
}

/* T-11: seek ida e volta, depois do end e antes; loop; load; seek direto = avanço sequencial. */
/* T-11: recarregar o mesmo efeito e pedir o quadro 19 dá o estado de antes; seek direto igual a avanço quadro a quadro. */
static void test_load_and_direct_seek(const VfxSim *at19)
{
    VfxSim seek10, seq10;
    check(load(CENA), "T-11 carga de novo");
    vfx_seek(19);
    check(same2d(at19, vfx_layer_sim(0)), "T-11 load: mesmo estado no 19");
    vfx_seek(10);
    seek10 = *vfx_layer_sim(0);
    vfx_play(0);
    ticks(10);
    seq10 = *vfx_layer_sim(0);
    check(same2d(&seek10, &seq10), "T-11 seek direto igual ao avanço quadro a quadro");
}

static void test_end_state(void)
{
    VfxSim at0, at19, again19;
    check(load(CENA), "T-11 carga");
    vfx_seek(0);
    at0 = *vfx_layer_sim(0); /* no quadro 0 o burst já nasce: não é zero */
    vfx_seek(19);
    at19 = *vfx_layer_sim(0);
    vfx_seek(45);
    check(vfx_layer_sim(0)->count == 0, "T-11 seek 45 (depois do end): nada vivo");
    vfx_seek(19);
    again19 = *vfx_layer_sim(0);
    check(same2d(&at19, &again19), "T-11 seek ida e volta: mesmo estado no 19");
    vfx_play(1);
    ticks(19);
    check(same2d(&at19, vfx_layer_sim(0)), "T-11 loop: quadro 19 igual ao seek");
    ticks(1);
    check(vfx_layer_sim(0)->count == 0, "T-11 loop: quadro 20 vazio");
    ticks(40);
    check(vfx_frame() == 0 && same2d(&at0, vfx_layer_sim(0)), "T-11 loop: volta ao 0 com o estado do quadro 0");
    ticks(19);
    check(same2d(&at19, vfx_layer_sim(0)), "T-11 loop: a volta repete o 19");
    test_load_and_direct_seek(&at19);
}

int main(void)
{
    test_end_rejects();
    test_end_accepts();
    test_follow();
    test_layer_cap();
    test_start_fronteira();
    test_start_com_vida();
    if (!gpu_open("layer_end")) return ok ? SKIP_CODE : 1; /* falha de parser não vira SKIP */
    Texture2D sprite = LoadTexture("sprites/teste.png");
    test_end_pixels(sprite);
    test_end_state();
    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
