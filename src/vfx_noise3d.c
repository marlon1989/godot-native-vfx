#include <math.h>
#include "vfx_noise3d.h"

#define FLR(x, i, f) (i = (int)(x), f = (float)i, (float)(i - ((x) < f)))
#define FRC(x, i, f) (i = (int)(x), f = (float)i, (x) - (float)(i - ((x) < f)))
#define G1(r) (((r) - (float)(int)(r)) * 2.0f - 1.0f)

static float interp4(const float r[16], const float delta[4])
{
    float d0 = delta[0], f0 = d0 * d0 * d0 * (10.0f + d0 * (-15.0f + d0 * 6.0f));
    float d1 = delta[1], f1 = d1 * d1 * d1 * (10.0f + d1 * (-15.0f + d1 * 6.0f));
    float d2 = delta[2], f2 = d2 * d2 * d2 * (10.0f + d2 * (-15.0f + d2 * 6.0f));
    float d3 = delta[3], f3 = d3 * d3 * d3 * (10.0f + d3 * (-15.0f + d3 * 6.0f));
    float w0 = r[0] + (r[8] - r[0]) * f3, w1 = r[1] + (r[9] - r[1]) * f3;
    float w2 = r[2] + (r[10] - r[2]) * f3, w3 = r[3] + (r[11] - r[3]) * f3;
    float w4 = r[4] + (r[12] - r[4]) * f3, w5 = r[5] + (r[13] - r[5]) * f3;
    float w6 = r[6] + (r[14] - r[6]) * f3, w7 = r[7] + (r[15] - r[7]) * f3;
    float wz0 = w0 + (w4 - w0) * f2, wz1 = w1 + (w5 - w1) * f2;
    float wz2 = w2 + (w6 - w2) * f2, wz3 = w3 + (w7 - w3) * f2;
    float y0 = wz0 + (wz2 - wz0) * f1, y1 = wz1 + (wz3 - wz1) * f1;
    return y0 + (y1 - y0) * f0;
}

static float noise4(const float in[4])
{
    static const float ox[16] = {0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1};
    static const float oy[16] = {0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1};
    static const float oz[16] = {0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1};
    static const float ow[16] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1};
    int k;
    float t, s = in[0] * -0.1666667f + in[1] * -0.1666667f + in[2] * -0.1666667f + in[3] * -0.5f;
    float c0 = in[0] + s, c1 = in[1] + s, c2 = in[2] + s;
    float c3 = in[0] * 0.5f + in[1] * 0.5f + in[2] * 0.5f + in[3] * 0.5f;
    float b0 = FLR(c0, k, t), b1 = FLR(c1, k, t), b2 = FLR(c2, k, t), b3 = FLR(c3, k, t);
    float delta[4] = {c0 - b0, c1 - b1, c2 - b2, c3 - b3}, r[16];
    for (int c = 0; c < 16; c++) {
        float x = b0 + ox[c], y = b1 + oy[c], z = b2 + oz[c], w = b3 + ow[c];
        float q0 = FRC(x * 0.143081f + y * 0.001724f + z * 0.280166f + w * 0.262771f, k, t);
        float q1 = FRC(x * 0.645401f + y * -0.047791f + z * -0.146698f + w * 0.595016f, k, t);
        float q2 = FRC(x * -0.499665f + y * -0.095734f + z * 0.425674f + w * -0.207367f, k, t);
        float q3 = FRC(x * -0.013596f + y * -0.848588f + z * 0.423736f + w * 0.17044f, k, t);
        float r0 = (q0 * q1) * 2365.952041f, r1 = (q1 * q2) * 2365.952041f;
        float r2 = (q2 * q3) * 2365.952041f, r3 = (q3 * q0) * 2365.952041f;
        r[c] = (delta[0] - ox[c]) * G1(r0) + (delta[1] - oy[c]) * G1(r1) +
               (delta[2] - oz[c]) * G1(r2) + (delta[3] - ow[c]) * G1(r3);
    }
    return interp4(r, delta);
}

static void noise3x(const float p[4], float out[3])
{
    const float k = 1.7320508f * 2048.333333f;
    float p1[4] = {p[0], p[1], p[2], p[3] + k};
    float p2[4] = {p[0], p[1], p[2], p[3] - k};
    out[0] = noise4(p);
    out[1] = noise4(p1);
    out[2] = noise4(p2);
}

static void curl3d(const float p[4], float c, float out[3])
{
    float eps = 0.001f + c, n0[3][3], n1[3][3], len;
    for (int a = 0; a < 3; a++) {
        float q0[4] = {p[0], p[1], p[2], p[3]}, q1[4] = {p[0], p[1], p[2], p[3]};
        q0[a] -= eps;
        q1[a] += eps;
        noise3x(q0, n0[a]);
        noise3x(q1, n1[a]);
    }
    out[0] = (n1[1][2] - n0[1][2]) - (n1[2][1] - n0[2][1]);
    out[1] = (n1[2][0] - n0[2][0]) - (n1[0][2] - n0[0][2]);
    out[2] = (n1[0][1] - n0[0][1]) - (n1[1][0] - n0[1][0]);
    len = sqrtf(out[0] * out[0] + out[1] * out[1] + out[2] * out[2]);
    if (len > 0.0f) for (int i = 0; i < 3; i++) out[i] /= len;
}

void vfx_noise_direction(const float p[4], float strength, float out[3])
{
    float s = strength - 1.0f, f = strength - 9.0f;
    float adj = (s > 0.0f ? s : 0.0f) * 70.0f;
    curl3d(p, adj, out);
    for (int i = 0; i < 3; i++) out[i] = 0.9f * out[i] + (out[i] - 0.9f * out[i]) * f;
}
