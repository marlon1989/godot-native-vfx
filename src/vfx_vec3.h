#ifndef VFX_VEC3_H
#define VFX_VEC3_H

#include <math.h>

static inline float dot3(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

static inline void unit3(float *v)
{
    float n = sqrtf(dot3(v, v));
    if (n > 0) for (int i = 0; i < 3; i++) v[i] /= n;
}

static inline void cross3(const float *a, const float *b, float *out)
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

#endif
