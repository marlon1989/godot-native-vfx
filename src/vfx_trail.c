/* Rastro: fita que segue um ponto. Sem estado nem seed: cada quadro recalcula as posições passadas pela fórmula de
 * vfx_trail_point, então o mesmo quadro dá sempre a mesma fita. Desenho com rlgl (cor por vértice). */
#include <math.h>
#include "vfx_particles.h"
#include "vfx_trail.h"
#include "rlgl.h" /* depois do raylib.h: os dois definem Matrix */

#define TRAIL_EPS 1e-6f

/* Vértice da fita: posição em px (já com o centro), coordenadas da textura e cor do gradiente. */
typedef struct { Vector2 p; float u, v; VfxColor c; } TrailVertex;

/* Pontos da fita são os quadros first .. first + n - 1; o último é a cabeça. */
typedef struct { const VfxTrail *t; Vector2 center; int first, n; } Ribbon;

Vector2 vfx_trail_point(const VfxTrail *t, int elapsed)
{
    float s = (float)elapsed / VFX_FPS;
    return (Vector2){t->vx * s, t->vy * s + 0.5f * t->gravity * s * s};
}

Vector2 vfx_trail_normal(Vector2 a, Vector2 b)
{
    float dx = b.x - a.x, dy = b.y - a.y, len = sqrtf(dx * dx + dy * dy);
    if (len < TRAIL_EPS) return (Vector2){0, 0};
    return (Vector2){-dy / len, dx / len};
}

/* Cor na fração s da fita (0 cabeça, 1 cauda): amostra do gradiente, ou branco sem ele. */
static VfxColor color_at(const VfxGradient *g, float s)
{
    if (!g->has_gradient) return (VfxColor){255, 255, 255, 255};
    return g->samples[vfx_curve_index(s)];
}

/* Os dois vértices (borda esquerda e direita) do ponto i da fita; n >= 2. Largura 0 na cauda, cheia na cabeça. */
static void ribbon_point(const Ribbon *r, int i, TrailVertex out[2])
{
    int last = r->n - 1;
    int before = i > 0 ? i - 1 : 0, after = i < last ? i + 1 : last;
    Vector2 p = vfx_trail_point(r->t, r->first + i);
    Vector2 nrm = vfx_trail_normal(vfx_trail_point(r->t, r->first + before), vfx_trail_point(r->t, r->first + after));
    float s = (float)(last - i) / last, half = r->t->width * (float)i / last / 2;
    Vector2 left = {r->center.x + p.x + nrm.x * half, r->center.y + p.y + nrm.y * half};
    Vector2 right = {r->center.x + p.x - nrm.x * half, r->center.y + p.y - nrm.y * half};
    VfxColor c = color_at(&r->t->gradient, s);
    out[0] = (TrailVertex){left, s, 0, c};
    out[1] = (TrailVertex){right, s, 1, c};
}

static void emit(const TrailVertex *q)
{
    rlTexCoord2f(q->u, q->v);
    rlColor4ub(q->c.r, q->c.g, q->c.b, q->c.a);
    rlVertex2f(q->p.x, q->p.y);
}

/* Faixa entre o ponto anterior a e o seguinte b: dois triângulos. */
static void band(const TrailVertex a[2], const TrailVertex b[2])
{
    emit(&a[0]); emit(&a[1]); emit(&b[0]);
    emit(&a[1]); emit(&b[1]); emit(&b[0]);
}

/* Os triângulos da fita têm o sentido que a direção do movimento dá: sem culling de faces traseiras
 * (ligado por padrão no raylib) ela aparece nos dois sentidos. O que já está na fila sai antes, com o culling antigo.
 * Sem textura (id 0), rlSetTexture usa a 1x1 branca padrão do rlgl. */
static void ribbon_triangles(const Ribbon *r, Texture2D tex)
{
    TrailVertex prev[2], cur[2];
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    rlSetTexture(tex.id);
    rlBegin(RL_TRIANGLES);
    ribbon_point(r, 0, prev);
    for (int i = 1; i < r->n; i++) {
        ribbon_point(r, i, cur);
        band(prev, cur);
        prev[0] = cur[0];
        prev[1] = cur[1];
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}

void vfx_trail_draw(const VfxTrail *t, int elapsed, Vector2 center, Texture2D tex)
{
    int first = elapsed - t->duration > 0 ? elapsed - t->duration : 0;
    Ribbon r = {t, {center.x + t->x, center.y + t->y}, first, elapsed - first + 1};
    if (r.n < 2) return;
    ribbon_triangles(&r, tex);
}
