/* Fase 1: flash aditivo no sprite alvo (laranja 255,140,0), intensidade linear até 0 em `frames`. */
#include "harness.h"

static const char *EFFECT =
    "{\"id\":\"f\",\"duration\":24,\"seed\":1,\"layers\":["
    "{\"type\":\"flash\",\"start\":0,\"color\":\"#ffffff\",\"intensity\":1,\"frames\":4}]}";

int main(void)
{
    if (!gpu_open("test_flash")) return SKIP_CODE;
    Texture2D sprite = LoadTexture("sprites/teste.png");
    int ok = sprite.id != 0 && vfx_load_json(EFFECT) == 0;
    if (!ok) printf("FAIL: sprite ou efeito não carregou: %s\n", vfx_last_error());

    vfx_play(1);
    /* frame 0: intensidade 1. Fonte = (255,140,0), soma com o destino (255,140,0)
     * = (510,280,0), saturado em (255,255,0). */
    ok &= same_rgb(center_pixel(sprite), (Color){255, 255, 0, 255}, "frame 0 mais claro");
    ticks(2);
    /* frame 2 de 4: intensidade 0,5 -> alfa 128; G = 140 + 140*128/255 = 210,27 -> 210. */
    ok &= same_rgb(center_pixel(sprite), (Color){255, 210, 0, 255}, "frame 2 meio caminho");
    ticks(2);
    ok &= same_rgb(center_pixel(sprite), (Color){255, 140, 0, 255}, "frame 4 de volta ao laranja");

    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
