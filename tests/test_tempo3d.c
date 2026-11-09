/* O tempo dos shaders 3D (u_time) é o do efeito, como o TIME global do Godot, e não o da camada: no AoE01 o
 * ShockwaveRings começa no quadro 33 e a rolagem do MainTex (Speed 1,5) ficava 0,825 de v atrás do Godot.
 * Oráculo à mão: MainTex = listras 4x1 (255 em u < 0,5, 0 depois), Mask branca, Speed (0,5; 0), camada com start 60.
 * O ponto x = -0,5 do quad 2x2 tem u = 0,25. Quadro 61 (o 60 é o start e não desenha, Lote A1): u_time = 61/60 s,
 * u ≈ 0,758, listra escura (com o tempo da camada seria 1/60 s e u ≈ 0,258, clara). Quadro 120: u_time = 2 s, u = 1,25, repete para 0,25, clara (com o tempo da camada
 * seria 1 s, escura). Os dois quadros invertem, então "nada desenhado" não passa. O quadro 120 depende do wrap REPEAT
 * padrão do raylib nas texturas de arquivo (u = 1,25 volta a 0,25). */
#include <stdio.h>
#include "harness.h"

#define PNG_LISTRAS "sprites/teste_t3d_listras.png"
#define PNG_BRANCO "sprites/teste_t3d_branco.png"

static void criar_texturas(void)
{
    Image l = GenImageColor(4, 1, BLACK), b = GenImageColor(1, 1, WHITE);
    ImageDrawPixel(&l, 0, 0, WHITE);
    ImageDrawPixel(&l, 1, 0, WHITE);
    ExportImage(l, PNG_LISTRAS);
    ExportImage(b, PNG_BRANCO);
    UnloadImage(l);
    UnloadImage(b);
}

static int carregar_shader(void)
{
    char *t = LoadFileText("shaders/godot_scroll.fs");
    int ok = t && vfx_load_shader("godot_scroll", t) == 0;
    UnloadFileText(t);
    return ok;
}

/* Cor do pixel do ponto x = -0,5 no quadro q, sobre preto (câmera padrão do vfx). */
static Color ponto(int q)
{
    Camera3D cam = {{0, 2, 6}, {0, -0.5f, 0}, {0, 1, 0}, 50, CAMERA_PERSPECTIVE};
    Vector2 p = GetWorldToScreenEx((Vector3){-0.5f, 0, 0}, cam, WIDTH, HEIGHT);
    RenderTexture2D rt = LoadRenderTexture(WIDTH, HEIGHT);
    vfx_seek(q);
    BeginTextureMode(rt);
    ClearBackground(BLACK);
    vfx_draw(rt.texture, WIDTH, HEIGHT);
    EndTextureMode();
    Image img = LoadImageFromTexture(rt.texture);
    Color c = GetImageColor(img, (int)p.x, HEIGHT - 1 - (int)p.y);
    UnloadImage(img);
    UnloadRenderTexture(rt);
    return c;
}

int main(void)
{
    if (!gpu_open("test_tempo3d")) return SKIP_CODE;
    criar_texturas();
    int ok = carregar_shader() &&
             vfx_load_json("{\"id\":\"t\",\"duration\":200,\"seed\":1,\"layers\":[{\"type\":\"particles3d\",\"start\":60,"
                           "\"life\":90,\"amount\":1,\"gravity\":[0,0,0],\"speed\":{\"min\":0,\"max\":0},\"draw\":{\"mesh\":"
                           "\"quad\",\"size\":[2,2]},\"material\":{\"shader\":\"godot_scroll\",\"uniforms\":{\"MainTex\":"
                           "\"teste_t3d_listras.png\",\"Mask\":\"teste_t3d_branco.png\",\"Speed\":[0.5,0]}}}]}") == 0;
    if (!ok) printf("FAIL carga: %s\n", vfx_last_error());
    Color q61 = ponto(61), q120 = ponto(120);
    printf("medido: quadro 61 r=%d, quadro 120 r=%d\n", q61.r, q120.r);
    if (q61.r > 30) { printf("FAIL quadro 61: u_time = 61/60 s do efeito dá listra escura\n"); ok = 0; }
    if (q120.r < 225) { printf("FAIL quadro 120: u_time = 2 s do efeito dá listra clara\n"); ok = 0; }
    vfx_load_json("{\"id\":\"vazio\",\"duration\":1,\"seed\":1,\"layers\":[]}");
    remove(PNG_LISTRAS);
    remove(PNG_BRANCO);
    CloseWindow();
    return ok ? 0 : 1;
}
