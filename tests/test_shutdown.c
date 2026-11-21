#include "harness.h"

static const char effect[] =
    "{\"id\":\"ciclo\",\"duration\":3,\"seed\":7,\"color_space\":\"linear\","
    "\"glow\":{\"enabled\":true,\"threshold\":0.5,\"scale\":0.1,\"intensity\":0.4,\"levels\":[1,0,0,0,0,0,0]},"
    "\"layers\":[{\"type\":\"screen\",\"amplitude\":0,\"shader\":\"verde\"}]}";

static const char green_shader[] =
    "in vec2 fragTexCoord;\nout vec4 finalColor;\nuniform sampler2D texture0;\n"
    "void main(){finalColor = texture(texture0, fragTexCoord) * vec4(0,1,0,1);}\n";

static int check(int cond, const char *what)
{
    if (!cond) printf("FAIL %s\n", what);
    return cond;
}

static int load_and_capture(Color *center)
{
    if (vfx_load_json(effect)) return check(0, vfx_last_error());
    if (!check(vfx_load_shader("verde", green_shader) == 0, "carga do shader verde")) return 0;
    stage_set_target(2);
    VfxTarget view = {stage_get_target_texture(), 96, 96};
    if (!check(view.target.id != 0, "textura do palco")) return 0;
    int size = vfx_capture_strip_with(view, 3, 1);
    if (!check(size > 0 && !vfx_last_error()[0], "captura com glow e shader de tela")) return 0;
    Image img = LoadImageFromMemory(".png", vfx_strip_png(), size);
    if (!check(IsImageValid(img), "PNG da captura")) return 0;
    *center = GetImageColor(img, 48, 48);
    int ok = same_rgb(GetImageColor(img, 0, 0), (Color){0, 24, 0, 255}, "canto da captura");
    UnloadImage(img);
    return ok & check(center->r == 0 && center->g > 140 && center->b == 0, "glow no centro do sprite");
}

int main(void)
{
    Color before = {0}, after = {0};
    if (!gpu_open("test_shutdown")) return SKIP_CODE;
    int ok = load_and_capture(&before);
    vfx_play(1);
    vfx_tick();
    vfx_shutdown();
    vfx_shutdown();
    ok &= check(vfx_shader_missing("verde"), "shader retido após shutdown");
    ok &= check(vfx_strip_png() == NULL, "PNG retido após shutdown");
    vfx_tick();
    ok &= check(vfx_frame() == 0, "reprodução ativa após shutdown");
    ok &= load_and_capture(&after);
    ok &= same_rgb(after, before, "centro após recarga");
    vfx_shutdown();
    CloseWindow();
    return ok ? 0 : 1;
}
