/* Fase 1: flash aditivo no sprite alvo (laranja 255,140,0), intensidade linear até 0 em `frames`. */
#include "harness.h"

static const char *EFFECT =
    "{\"id\":\"f\",\"duration\":24,\"seed\":1,\"layers\":["
    "{\"type\":\"flash\",\"start\":0,\"color\":\"#ffffff\",\"intensity\":1,\"frames\":4}]}";

/* Sprite sintético sw x sh; x0 e y0 são o canto do palco de 640x360 calculado à mão: (640 - sw) / 2 e (360 - sh) / 2. */
struct Caso { int sw, sh, x0, y0; };
static const struct Caso CASOS[] = {{32, 32, 304, 164}, {33, 32, 303, 164}, {32, 33, 304, 163}, {33, 33, 303, 163}};

/* Dentro do sprite: quadro 0 = (200,0,0) (100 + flash de 100) e quadro 4 = (100,0,0). */
static int ok_pair(Color f0, Color f4, const char *where)
{
    if (f0.r == 200 && f0.g == 0 && f0.b == 0 && f4.r == 100 && f4.g == 0 && f4.b == 0) return 1;
    printf("FAIL %s: quadro 0 (%d,%d,%d), quadro 4 (%d,%d,%d)\n", where, f0.r, f0.g, f0.b, f4.r, f4.g, f4.b);
    return 0;
}

/* Quadro 0 (flash inteiro) contra quadro 4 (flash encerrado) no pixel (x, y): fora do sprite os dois são iguais. */
static Texture2D caso; /* sprite do caso em teste */

static int probe(int x, int y, int inside, const char *where)
{
    vfx_seek(0);
    Color f0 = pixel_at(caso, x, y);
    vfx_seek(4);
    Color f4 = pixel_at(caso, x, y);
    if (inside) return ok_pair(f0, f4, where);
    return same_rgb(f0, f4, where);
}

static int check_edges(const struct Caso *c)
{
    Image img = GenImageColor(c->sw, c->sh, (Color){100, 0, 0, 255});
    caso = LoadTextureFromImage(img);
    UnloadImage(img);
    int ok = caso.id != 0 && vfx_load_json(EFFECT) == 0;
    vfx_seek(0);
    int x1 = c->x0 + c->sw - 1, y1 = c->y0 + c->sh - 1;
    ok = ok && probe(c->x0, c->y0, 1, "canto sup. esq. dentro");
    ok = ok && probe(x1, y1, 1, "canto inf. dir. dentro");
    ok = ok && probe(x1, c->y0, 1, "canto sup. dir. dentro");
    ok = ok && probe(c->x0, y1, 1, "canto inf. esq. dentro");
    ok = ok && probe(c->x0 - 1, c->y0 + 1, 0, "borda esquerda fora");
    ok = ok && probe(x1 + 1, c->y0 + 1, 0, "borda direita fora");
    ok = ok && probe(c->x0 + 1, c->y0 - 1, 0, "borda superior fora");
    ok = ok && probe(c->x0 + 1, y1 + 1, 0, "borda inferior fora");
    UnloadTexture(caso);
    return ok;
}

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
    for (size_t i = 0; i < sizeof CASOS / sizeof CASOS[0]; i++) ok &= check_edges(&CASOS[i]);

    UnloadTexture(sprite);
    CloseWindow();
    return ok ? 0 : 1;
}
