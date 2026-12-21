#include "vfx_vec3.h"
#include <string.h>
#include "vfx_3d.h"
#include "vfx_layer.h"
#include "vfx_material3d.h"
#include "rlgl.h"

#define DEG (3.14159265f / 180.0f)

typedef struct { Texture2D tex; Rectangle src; int linear; } Sprite3d;

static Texture2D layer_texture(const VfxParticles3d *c, int linear)
{
    if (c->texture[0] == '\0') return vfx_3d_white();
    if (linear && c->shader.shader[0] == '\0') return vfx_3d_texture_linear(c->texture);
    return vfx_3d_texture(c->texture);
}

static Sprite3d sprite_of(const VfxParticles3d *c, int linear)
{
    Sprite3d s;
    s.tex = layer_texture(c, linear);
    s.linear = linear;
    s.src = (Rectangle){0, 0, (float)s.tex.width, (float)s.tex.height};
    return s;
}

static unsigned char byte_of(float x)
{
    float v = x < 0 ? 0 : (x > 1 ? 1 : x);
    return (unsigned char)(v * 255.0f + 0.5f);
}

static Color vertex_of(const VfxParticles3d *c, const float *rgba, int linear)
{
    float r[3];
    for (int i = 0; i < 3; i++)
        r[i] = linear ? (c->color[i] > 0 ? rgba[i] / c->color[i] : 0) : rgba[i] / VFX_HDR_SCALE;
    return (Color){byte_of(r[0]), byte_of(r[1]), byte_of(r[2]), byte_of(rgba[3])};
}

static float axis_len(const float *m, int col)
{
    return sqrtf(m[col] * m[col] + m[col + 3] * m[col + 3] + m[col + 6] * m[col + 6]);
}

static void draw_facing(const VfxParticles3d *c, const VfxP3d *q, Camera3D cam, Sprite3d s)
{
    Matrix view = GetCameraMatrix(cam);
    Vector3 pos = {q->pos[0], q->pos[1], q->pos[2]};
    Vector3 up = c->billboard == VFX_BB_FIXED_Y ? (Vector3){0, 1, 0} : (Vector3){view.m1, view.m5, view.m9};
    Vector2 size = {c->size[0] * q->size[0] * axis_len(c->transform, 0),
                    c->size[1] * q->size[1] * axis_len(c->transform, 1)};
    Vector2 origin = {size.x / 2, size.y / 2};
    float n = sqrtf(q->vel[0] * q->vel[0] + q->vel[1] * q->vel[1] + q->vel[2] * q->vel[2]);
    if (c->align_y && n > 0) up = (Vector3){q->vel[0] / n, q->vel[1] / n, q->vel[2] / n};
    DrawBillboardPro(cam, s.tex, s.src, pos, up, size, origin, q->angle, vertex_of(c, q->rgba, s.linear));
}

static void flat_axes(const VfxParticles3d *c, const VfxP3d *q, float *ex, float *ey)
{
    if (c->align_y) {
        memcpy(ex, q->ex, sizeof q->ex);
        memcpy(ey, q->ey, sizeof q->ey);
    } else {
        const float *m = c->transform;
        float x[3] = {m[0], m[3], m[6]}, y[3] = {m[1], m[4], m[7]};
        unit3(x);
        unit3(y);
        memcpy(ex, x, sizeof x);
        memcpy(ey, y, sizeof y);
    }
}

static void draw_flat(const VfxParticles3d *c, const VfxP3d *q, Sprite3d s)
{
    static const float CANTOS[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    float ex[3], ey[3];
    float hw = c->size[0] * q->size[0] * axis_len(c->transform, 0) / 2;
    float hh = c->size[1] * q->size[1] * axis_len(c->transform, 1) / 2;
    float a = q->angle * DEG, ca = cosf(a), sa = sinf(a);
    float u0 = s.src.x / s.tex.width, u1 = (s.src.x + s.src.width) / s.tex.width;
    float v0 = s.src.y / s.tex.height, v1 = (s.src.y + s.src.height) / s.tex.height;
    float us[4] = {u0, u1, u1, u0}, vs[4] = {v1, v1, v0, v0};
    Color t = vertex_of(c, q->rgba, s.linear);
    flat_axes(c, q, ex, ey);
    rlSetTexture(s.tex.id);
    rlBegin(RL_QUADS);
    rlColor4ub(t.r, t.g, t.b, t.a);
    for (int i = 0; i < 4; i++) {
        float x = CANTOS[i][0] * hw, y = CANTOS[i][1] * hh;
        float rx = x * ca - y * sa, ry = x * sa + y * ca;
        rlTexCoord2f(us[i], vs[i]);
        rlVertex3f(q->pos[0] + ex[0] * rx + ey[0] * ry, q->pos[1] + ex[1] * rx + ey[1] * ry,
                   q->pos[2] + ex[2] * rx + ey[2] * ry);
    }
    rlEnd();
    rlSetTexture(0);
}

static void draw_particle(const VfxParticles3d *c, const VfxP3d *q, Camera3D cam, Sprite3d s)
{
    if (c->billboard == VFX_BB_NONE) draw_flat(c, q, s);
    else draw_facing(c, q, cam, s);
}

static const float *camera_up(const float *forward)
{
    static const float vertical[3] = {0, 1, 0}, polar[3] = {0, 0, -1};
    float horizontal2 = forward[0] * forward[0] + forward[2] * forward[2];
    return horizontal2 < 1e-12f ? polar : vertical;
}

static void camera_axes(Camera3D cam, float angle, int fixed_y, float cols[3][3])
{
    float f[3] = {cam.target.x - cam.position.x, cam.target.y - cam.position.y, cam.target.z - cam.position.z};
    float r[3], u[3], a = angle * DEG, ca = cosf(a), sa = sinf(a);
    if (fixed_y) {
        f[1] = 0;
        if (f[0] * f[0] + f[2] * f[2] < 1e-12f) f[2] = -1;
    }
    unit3(f);
    cross3(f, camera_up(f), r);
    unit3(r);
    cross3(r, f, u);
    for (int i = 0; i < 3; i++) {
        cols[0][i] = ca * r[i] + sa * u[i];
        cols[1][i] = -sa * r[i] + ca * u[i];
        cols[2][i] = -f[i];
    }
}

static Matrix mesh_matrix(const VfxParticles3d *c, const VfxP3d *q, Camera3D cam)
{
    float cols[3][3];
    const float *m = c->transform;
    Matrix mt = {0};
    if (c->billboard == VFX_BB_NONE) {
        for (int k = 0; k < 3; k++)
            for (int i = 0; i < 3; i++) cols[k][i] = m[3 * i + k] * q->size[k];
    } else {
        camera_axes(cam, q->angle, c->billboard == VFX_BB_FIXED_Y, cols);
        for (int k = 0; k < 3; k++)
            for (int i = 0; i < 3; i++) cols[k][i] *= axis_len(m, k) * q->size[k];
    }
    mt.m0 = cols[0][0]; mt.m1 = cols[0][1]; mt.m2 = cols[0][2];
    mt.m4 = cols[1][0]; mt.m5 = cols[1][1]; mt.m6 = cols[1][2];
    mt.m8 = cols[2][0]; mt.m9 = cols[2][1]; mt.m10 = cols[2][2];
    mt.m12 = q->pos[0]; mt.m13 = q->pos[1]; mt.m14 = q->pos[2]; mt.m15 = 1;
    return mt;
}

typedef struct { Camera3D cam; int layer, frame, linear; } DrawCtx;

static void particle_phase(Shader sh, int loc, const VfxP3d *p)
{
    if (loc < 0) return;
    float phase = p->age / p->life;
    rlDrawRenderBatchActive();
    SetShaderValue(sh, loc, &phase, SHADER_UNIFORM_FLOAT);
}

static void draw_meshes(const VfxParticles3d *c, const VfxSim3d *s, const DrawCtx *ctx, Material *mat)
{
    const Model *m = vfx_mat3d_model(c->mesh);
    if (!m) return;
    int phase = c->shader.shader[0] ? GetShaderLocation(mat->shader, "u_phase") : -1;
    for (int i = 0; i < s->count; i++) {
        particle_phase(mat->shader, phase, &s->p[i]);
        Matrix mt = mesh_matrix(c, &s->p[i], ctx->cam);
        mat->maps[MATERIAL_MAP_DIFFUSE].color = vertex_of(c, s->p[i].rgba, ctx->linear);
        for (int k = 0; k < m->meshCount; k++) DrawMesh(m->meshes[k], *mat, mt);
    }
}

static void draw_layer(const VfxParticles3d *c, const VfxSim3d *s, const DrawCtx *ctx)
{
    Sprite3d sp = sprite_of(c, ctx->linear);
    VfxMat3dCtx material_ctx = {ctx->layer, ctx->frame, ctx->linear};
    Material mat;
    if (sp.tex.id == 0 || !vfx_mat3d_begin(c, &material_ctx, &mat)) return;
    mat.maps[MATERIAL_MAP_DIFFUSE].texture = sp.tex;
    if (c->blend == VFX_BLEND_ADD) BeginBlendMode(BLEND_ADDITIVE);
    else if (ctx->linear) {
        rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE_MINUS_SRC_ALPHA,
                                  RL_FUNC_ADD, RL_FUNC_ADD);
        BeginBlendMode(BLEND_CUSTOM_SEPARATE);
    } else BeginBlendMode(BLEND_ALPHA);
    if (c->mesh[0]) {
        draw_meshes(c, s, ctx, &mat);
    } else {
        int phase = c->shader.shader[0] ? GetShaderLocation(mat.shader, "u_phase") : -1;
        for (int i = 0; i < s->count; i++) {
            particle_phase(mat.shader, phase, &s->p[i]);
            draw_particle(c, &s->p[i], ctx->cam, sp);
        }
    }
    EndBlendMode();
    vfx_mat3d_end();
}

typedef struct { int layer, prio; float dist2; } DrawKey;

static float dist2(const float *a, const float *b)
{
    float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return x * x + y * y + z * z;
}

static DrawKey key_of(const VfxEffect *e, const VfxCamera *cam, int i, int frame)
{
    const VfxLayer *l = &e->layers[i];
    int trail = l->type == VFX_LAYER_TRAIL3D;
    const float *tf = trail ? l->as.trail3d.transform : l->as.particles3d.transform;
    int prio = trail ? l->as.trail3d.priority : l->as.particles3d.priority;
    float o[3];
    vfx_p3d_origin(tf, vfx_layer_velocity(e, l), frame, o);
    return (DrawKey){i, prio, dist2(o, cam->position)};
}

static int before(DrawKey a, DrawKey b)
{
    if (a.prio != b.prio) return a.prio < b.prio;
    if (a.dist2 != b.dist2) return a.dist2 > b.dist2;
    return a.layer > b.layer;
}

static int order_of(const VfxEffect *e, const VfxCamera *cam, int frame, int *ord)
{
    DrawKey k[VFX_MAX_LAYERS];
    int n = 0;
    for (int i = 0; i < e->layer_count; i++) {
        int j;
        if (e->layers[i].type != VFX_LAYER_PARTICLES3D && e->layers[i].type != VFX_LAYER_TRAIL3D) continue;
        k[n] = key_of(e, cam, i, frame);
        for (j = n++; j > 0 && before(k[j], k[j - 1]); j--) {
            DrawKey t = k[j - 1];
            k[j - 1] = k[j];
            k[j] = t;
        }
    }
    for (int i = 0; i < n; i++) ord[i] = k[i].layer;
    return n;
}

static Camera3D camera_of(const VfxCamera *c)
{
    Vector3 pos = {c->position[0], c->position[1], c->position[2]};
    Vector3 tgt = {c->target[0], c->target[1], c->target[2]};
    float f[3] = {tgt.x - pos.x, tgt.y - pos.y, tgt.z - pos.z};
    unit3(f);
    const float *up = camera_up(f);
    return (Camera3D){pos, tgt, {up[0], up[1], up[2]}, c->fov, CAMERA_PERSPECTIVE};
}

static int valid_camera(const VfxCamera *cam)
{
    return cam->fov > 0 && cam->fov < 180 && dist2(cam->position, cam->target) >= 1e-12f;
}

static void draw_view_layer(const Vfx3dView *v, int i, DrawCtx *ctx)
{
    const VfxLayer *l = &v->effect->layers[i];
    if (!vfx_layer_live(l, ctx->frame)) return;
    if (l->type == VFX_LAYER_TRAIL3D) {
        VfxTrailView tv = {&l->as.trail3d, &v->trails[i], ctx->cam.position, ctx->frame};
        vfx_trail3d_draw(&tv, ctx->linear);
    } else if (l->start == 0 || ctx->frame > l->start) {
        ctx->layer = i;
        draw_layer(&l->as.particles3d, &v->sims[i], ctx);
    }
}

void vfx_3d_draw(const Vfx3dView *v, int frame)
{
    int ord[VFX_MAX_LAYERS], n;
    if (!v || !v->effect) return;
    const VfxCamera *cam = v->camera ? v->camera : &v->effect->camera;
    if (!valid_camera(cam)) {
        cam = &v->effect->camera;
        if (!valid_camera(cam)) return;
    }
    n = order_of(v->effect, cam, frame, ord);
    if (n == 0) return;
    DrawCtx ctx = {.cam = camera_of(cam), .frame = frame, .linear = v->effect->linear != 0};
    BeginMode3D(ctx.cam);
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    for (int k = 0; k < n; k++) draw_view_layer(v, ord[k], &ctx);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
    EndMode3D();
}
