/* Fase 6C: desenho das particles3d (quads com a câmera do efeito). Precisa de GPU: sem ela o teste sai com SKIP.
 * A projeção vem do raylib (GetWorldToScreenEx) com a câmera escrita aqui, não de vfx.c. */
#include <stdio.h>
#include <string.h>
#include "harness.h"
#include "vfx_3d.h"
#include "vfx_particles3d.h"

/* Câmera padrão do efeito, escrita à mão: position (0,2,6), target (0,-0.5,0), fov 50. */
static Camera3D camera_padrao(void) { return (Camera3D){{0, 2, 6}, {0, -0.5f, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE}; }

static Vector2 projetar(Camera3D cam, Vector3 p) { return GetWorldToScreenEx(p, cam, WIDTH, HEIGHT); }

/* Cor do pixel (x, y) (origem no canto de cima) do quadro atual, desenhado sobre fundo preto. */
static Color quadro_em(int x, int y)
{
    RenderTexture2D rt = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(rt);
    ClearBackground(BLACK);
    vfx_draw(rt.texture, WIDTH, HEIGHT);
    EndTextureMode();
    Image img = LoadImageFromTexture(rt.texture);
    Color c = GetImageColor(img, x, HEIGHT - 1 - y); /* a imagem de uma render texture vem de cabeça para baixo */
    UnloadImage(img);
    UnloadRenderTexture(rt);
    return c;
}

static int ck(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

/* Efeito de duração 40 com a câmera padrão e as camadas `camadas` (texto JSON, separadas por vírgula). */
static int load_layer(const char *camadas)
{
    char json[1200];
    snprintf(json, sizeof json, "{\"id\":\"t\",\"duration\":40,\"seed\":1,\"layers\":[%s]}", camadas);
    return vfx_load_json(json) == 0;
}

/* Efeito de duração 40 com câmera própria (texto JSON) e as camadas. */
static int load_cena(const char *camera, const char *camadas)
{
    char json[1600];
    snprintf(json, sizeof json, "{\"id\":\"t\",\"duration\":40,\"seed\":1,\"camera\":%s,\"layers\":[%s]}", camera, camadas);
    return vfx_load_json(json) == 0;
}

static const char *ORIGEM = "{\"type\":\"particles3d\",\"life\":40,\"amount\":8,\"material\":{\"blend\":\"add\"}}";
static const char *ALTO =
    "{\"type\":\"particles3d\",\"life\":40,\"transform\":[1,0,0,0,1,0,0,0,1,0,1,0],\"material\":{\"blend\":\"add\"}}";
/* Uma partícula, sem gravidade e parada, que nasce no quadro 10 e vive 20 quadros (one_shot). */
static const char *TEMPO =
    "{\"type\":\"particles3d\",\"start\":10,\"life\":20,\"amount\":1,\"one_shot\":true,\"gravity\":[0,0,0],"
    "\"speed\":{\"min\":0,\"max\":0},\"material\":{\"blend\":\"add\"}}";

/* Sem textura, identidade e blend add: branco no ponto onde (0,0,0) é projetado (quadro 0). */
static int test_origem(void)
{
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    int ok = ck(load_layer(ORIGEM), "carregar particles3d da origem");
    vfx_seek(0);
    return ok & same_rgb(quadro_em((int)o.x, (int)o.y), WHITE, "origem: branco no centro do quad");
}

/* Origem y = +1: a partícula nasce acima da origem; no ponto de (0,0,0) não há nada. */
static int test_altura(void)
{
    Vector2 acima = projetar(camera_padrao(), (Vector3){0, 1, 0}), centro = projetar(camera_padrao(), (Vector3){0, 0, 0});
    int ok = ck(load_layer(ALTO), "carregar particles3d em y = 1");
    vfx_seek(0);
    ok &= same_rgb(quadro_em((int)acima.x, (int)acima.y), WHITE, "y = 1: branco acima");
    return ok & same_rgb(quadro_em((int)centro.x, (int)centro.y), BLACK, "y = 1: nada no ponto de (0,0,0)");
}

/* A única partícula nasce no 10 e morre no 30. Lote A1: camada com start > 0 não desenha no quadro do start, como o
 * Godot 4.7.2 com o atraso do PlayParticleSystems.gd (timer + restart): medido no AoE01 em 2026-11-09, antes do A1,
 * ImpactParticles, GroundMarkDark e GroundBeamDark apareciam no 31 no Godot e no 30 no nosso, e do 31 em diante a linha
 * do tempo batia (registro no LEIAME de tests/fixtures/godot_ref).
 * Visível de start + 1 (11) até start + life (30), exclusive. Com start 0 nada muda (test_origem). */
static int test_tempo(void)
{
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    int x = (int)o.x, y = (int)o.y;
    int ok = ck(load_layer(TEMPO), "carregar particles3d com start 10 e life 20");
    vfx_seek(9);
    ok &= same_rgb(quadro_em(x, y), BLACK, "quadro 9: antes de start");
    vfx_seek(10);
    ok &= ck(vfx_layer_sim3d(0) && vfx_layer_sim3d(0)->count == 1,"quadro 10: a partícula nasce na simulação");
    ok &= same_rgb(quadro_em(x, y), BLACK, "quadro 10: o quadro do start (> 0) não desenha a idade 0");
    vfx_seek(11);
    ok &= same_rgb(quadro_em(x, y), WHITE, "quadro 11: primeiro quadro desenhado");
    vfx_seek(29);
    ok &= same_rgb(quadro_em(x, y), WHITE, "quadro 29: último quadro de vida");
    vfx_seek(30);
    return ok & same_rgb(quadro_em(x, y), BLACK, "quadro 30: a partícula morreu");
}

/* Flare01.png tem 2048 px de lado: a textura 3D carrega reduzida a 512 px, proporção mantida. */
static int test_textura_reduzida(void)
{
    Texture2D t = vfx_3d_texture("demo/Textures/Flare01.png");
    return ck(t.id != 0 && t.width == 512 && t.height == 512, "Flare01 deve carregar em 512x512");
}

/* Movimento na tira: velocidade 6 em x = 0.1 por quadro. Quadro 0 na origem, quadro 10 em x = 1, quadro 20 em x = 2.
 * A tira (sem palco, fundo transparente) mostra a partícula em cada um desses quadros e só nele. */
static int test_tira(void)
{
    const char *MOVE =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"speed\":{\"min\":6,\"max\":6},\"direction\":[1,0,0],"
        "\"spread\":0,\"gravity\":[0,0,0],\"draw\":{\"mesh\":\"quad\",\"size\":[0.2,0.2]},"
        "\"material\":{\"blend\":\"add\"}}";
    Camera3D cam = camera_padrao();
    Vector2 o = projetar(cam, (Vector3){0, 0, 0}), d1 = projetar(cam, (Vector3){1, 0, 0});
    Vector2 d2 = projetar(cam, (Vector3){2, 0, 0});
    int x0 = (int)o.x, y0 = (int)o.y, x1 = (int)d1.x, y1 = (int)d1.y, x2 = (int)d2.x, y2 = (int)d2.y, n;
    Image img;
    int ok = ck(load_layer(MOVE), "carregar partícula em movimento para a tira");
    quadro_em(0, 0); /* um vfx_draw: informa o tamanho do alvo da tira */
    n = vfx_capture_strip(10, 0);
    if (!ck(n > 0, "captura da tira")) return 0;
    img = LoadImageFromMemory(".png", vfx_strip_png(), n);
    /* Quadro k da tira ocupa as colunas de k·WIDTH a (k+1)·WIDTH. */
    ok &= same_rgb(GetImageColor(img, x0, y0), WHITE, "tira, quadro 0: branco na origem");
    ok &= ck(GetImageColor(img, x1, y1).a == 0, "tira, quadro 0: x = 1 ainda vazio");
    ok &= ck(GetImageColor(img, WIDTH + x0, y0).a == 0, "tira, quadro 10: a origem já ficou para trás");
    ok &= same_rgb(GetImageColor(img, WIDTH + x1, y1), WHITE, "tira, quadro 10: branco em x = 1");
    ok &= same_rgb(GetImageColor(img, 2 * WIDTH + x2, y2), WHITE, "tira, quadro 20: branco em x = 2");
    ok &= ck(GetImageColor(img, 2 * WIDTH + x2, y2).a > 0, "tira, quadro 20: alfa > 0");
    UnloadImage(img);
    return ok;
}

/* billboard none com a base girada 90° em x: a quad fica no chão (xz). De cima, o ponto (0.9, 0, 0.9) está nela; com
 * a base identidade a quad é vertical (xy) e esse ponto fica de fora. */
static int test_chao(void)
{
    const char *CAMERA = "{\"position\":[0,8,2],\"target\":[0,0,0],\"fov\":50}";
    const char *CHAO =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"transform\":[1,0,0,0,0,1,0,-1,0,0,0,0],\"draw\":{\"mesh\":\"quad\",\"size\":[2,2]},"
        "\"material\":{\"blend\":\"add\"}}";
    const char *VERTICAL =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"draw\":{\"mesh\":\"quad\",\"size\":[2,2]},\"material\":{\"blend\":\"add\"}}";
    Camera3D cam = {{0, 8, 2}, {0, 0, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
    Vector2 px = projetar(cam, (Vector3){0.9f, 0, 0.9f});
    int ok = ck(load_cena(CAMERA, CHAO), "carregar quad no chão");
    vfx_seek(0);
    ok &= same_rgb(quadro_em((int)px.x, (int)px.y), WHITE, "chão: (0.9, 0, 0.9) está no quad");
    ok &= ck(load_cena(CAMERA, VERTICAL), "carregar quad vertical");
    vfx_seek(0);
    return ok & same_rgb(quadro_em((int)px.x, (int)px.y), BLACK, "vertical: (0.9, 0, 0.9) fica fora do quad");
}

/* Duas camadas com a mesma partícula (cor 0.25 em blend add) somam: 64 + 64 = 128 (blend aditivo; a profundidade
 * tem o próprio teste, test_profundidade). */
static int test_soma_aditiva(void)
{
    const char *COR =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"color\":[0.25,0.25,0.25,1],\"material\":{\"blend\":\"add\"}}";
    char camadas[800];
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    snprintf(camadas, sizeof camadas, "%s,%s", COR, COR);
    int ok = ck(load_layer(camadas), "carregar duas camadas sobrepostas");
    vfx_seek(0);
    return ok & same_rgb(quadro_em((int)o.x, (int)o.y), (Color){128, 128, 128, 255}, "duas partículas somam 128");
}

/* Sem escrita de profundidade: a quad vermelha perto (priority 0, desenhada primeiro, z = 0, 3 de lado) não impede a
 * branca longe (priority 1, z = -1) de aparecer por cima. Com escrita de profundidade, a longe perderia o teste
 * (GL_LEQUAL) e o pixel ficaria vermelho. O pixel é a projeção de (0,0,-1), que está dentro da quad perto. */
static int test_profundidade(void)
{
    const char *PERTO =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"draw\":{\"mesh\":\"quad\",\"size\":[3,3]},\"color\":[1,0,0,1],\"material\":{\"priority\":0}}";
    const char *LONGE =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"transform\":[1,0,0,0,1,0,0,0,1,0,0,-1],\"color\":[1,1,1,1],\"material\":{\"priority\":1}}";
    char camadas[1000];
    Vector2 p = projetar(camera_padrao(), (Vector3){0, 0, -1});
    snprintf(camadas, sizeof camadas, "%s,%s", PERTO, LONGE);
    int ok = ck(load_layer(camadas), "carregar camadas perto e longe");
    vfx_seek(0);
    return ok & same_rgb(quadro_em((int)p.x, (int)p.y), WHITE, "longe, depois de perto: branco por cima");
}

/* Ordem por material.priority: a camada A (priority 1, branca) está antes no JSON; a B (priority 0, vermelha) deve
 * ser desenhada primeiro, e a A por cima dá branco. Na ordem do JSON daria vermelho. */
static int test_prioridade(void)
{
    const char *A =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"color\":[1,1,1,1],\"material\":{\"priority\":1}}";
    const char *B =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"color\":[1,0,0,1],\"material\":{\"priority\":0}}";
    char camadas[800];
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    snprintf(camadas, sizeof camadas, "%s,%s", A, B);
    int ok = ck(load_layer(camadas), "carregar camadas com prioridades");
    vfx_seek(0);
    return ok & same_rgb(quadro_em((int)o.x, (int)o.y), WHITE, "priority: a de priority 1 fica por cima");
}

/* No quadro 4 a fita preta vai de x=0 a x=0.4 e cruza o quad branco parado na origem. */
static int ordem_mista(int prio_trilha, int prio_particula, Color esperado)
{
    char trilha[200], particula[240], json[640];
    Vector2 p = projetar(camera_padrao(), (Vector3){0.2f, 0, 0});
    snprintf(trilha, sizeof trilha, "{\"type\":\"trail3d\",\"life\":40,\"priority\":%d,"
             "\"color_ramp\":[[0,\"#000000ff\"],[1,\"#000000ff\"]]}", prio_trilha);
    snprintf(particula, sizeof particula, "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"follow\":false,"
             "\"speed\":{\"min\":0,\"max\":0},\"gravity\":[0,0,0],\"material\":{\"blend\":\"add\",\"priority\":%d}}", prio_particula);
    int ok = 1;
    for (int trilha_primeiro = 0; trilha_primeiro <= 1; trilha_primeiro++) {
        snprintf(json, sizeof json, "{\"id\":\"t\",\"seed\":1,\"duration\":40,\"motion\":{\"velocity\":[6,0,0]},\"layers\":[%s,%s]}",
                 trilha_primeiro ? trilha : particula, trilha_primeiro ? particula : trilha);
        if (!ck(vfx_load_json(json) == 0, "carregar trilha e partícula")) return 0;
        vfx_seek(0);
        vfx_seek(4);
        ok &= same_rgb(quadro_em((int)p.x, (int)p.y), esperado,
                       trilha_primeiro ? "priority mista, trilha antes no JSON" : "priority mista, trilha depois no JSON");
    }
    return ok;
}

static int test_prioridade_mista(void)
{
    int ok = ordem_mista(0, 1, WHITE);
    return ok & ordem_mista(2, 0, BLACK);
}

/* Mesma priority, origens diferentes: a lista alfa do Godot desenha primeiro a camada mais longe da câmera (distância
 * da câmera à origem do nó). A vermelha está em z = 1 (a 5,39 da câmera) e a branca em z = 0 (a 6,32): a vermelha fica
 * por cima nas duas ordens do JSON. O pixel é a projeção de (0,0,1); o raio da câmera cruza a branca em (0,-0.4,0). */
static int test_ordem_por_distancia(void)
{
    const char *PERTO =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"transform\":[1,0,0,0,1,0,0,0,1,0,0,1],\"color\":[1,0,0,1],\"material\":{\"priority\":0}}";
    const char *LONGE =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"color\":[1,1,1,1],\"material\":{\"priority\":0}}";
    const Color VERMELHO = {255, 0, 0, 255};
    char camadas[1000];
    Vector2 p = projetar(camera_padrao(), (Vector3){0, 0, 1});
    snprintf(camadas, sizeof camadas, "%s,%s", PERTO, LONGE);
    int ok = ck(load_layer(camadas), "carregar perto antes de longe");
    vfx_seek(0);
    ok &= same_rgb(quadro_em((int)p.x, (int)p.y), VERMELHO, "mesma priority, perto antes no JSON: a de perto por cima");
    snprintf(camadas, sizeof camadas, "%s,%s", LONGE, PERTO);
    ok &= ck(load_layer(camadas), "carregar longe antes de perto");
    vfx_seek(0);
    return ok & same_rgb(quadro_em((int)p.x, (int)p.y), VERMELHO, "mesma priority, perto depois no JSON: a de perto por cima");
}

/* Mesma priority e mesma origem: o Godot percorre as instâncias na ordem inversa da criação dos nós, então a camada que
 * vem depois no JSON é desenhada primeiro. A branca vem antes, então fica por cima da vermelha. */
static int test_empate_de_prioridade(void)
{
    const char *BRANCA =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"color\":[1,1,1,1],\"material\":{\"priority\":0}}";
    const char *VERMELHA =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"color\":[1,0,0,1],\"material\":{\"priority\":0}}";
    char camadas[800];
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    snprintf(camadas, sizeof camadas, "%s,%s", BRANCA, VERMELHA);
    int ok = ck(load_layer(camadas), "carregar camadas com a mesma prioridade");
    vfx_seek(0);
    return ok & same_rgb(quadro_em((int)o.x, (int)o.y), WHITE, "mesma priority e origem: a primeira do JSON fica por cima");
}

/* Base girada 180° em y: a quad fica com a frente para trás. O material padrão (sem shader) segue material.cull, como o
 * StandardMaterial3D do Godot: com cull disabled ela aparece; com back (o padrão) some, como Flash, Shockwave e
 * ImpactMark dos prefabs Projectile Impact vistos pela câmera da cena. */
static int test_base_girada(void)
{
    const char *BASE =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"transform\":[-1,0,0,0,1,0,0,0,-1,0,0,0],\"material\":{\"blend\":\"add\"";
    char camada[400];
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    snprintf(camada, sizeof camada, "%s,\"cull\":\"disabled\"}}", BASE);
    int ok = ck(load_layer(camada), "carregar quad com base girada 180 graus em y, cull disabled");
    vfx_seek(0);
    ok &= same_rgb(quadro_em((int)o.x, (int)o.y), WHITE, "base girada 180 em y, cull disabled: a quad aparece");
    snprintf(camada, sizeof camada, "%s}}", BASE);
    ok &= ck(load_layer(camada), "carregar quad com base girada 180 graus em y, cull padrão");
    vfx_seek(0);
    return ok & same_rgb(quadro_em((int)o.x, (int)o.y), BLACK, "base girada 180 em y, cull back: a quad some");
}

/* align_y sem billboard: o y da quad segue a velocidade e, como no ParticleProcessMaterial do Godot, z = cross(x_base, y)
 * e x = cross(y, z). Com velocidade (0.6, 0, 0.8), base 0.0005·I e size [4000, 400], o eixo x é (0.8, 0, -0.6) e o ponto
 * (0.4, 0, -0.3) está nela; com cross(y, z_base) o eixo x vira (0, -1, 0) e esse ponto fica fora. */
static int test_align_y(void)
{
    const char *BASE =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":1,\"max\":1},"
        "\"direction\":[1,0,0],\"spread\":0,\"draw\":{\"mesh\":\"quad\",\"size\":[0.2,1]},\"material\":{\"blend\":\"add\"}";
    const char *OBLIQUA =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":1,\"max\":1},"
        "\"direction\":[0.6,0,0.8],\"spread\":0,\"align_y\":true,\"draw\":{\"mesh\":\"quad\",\"size\":[4000,400]},"
        "\"transform\":[0.0005,0,0, 0,0.0005,0, 0,0,0.0005, 0,0,0],"
        "\"material\":{\"blend\":\"add\",\"cull\":\"disabled\"}}"; /* z = cross(x_base, y) aponta para baixo: de costas */
    char alinhada[600], sem[600];
    Vector2 p = projetar(camera_padrao(), (Vector3){0.4f, 0, 0});
    Vector2 q = projetar(camera_padrao(), (Vector3){0.4f, 0, -0.3f});
    snprintf(alinhada, sizeof alinhada, "%s,\"align_y\":true}", BASE);
    snprintf(sem, sizeof sem, "%s}", BASE);
    int ok = ck(load_layer(alinhada), "carregar quad com align_y");
    vfx_seek(0);
    ok &= same_rgb(quadro_em((int)p.x, (int)p.y), WHITE, "align_y: quad esticada ao longo de x");
    ok &= ck(load_layer(sem), "carregar quad sem align_y");
    vfx_seek(0);
    ok &= same_rgb(quadro_em((int)p.x, (int)p.y), BLACK, "sem align_y: (0.4, 0, 0) fica fora da quad");
    ok &= ck(load_layer(OBLIQUA), "carregar quad oblíqua com align_y");
    vfx_seek(0);
    return ok & same_rgb(quadro_em((int)q.x, (int)q.y), WHITE, "align_y oblíqua: eixo x segue cross(y, cross(x_base, y))");
}

/* Tamanho com a escala da base (como o Godot): base 2·I com size [1,1] dá quad de lado 2. O ponto (0.9, 0.9, 0) está
 * nela (plana); com billboard enabled, o ponto (0.8, 0, 0) está nela. Sem escala, o lado é 1 e os dois pontos ficam
 * fora. */
static int test_tamanho_com_escala(void)
{
    const char *PLANA =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"transform\":[2,0,0,0,2,0,0,0,2,0,0,0],\"material\":{\"blend\":\"add\"}}";
    const char *VOLTADA =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"transform\":[2,0,0,0,2,0,0,0,2,0,0,0],\"material\":{\"blend\":\"add\",\"billboard\":\"enabled\"}}";
    Vector2 p = projetar(camera_padrao(), (Vector3){0.9f, 0.9f, 0});
    Vector2 q = projetar(camera_padrao(), (Vector3){0.8f, 0, 0});
    int ok = ck(load_layer(PLANA), "carregar quad plana com base 2·I");
    vfx_seek(0);
    ok &= same_rgb(quadro_em((int)p.x, (int)p.y), WHITE, "plana, base 2·I: (0.9, 0.9, 0) coberto");
    ok &= ck(load_layer(VOLTADA), "carregar billboard com base 2·I");
    vfx_seek(0);
    return ok & same_rgb(quadro_em((int)q.x, (int)q.y), WHITE, "billboard, base 2·I: (0.8, 0, 0) coberto");
}

/* Billboard de frente para a câmera, como o BILLBOARD_PARTICLES do Godot (eixos x e y da câmera): a câmera padrão olha
 * 22,6° para baixo, com y próprio u = (0, 12/13, −5/13). Quad de lado 2 na origem: o ponto −0,95·u está nela, 3 px
 * dentro da borda de baixo. Com o y do mundo no lugar de u, a quad inclina e a borda fica 3 px antes do ponto. */
static int test_billboard_de_frente(void)
{
    const char *VOLTADA =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"transform\":[2,0,0,0,2,0,0,0,2,0,0,0],\"material\":{\"blend\":\"add\",\"billboard\":\"enabled\"}}";
    Vector2 p = projetar(camera_padrao(), (Vector3){0, -0.95f * 12 / 13, 0.95f * 5 / 13});
    int ok = ck(load_layer(VOLTADA), "carregar billboard de lado 2");
    vfx_seek(0);
    return ok & same_rgb(quadro_em((int)p.x, (int)p.y), WHITE, "billboard: o y da quad é o y da câmera");
}

/* Lote A1 com duas camadas no mesmo ponto, ordem de desenho invertida pela prioridade: a vermelha (start 0) desenha
 * no quadro 1; a azul (start 1) pula o próprio start e soma no quadro 2. Pega o índice errado no laço ordenado e o
 * limite start 1. */
static int test_start_por_camada(void)
{
    const char *V =
        "{\"type\":\"particles3d\",\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"color\":[1,0,0,1],\"material\":{\"blend\":\"add\",\"priority\":1}}";
    const char *A =
        "{\"type\":\"particles3d\",\"start\":1,\"life\":40,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},"
        "\"color\":[0,0,1,1],\"material\":{\"blend\":\"add\",\"priority\":0}}";
    char camadas[1000];
    Vector2 o = projetar(camera_padrao(), (Vector3){0, 0, 0});
    int x = (int)o.x, y = (int)o.y;
    snprintf(camadas, sizeof camadas, "%s,%s", V, A);
    int ok = ck(load_layer(camadas), "carregar duas camadas com start 0 e 1");
    vfx_seek(1);
    ok &= same_rgb(quadro_em(x, y), (Color){255, 0, 0, 255}, "quadro 1: só a camada sem atraso");
    vfx_seek(2);
    return ok & same_rgb(quadro_em(x, y), (Color){255, 0, 255, 255}, "quadro 2: as duas somam");
}

int main(int argc, char **argv)
{
    if (!gpu_open("test_draw3d")) return SKIP_CODE;
    if (argc > 1) {
        int ok = argc == 2 && strcmp(argv[1], "--priority-mista") == 0 && test_prioridade_mista();
        CloseWindow();
        return ok ? 0 : 1;
    }
    int ok = test_origem();
    ok &= test_altura();
    ok &= test_tempo();
    ok &= test_textura_reduzida();
    ok &= test_tira();
    ok &= test_chao();
    ok &= test_soma_aditiva();
    ok &= test_profundidade();
    ok &= test_prioridade();
    ok &= test_prioridade_mista();
    ok &= test_base_girada();
    ok &= test_align_y();
    ok &= test_empate_de_prioridade();
    ok &= test_ordem_por_distancia();
    ok &= test_tamanho_com_escala();
    ok &= test_billboard_de_frente();
    ok &= test_start_por_camada();
    CloseWindow();
    return ok ? 0 : 1;
}
