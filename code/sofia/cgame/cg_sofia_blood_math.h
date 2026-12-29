#ifndef CG_SOFIA_BLOOD_MATH_H
#define CG_SOFIA_BLOOD_MATH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

static inline float CG_SofiaBlood_ClampScale(float scale)
{
    if (!(scale > 0.0f)) {
        return 1.0f;
    }
    if (scale < 0.25f) {
        return 0.25f;
    }
    if (scale > 3.0f) {
        return 3.0f;
    }
    return scale;
}

static inline float CG_SofiaBlood_ComputeMistRadius(float startSize, float endSize, float t)
{
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    return startSize + (endSize - startSize) * t;
}

static inline uint8_t CG_SofiaBlood_ComputeMistAlphaByte(float maxAlpha, float t)
{
    float inv;
    float alpha;
    int   val;

    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    inv   = 1.0f - t;
    alpha = maxAlpha * inv * inv;
    val   = (int)(alpha * 255.0f);
    if (val <= 0) {
        return 0;
    }
    if (val >= 255) {
        return 255;
    }
    return (uint8_t)val;
}

static inline float CG_SofiaBlood_ComputeGravityDrop(float dtSec)
{
    if (dtSec <= 0.0f) {
        return 0.0f;
    }
    return 45.0f * dtSec * dtSec;
}

#ifdef __cplusplus
}
#endif

#endif /* CG_SOFIA_BLOOD_MATH_H */
