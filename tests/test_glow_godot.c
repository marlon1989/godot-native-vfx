#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "harness.h"
#include "rlgl.h"
#include "vfx_shader.h"

#define REF "tests/fixtures/6h2/glow_ref.txt"
#define MAXREF 512
#define NLV 7
#define TOL_SRGB 2.5
#define TOL_LIN 3.0

typedef struct { char caso[24]; int soma, x, y; float v[3]; double total; } Linha;
static Linha ref[MAXREF];
static int nref;
static float chao[WIDTH * HEIGHT * 3];
static unsigned short meia[641 * 361 * 4];

enum { CE_UNIF, CE_DISCO, CE_IMP, CE_HALF, CE_CANTO_T, CE_CANTO_B, CE_BLOCO };
typedef struct {
    const char *nome;
    int cena;
    float raio, cor[3];
    float thr, scale, inten;
    const double *lv;
} Caso;

static const double PADRAO[NLV] = {0, 0.8, 0.4, 0.1, 0, 0.13, 0.25};
static const double OH[NLV][NLV] = {{1, 0, 0, 0, 0, 0, 0}, {0, 1, 0, 0, 0, 0, 0}, {0, 0, 1, 0, 0, 0, 0},
                                    {0, 0, 0, 1, 0, 0, 0}, {0, 0, 0, 0, 1, 0, 0}, {0, 0, 0, 0, 0, 1, 0},
                                    {0, 0, 0, 0, 0, 0, 1}};

static const Caso CASOS[] = {
    {"U", CE_UNIF, 0, {0.25f, 0.25f, 0.25f}, 0.1f, 0.3f, 1.0f, PADRAO},
    {"D", CE_DISCO, 40, {3, 1.5f, 0.75f}, 0.5f, 1.5f, 0.25f, PADRAO},
    {"L0", CE_DISCO, 24, {4, 4, 4}, 0.5f, 1.5f, 1.0f, OH[0]},
    {"L1", CE_DISCO, 24, {4, 4, 4}, 0.5f, 1.5f, 1.0f, OH[1]},
    {"L2", CE_DISCO, 24, {4, 4, 4}, 0.5f, 1.5f, 1.0f, OH[2]},
    {"I0", CE_IMP, 0, {2000, 2000, 2000}, 0.0f, 0.001f, 1.0f, OH[0]},
    {"I1", CE_IMP, 0, {2000, 2000, 2000}, 0.0f, 0.001f, 1.0f, OH[1]},
    {"I2", CE_IMP, 0, {2000, 2000, 2000}, 0.0f, 0.001f, 1.0f, OH[2]},
    {"H3", CE_HALF, 0, {2, 2, 2}, 0.5f, 1.5f, 0.5f, OH[3]},
    {"H4", CE_HALF, 0, {2, 2, 2}, 0.5f, 1.5f, 0.5f, OH[4]},
    {"H5", CE_HALF, 0, {2, 2, 2}, 0.5f, 1.5f, 0.5f, OH[5]},
    {"H6", CE_HALF, 0, {2, 2, 2}, 0.5f, 1.5f, 0.5f, OH[6]},
    {"CAP", CE_DISCO, 30, {0, 0, 200}, 0.5f, 1.5f, 0.01f, OH[0]},
    {"E4T", CE_CANTO_T, 0, {4, 4, 4}, 0.5f, 1.5f, 0.5f, OH[4]},
    {"E4B", CE_CANTO_B, 0, {4, 4, 4}, 0.5f, 1.5f, 0.5f, OH[4]},
    {"E5T", CE_CANTO_T, 0, {4, 4, 4}, 0.5f, 1.5f, 0.5f, OH[5]},
    {"E5B", CE_CANTO_B, 0, {4, 4, 4}, 0.5f, 1.5f, 0.5f, OH[5]},
    {"DEF7", CE_DISCO, 40, {3, 1.5f, 0.75f}, 0.5f, 1.5f, 0.25f, PADRAO},
    {"T0.0625", CE_UNIF, 0, {0.0625f, 0.0625f, 0.0625f}, 0.1f, 0.3f, 0.5f, OH[1]},
    {"T0.125", CE_UNIF, 0, {0.125f, 0.125f, 0.125f}, 0.1f, 0.3f, 0.5f, OH[1]},
    {"T0.25", CE_UNIF, 0, {0.25f, 0.25f, 0.25f}, 0.1f, 0.3f, 0.5f, OH[1]},
    {"T0.375", CE_UNIF, 0, {0.375f, 0.375f, 0.375f}, 0.1f, 0.3f, 0.5f, OH[1]},
    {"T0.5", CE_UNIF, 0, {0.5f, 0.5f, 0.5f}, 0.1f, 0.3f, 0.5f, OH[1]},
    {"B8c1", CE_BLOCO, 0, {1, 1, 1}, 0.5f, 0.5f, 1.0f, OH[1]},
    {"B8c2", CE_BLOCO, 0, {2, 2, 2}, 0.5f, 0.5f, 1.0f, OH[1]},
    {"B8c4", CE_BLOCO, 0, {4, 4, 4}, 0.5f, 0.5f, 1.0f, OH[1]},
};
#define NCASOS ((int)(sizeof CASOS / sizeof CASOS[0]))

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

static int le_ref(void)
{
    char buf[256];
    int bem = 1;
    FILE *f = fopen(REF, "r");
    if (!f) return ck(0, REF " ausente");
    while (bem && fgets(buf, sizeof buf, f)) {
        Linha *l = &ref[nref];
        if (buf[0] == '#' || buf[0] == '\n') continue;
        if (nref >= MAXREF) bem = 0;
        else if (strncmp(buf, "SUM ", 4) == 0) {
            l->soma = 1;
            bem = sscanf(buf + 4, "%23s %lf", l->caso, &l->total) == 2;
        } else {
            bem = sscanf(buf, "%23s %d %d %f %f %f", l->caso, &l->x, &l->y, &l->v[0], &l->v[1], &l->v[2]) == 6;
        }
        if (bem) nref++;
    }
    fclose(f);
    return ck(bem && nref > 0, "glow_ref.txt lido sem linha mal formada");
}

static int dentro(const Caso *k, int x, int y)
{
    float dx = x + 0.5f - 320, dy = y + 0.5f - 180;
    switch (k->cena) {
    case CE_UNIF: return 1;
    case CE_DISCO: return dx * dx + dy * dy < k->raio * k->raio;
    case CE_IMP: return x == 320 && y == 180;
    case CE_HALF: return x < 320;
    case CE_CANTO_T: return y < 30 && x < 60;
    case CE_CANTO_B: return y >= 330 && x < 60;
    default: return x >= 316 && x < 324 && y >= 176 && y < 184;
    }
}

static void pinta(const Caso *k)
{
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++) {
            float *p = chao + 3 * (y * WIDTH + x);
            int d = dentro(k, x, y) || k->cena == CE_UNIF;
            for (int c = 0; c < 3; c++) p[c] = d ? k->cor[c] : 0.0f;
        }
}

static unsigned short meia_subnormal(unsigned int s, unsigned int m, int e)
{
    if (e < -10) return (unsigned short)s;
    unsigned int sig = m | 0x800000u;
    unsigned int shift = (unsigned int)(14 - e);
    unsigned int q = sig >> shift;
    unsigned int rem = sig & ((1u << shift) - 1u);
    unsigned int half = 1u << (shift - 1u);
    if (rem > half || (rem == half && (q & 1u))) q++;
    return (unsigned short)(s | q);
}

static unsigned short meia_de(float f)
{
    union { float f; unsigned int u; } x;
    unsigned int s, m;
    int e;
    x.f = f;
    s = (x.u >> 16) & 0x8000u;
    if ((x.u & 0x7fffffffu) > 0x7f800000u) return (unsigned short)(s | 0x7e00u);
    e = (int)((x.u >> 23) & 0xffu) - 127 + 15;
    m = x.u & 0x7fffffu;
    if (e >= 31) return (unsigned short)(s | 0x7c00u);
    if (e <= 0) return meia_subnormal(s, m, e);
    m += 0x0fffu + ((m >> 13) & 1u);
    if (m & 0x800000u) {
        m = 0;
        e++;
    }
    if (e >= 31) return (unsigned short)(s | 0x7c00u);
    return (unsigned short)(s | ((unsigned int)e << 10) | (m >> 13));
}

static int test_meia_subnormal(void)
{
    static const struct { unsigned int u; unsigned short want; } casos[] = {
        {0x00000000u, 0x0000u}, {0x80000000u, 0x8000u}, {0x32ffffffu, 0x0000u}, {0x33000000u, 0x0000u},
        {0x33000001u, 0x0001u}, {0xb3000000u, 0x8000u}, {0xb3000001u, 0x8001u}, {0x33800000u, 0x0001u},
        {0x33c00000u, 0x0002u}, {0x34200000u, 0x0002u}, {0x34200001u, 0x0003u}, {0x38000000u, 0x0200u},
        {0xb8000000u, 0x8200u}, {0x387fc000u, 0x03ffu}, {0x387fdfffu, 0x03ffu}, {0x387fe000u, 0x0400u},
        {0xb87fe000u, 0x8400u}, {0x38800000u, 0x0400u}, {0x3f801000u, 0x3c00u}, {0x3f803000u, 0x3c02u},
        {0x477fefffu, 0x7bffu}, {0x477ff000u, 0x7c00u}, {0x7f800000u, 0x7c00u}, {0xff800000u, 0xfc00u},
        {0x7fc00000u, 0x7e00u}
    };
    int ok = 1;
    for (size_t i = 0; i < sizeof casos / sizeof casos[0]; i++) {
        union { unsigned int u; float f; } x = {casos[i].u};
        unsigned short got = meia_de(x.f);
        if (got != casos[i].want) {
            printf("  meia_de(0x%08x): esperado 0x%04x, obtido 0x%04x\n", casos[i].u, casos[i].want, got);
            ok = 0;
        }
    }
    return ck(ok, "meia_de: limites zero, subnormal, normal e arredondamento IEEE-754");
}

static void monta(char *buf, size_t n, const Caso *k, int linear)
{
    const double *l = k->lv;
    snprintf(buf, n,
             "{\"id\":\"g\",\"duration\":60,\"seed\":1,\"layers\":[]%s,\"glow\":{\"enabled\":true,\"threshold\":%.9g,"
             "\"scale\":%.9g,\"intensity\":%.9g,\"levels\":[%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g]}}",
             linear ? ",\"color_space\":\"linear\"" : "", k->thr, k->scale, k->inten, l[0], l[1], l[2], l[3], l[4], l[5], l[6]);
}

static void sobe_meia(void)
{
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        meia[4 * i] = meia_de(chao[3 * i]);
        meia[4 * i + 1] = meia_de(chao[3 * i + 1]);
        meia[4 * i + 2] = meia_de(chao[3 * i + 2]);
        meia[4 * i + 3] = 0x3c00u;
    }
}

static Image roda_tam(int w, int h, const char *json);

static Image roda_cena(const char *json)
{
    sobe_meia();
    return roda_tam(WIDTH, HEIGHT, json);
}

static Color px(Image img, int x, int y) { return ((Color *)img.data)[(HEIGHT - 1 - y) * WIDTH + x]; }

static int mesmo_px(Image a, Image b, int x, int y)
{
    Color p = px(a, x, y), q = px(b, x, y);
    return memcmp(&p, &q, sizeof p) == 0;
}

static double l2s(double x)
{
    if (x <= 0) return 0;
    if (x >= 1) return 1;
    return x < 0.0031308 ? 12.92 * x : 1.055 * pow(x, 1 / 2.4) - 0.055;
}

static double canal(Color c, int i) { return i == 0 ? c.r : i == 1 ? c.g : c.b; }

static int confere(const Caso *k, int linear)
{
    char json[512];
    int ok = 1, n = 0;
    Image img;
    pinta(k);
    monta(json, sizeof json, k, linear);
    img = roda_cena(json);
    for (int i = 0; i < nref; i++) {
        if (ref[i].soma || strcmp(ref[i].caso, k->nome) != 0) continue;
        Color c = px(img, ref[i].x, ref[i].y);
        for (int ch = 0; ch < 3; ch++) {
            double v = ref[i].v[ch];
            double cl = v < 0 ? 0 : v > 1 ? 1 : v;
            double esperado = 255 * (linear ? l2s(cl) : cl);
            double tol = linear ? TOL_LIN : TOL_SRGB;
            if (fabs(canal(c, ch) - esperado) > tol) {
                printf("  %s%s (%d,%d) canal %d: esperado %.2f obtido %.0f\n", k->nome, linear ? " linear" : "", ref[i].x,
                       ref[i].y, ch, esperado, canal(c, ch));
                ok = 0;
            }
        }
        n++;
    }
    UnloadImage(img);
    return ok & ck(n > 0, k->nome);
}

static int acha_caso(const char *nome, Caso *out)
{
    for (int j = 0; j < NCASOS; j++)
        if (strcmp(CASOS[j].nome, nome) == 0) {
            *out = CASOS[j];
            return 1;
        }
    return 0;
}

static int test_soma(void)
{
    int ok = 1, n = 0;
    for (int i = 0; i < nref; i++) {
        char json[512];
        Caso k;
        Image img;
        double got = 0;
        if (!ref[i].soma) continue;
        if (!acha_caso(ref[i].caso, &k)) return ck(0, "SUM de caso conhecido");
        pinta(&k);
        monta(json, sizeof json, &k, 0);
        img = roda_cena(json);
        for (int y = 0; y < HEIGHT; y++)
            for (int x = 0; x < WIDTH; x++) {
                Color c = px(img, x, y);
                if (x >= 316 && x < 324 && y >= 176 && y < 184) continue;
                got += (c.r + c.g + c.b) / 255.0;
            }
        UnloadImage(img);
        if (fabs(got - ref[i].total) > 0.05 * fabs(ref[i].total)) {
            printf("  SUM %s: esperado %.4f obtido %.4f\n", ref[i].caso, ref[i].total, got);
            ok = 0;
        }
        n++;
    }
    return ok & ck(n == 3, "três SUM (B8c1, B8c2, B8c4) conferidos");
}

static int test_nan(void)
{
    Caso k = {"N1", CE_UNIF, 0, {0.6f, 0.6f, 0.6f}, 0.5f, 0.5f, 1.0f, OH[1]};
    char json[512];
    Image a, b;
    int ok = 1, iguais = 1;
    monta(json, sizeof json, &k, 0);
    pinta(&k);
    chao[3 * (180 * WIDTH + 320)] = chao[3 * (180 * WIDTH + 320) + 1] = chao[3 * (180 * WIDTH + 320) + 2] = NAN;
    a = roda_cena(json);
    pinta(&k);
    chao[3 * (180 * WIDTH + 320)] = chao[3 * (180 * WIDTH + 320) + 1] = chao[3 * (180 * WIDTH + 320) + 2] = 0.0f;
    b = roda_cena(json);
    for (int y = 0; y < HEIGHT && iguais; y++)
        for (int x = 0; x < WIDTH && iguais; x++)
            iguais = (x == 320 && y == 180) || mesmo_px(a, b, x, y);
    ok &= ck(iguais, "NaN na cena: imagem idêntica à com 0 nesse pixel (o próprio pixel do NaN fica fora)");
    ok &= ck(px(a, 330, 180).r > 153, "não vácuo: o glow cobre a região (fundo 0,6)");
    UnloadImage(a);
    UnloadImage(b);
    return ok;
}

static int test_inf(void)
{
    Caso k = {"N2", CE_BLOCO, 0, {4, 4, 4}, 0.5f, 0.5f, 1.0f, OH[1]};
    char json[512];
    Image a, b;
    int ok = 1, iguais = 1;
    monta(json, sizeof json, &k, 0);
    pinta(&k);
    chao[3 * (100 * WIDTH + 100)] = chao[3 * (100 * WIDTH + 100) + 1] = chao[3 * (100 * WIDTH + 100) + 2] = INFINITY;
    a = roda_cena(json);
    pinta(&k);
    chao[3 * (100 * WIDTH + 100)] = chao[3 * (100 * WIDTH + 100) + 1] = chao[3 * (100 * WIDTH + 100) + 2] = 65504.0f;
    b = roda_cena(json);
    for (int y = 0; y < HEIGHT && iguais; y++)
        for (int x = 0; x < WIDTH && iguais; x++)
            iguais = mesmo_px(a, b, x, y);
    ok &= ck(iguais, "Inf na cena == 65504: imagem inteira igual");
    ok &= ck(px(a, 324, 180).r > 0, "não vácuo: o bloco vizinho do Inf tem halo");
    UnloadImage(a);
    UnloadImage(b);
    return ok;
}

#define S1_FONTE "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\nvoid main() { finalColor = vec4(1.0); }\n"
static int test_s1(void)
{
    char nome[16], err[VFX_ERR_LEN], json[512];
    Image img;
    int ok = 1;
    ok &= ck(vfx_shader_store("__vfx_s1_a", S1_FONTE, err, sizeof err) == 0, "slot interno de teste a");
    ok &= ck(vfx_shader_store("__vfx_s1_b", S1_FONTE, err, sizeof err) == 0, "slot interno de teste b");
    for (int i = 0; i < VFX_MAX_LAYERS; i++) {
        snprintf(nome, sizeof nome, "u%d", i);
        ok &= ck(vfx_load_shader(nome, S1_FONTE) == 0, "shader do usuário carregado na tabela cheia");
    }
    pinta(&CASOS[0]);
    monta(json, sizeof json, &CASOS[0], 0);
    img = roda_cena(json);
    ok &= ck(vfx_last_error()[0] == '\0', "vfx_last_error() vazio com 32 shaders do usuário e o glow");
    ok &= ck(px(img, 320, 180).r > 100, "glow desenha com a tabela cheia (U: 117 com glow, 64 sem)");
    UnloadImage(img);
    return ok;
}

static int iguais_imagens(Image a, Image b)
{
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            if (!mesmo_px(a, b, x, y)) return 0;
    return 1;
}

static int test_g3(void)
{
    static const double A[NLV] = {0, 0, 0, 0, 0, 0, 0.005};
    static const double B[NLV] = {0, 0.005, 0.8, 0, 0, 0, 0};
    static const char *SEM = "{\"id\":\"g\",\"duration\":60,\"seed\":1,\"layers\":[]}";
    Caso k = {"G3", CE_UNIF, 0, {0.25f, 0.25f, 0.25f}, 0.1f, 0.3f, 100.0f, A};
    char json[512];
    Image sem, com, b;
    double L0, t, fb, s;
    int ok;
    pinta(&k);
    sem = roda_cena(SEM);
    monta(json, sizeof json, &k, 0);
    com = roda_cena(json);
    ok = ck(iguais_imagens(sem, com), "peso 0,005 abaixo de 0,01 não entra: imagem igual à sem glow");
    k.inten = 1.0f;
    k.lv = B;
    pinta(&k);
    monta(json, sizeof json, &k, 0);
    b = roda_cena(json);
    L0 = 0.9996 * 0.25 / (1 + 0.0004 * 0.25 / 12);
    t = (L0 - 0.1) / 0.3;
    fb = t * t * (3 - 2 * t);
    s = 0.005 * pow(0.9996, 1) + 0.8 * pow(0.9996, 2);
    ok &= ck(fabs(px(b, 320, 180).r - 255 * (0.25 + s * L0 * fb)) <= TOL_SRGB, "[0; 0,005; 0,8]: nível 2 soma (89,4 em 8 bits)");
    UnloadImage(sem);
    UnloadImage(com);
    UnloadImage(b);
    return ok;
}

static Color px_tam(Image img, int x, int y) { return ((Color *)img.data)[(img.height - 1 - y) * img.width + x]; }

static Image roda_tam(int w, int h, const char *json)
{
    Image in = {0};
    Texture2D t;
    RenderTexture2D scene = LoadRenderTextureEx(w, h, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    RenderTexture2D out = LoadRenderTexture(w, h);
    Image img;
    in.data = meia;
    in.width = w;
    in.height = h;
    in.mipmaps = 1;
    in.format = PIXELFORMAT_UNCOMPRESSED_R16G16B16A16;
    t = LoadTextureFromImage(in);
    BeginTextureMode(scene);
    ClearBackground(BLANK);
    rlSetBlendFactors(RL_ONE, RL_ZERO, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
    DrawTexture(t, 0, 0, WHITE);
    EndBlendMode();
    EndTextureMode();
    if (vfx_load_json(json)) printf("FAIL carga do efeito: %s\n", vfx_last_error());
    vfx_seek(0);
    vfx_post_draw(scene, out);
    img = LoadImageFromTexture(out.texture);
    UnloadTexture(t);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(out);
    return img;
}

static int topo_do(int w, int h)
{
    int m = w > h ? w : h, k = 0;
    while (m >>= 1) k++;
    if (k < 1) k = 1;
    return k - 1 < NLV - 1 ? k - 1 : NLV - 1;
}

static double esperado_tam(int w, int h)
{
    static const double W[NLV] = {0, 0.8, 0.4, 0.1, 0, 0.13, 0.25};
    int top = topo_do(w, h);
    double L0 = 0.9996 * 0.25 / (1 + 0.0004 * 0.25 / 12), t = (L0 - 0.1) / 0.3;
    double fb = t <= 0 ? 0 : t >= 1 ? 1 : t * t * (3 - 2 * t), s = 0;
    for (int i = 0; i < NLV; i++) s += W[i] * pow(0.9996, i < top ? i : top);
    return 0.25 + s * L0 * fb;
}

static int test_r1(void)
{
    static const int T[6][2] = {{640, 360}, {641, 361}, {17, 9}, {5, 3}, {1, 1}, {640, 360}};
    Caso k = {"R1", CE_UNIF, 0, {0.25f, 0.25f, 0.25f}, 0.1f, 0.3f, 1.0f, PADRAO};
    int ok = 1;
    for (int s = 0; s < 6; s++) {
        int w = T[s][0], h = T[s][1], ruins = 0;
        char json[512];
        Image img;
        double e = 255 * l2s(esperado_tam(w, h));
        for (int i = 0; i < w * h; i++) {
            meia[4 * i] = meia[4 * i + 1] = meia[4 * i + 2] = meia_de(0.25f);
            meia[4 * i + 3] = 0x3c00u;
        }
        monta(json, sizeof json, &k, 1);
        img = roda_tam(w, h, json);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                Color c = px_tam(img, x, y);
                if (fabs(c.r - e) > TOL_LIN || fabs(c.g - e) > TOL_LIN || fabs(c.b - e) > TOL_LIN) ruins++;
            }
        if (ruins) printf("  %dx%d: %d pixels fora de %.1f\n", w, h, ruins, e);
        ok &= ck(ruins == 0, "tamanho da cadeia: todos os pixels batem a fórmula à mão");
        UnloadImage(img);
    }
    return ok;
}

int main(void)
{
    int ok = test_meia_subnormal() & le_ref();
    if (!ok) return 1;
    if (!gpu_open("test_glow_godot")) return SKIP_CODE;
    ok &= test_s1();
    ok &= test_g3() & test_r1();
    for (int i = 0; i < NCASOS; i++) ok &= confere(&CASOS[i], 0) & confere(&CASOS[i], 1);
    ok &= test_soma() & test_nan() & test_inf();
    CloseWindow();
    return ok ? 0 : 1;
}
