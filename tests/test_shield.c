#include <stdlib.h>
#include <string.h>
#include "harness.h"

static RenderTexture2D scene;
static int ok = 1;

static void check(int condition, const char *name)
{
    if (!condition) {
        printf("FAIL %s: %s\n", name, vfx_last_error());
        ok = 0;
    }
}

static void control(const char *name, float value)
{
    vfx_set_uniform(0, name, &value, 1);
    check(!vfx_last_error()[0], name);
}

static Image capture(int frame)
{
    vfx_seek(frame);
    BeginTextureMode(scene);
    ClearBackground(BLACK);
    vfx_draw((Texture2D){0}, WIDTH, HEIGHT);
    EndTextureMode();
    check(!vfx_last_error()[0], "desenho do escudo");
    return LoadImageFromTexture(scene.texture);
}

static int changed(Image reference, int frame, int threshold)
{
    Image next = capture(frame);
    int diff = 0;
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            Color a = GetImageColor(reference, x, y);
            Color b = GetImageColor(next, x, y);
            if (abs(a.b - b.b) > threshold) diff++;
        }
    }
    UnloadImage(next);
    return diff;
}

static void check_grid(void)
{
    control("GridIntensity", 0.6f);
    Image fixed = capture(15);
    control("GridScroll", 1);
    check(changed(fixed, 15, 5) > 500, "scroll UV");
    UnloadImage(fixed);
    control("CellIntensity", 1);
    Image ref = capture(0);
    check(changed(ref, 90, 0) == 0, "ciclo completo");
    control("HitX", 0.48f);
    int area = changed(ref, 0, 5);
    check(area > 10 && area < 600, "ativação localizada em uma célula");
    control("HitX", 0);
    check(changed(ref, 0, 0) == 0, "busca após editar");
    UnloadImage(ref);
}

static void check_wave(void)
{
    control("WaveIntensity", 1);
    control("WaveSpeed", 2);
    Image no_wave = capture(15);
    control("WaveWidth", 0.01f);
    int narrow = changed(no_wave, 15, 8);
    control("WaveWidth", 0.03f);
    int wide = changed(no_wave, 15, 8);
    check(narrow > 100 && wide > 2 * narrow, "largura independente no mesmo instante");
    control("WaveSpeed", 0);
    check(changed(no_wave, 15, 0) == 0, "velocidade zero");
    control("WaveSpeed", 2);
    control("WaveIntensity", 0);
    check(changed(no_wave, 15, 0) == 0, "intensidade zero");
    UnloadImage(no_wave);
}

int main(void)
{
    if (!gpu_open("test_shield")) return SKIP_CODE;
    const char *json =
        "{\"id\":\"s\",\"seed\":9031,\"duration\":90,\"color_space\":\"linear\","
        "\"camera\":{\"position\":[0,0,6.8],\"target\":[0,0,0],\"fov\":50},"
        "\"layers\":[{\"type\":\"particles3d\",\"amount\":1,\"life\":90,\"prewarm\":90,"
        "\"gravity\":[0,0,0],\"spread\":0,\"scale\":{\"min\":4.1,\"max\":4.1},"
        "\"draw\":{\"mesh\":\"quad\",\"size\":[1.32,1.32]},"
        "\"material\":{\"shader\":\"godot_shield\",\"blend\":\"add\",\"billboard\":\"particles\"}}]}";
    char *src = LoadFileText("shaders/godot_shield.fs");
    check(src && !vfx_load_shader("godot_shield", src) && !vfx_load_json(json), "carga");
    UnloadFileText(src);
    check(strstr(vfx_shader_uniforms_json(0), "WaveWidth") != NULL, "metadados do material");
    scene = LoadRenderTexture(WIDTH, HEIGHT);
    check_grid();
    check_wave();
    UnloadRenderTexture(scene);
    vfx_shutdown();
    CloseWindow();
    return ok ? 0 : 1;
}
