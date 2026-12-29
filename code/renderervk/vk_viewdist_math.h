#ifndef VK_VIEWDIST_MATH_H
#define VK_VIEWDIST_MATH_H

#define VK_VIEWDIST_SCALE_MIN  1.0f
#define VK_VIEWDIST_SCALE_MAX  8.0f
#define VK_ZFAR_MAX_STD_DEPTH  32768.0f
#define VK_ZFAR_MAX_REVERSED_Z 65536.0f

typedef struct sofiaViewDistResult_s {
    float effectiveFogDist;
    float effectiveFogBias;
    float effectiveCullDist;
    float effectiveZFar;
} sofiaViewDistResult_t;

static inline float R_SofiaClampViewDistScale(float viewDistScale) {
    if (!(viewDistScale >= VK_VIEWDIST_SCALE_MIN)) return VK_VIEWDIST_SCALE_MIN;
    if (viewDistScale > VK_VIEWDIST_SCALE_MAX) return VK_VIEWDIST_SCALE_MAX;
    return viewDistScale;
}

static inline float R_SofiaPopInFadeScale(float viewDistScale, int popInFix) {
    if (!popInFix) return 1.0f;
    return 2.0f * R_SofiaClampViewDistScale(viewDistScale);
}

static inline int R_SofiaShouldBypassPVS(int noVisMode, int popInFix, float viewDistScale) {
    if (noVisMode > 0) return 1;
    if (noVisMode == 0) return 0;
    return (popInFix && R_SofiaClampViewDistScale(viewDistScale) >= 2.0f) ? 1 : 0;
}

static inline sofiaViewDistResult_t R_SofiaComputeViewDistances(
    float baseFarplaneDist,
    float baseFarplaneBias,
    int   baseFarplaneCull,
    float baseZFar,
    int   isSkyPortal,
    float viewDistScale,
    int   popInFix,
    int   hasReversedZ)
{
    sofiaViewDistResult_t out;
    float maxZFar = hasReversedZ ? VK_ZFAR_MAX_REVERSED_Z : VK_ZFAR_MAX_STD_DEPTH;
    float scale   = R_SofiaClampViewDistScale(viewDistScale);
    float minZFar;

    (void)baseFarplaneCull;

    /* 3D sky portals remain completely untouched */
    if (isSkyPortal) {
        out.effectiveFogDist  = baseFarplaneDist;
        out.effectiveFogBias  = baseFarplaneBias;
        out.effectiveCullDist = baseFarplaneDist;
        out.effectiveZFar     = baseZFar;
        return out;
    }

    /* Indoor / no-fog maps: never invent fog; preserve zFar within safe ceiling */
    if (!(baseFarplaneDist > 0.0f)) {
        out.effectiveFogDist  = 0.0f;
        out.effectiveFogBias  = 0.0f;
        out.effectiveCullDist = 0.0f;
        out.effectiveZFar     = (baseZFar > maxZFar) ? maxZFar : baseZFar;
        return out;
    }

    out.effectiveFogDist = baseFarplaneDist * scale;
    out.effectiveFogBias = baseFarplaneBias * scale;

    if (popInFix) {
        out.effectiveCullDist = out.effectiveFogDist * 1.20f + 256.0f;
        minZFar = out.effectiveCullDist + 256.0f;
    } else {
        out.effectiveCullDist = out.effectiveFogDist;
        minZFar = out.effectiveCullDist;
    }

    out.effectiveZFar = (baseZFar > minZFar) ? baseZFar : minZFar;
    if (out.effectiveZFar > maxZFar) {
        out.effectiveZFar = maxZFar;
    }
    return out;
}

#endif /* VK_VIEWDIST_MATH_H */
