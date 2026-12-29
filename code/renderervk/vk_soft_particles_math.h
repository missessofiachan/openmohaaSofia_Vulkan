#ifndef VK_SOFT_PARTICLES_MATH_H
#define VK_SOFT_PARTICLES_MATH_H

#include <stdint.h>

#define VK_SOFT_FADE_NONE     0u
#define VK_SOFT_FADE_ALPHA    1u
#define VK_SOFT_FADE_RGB      2u
#define VK_SOFT_FADE_MULT_ONE 3u

#define VK_SOFT_PARTICLE_RANGE_MIN     4.0f
#define VK_SOFT_PARTICLE_RANGE_MAX     128.0f
#define VK_SOFT_PARTICLE_RANGE_DEFAULT 24.0f

static inline float VK_ClampSoftParticleRange(float range) {
    if (!(range > 0.0f)) return VK_SOFT_PARTICLE_RANGE_DEFAULT;
    if (range < VK_SOFT_PARTICLE_RANGE_MIN) return VK_SOFT_PARTICLE_RANGE_MIN;
    if (range > VK_SOFT_PARTICLE_RANGE_MAX) return VK_SOFT_PARTICLE_RANGE_MAX;
    return range;
}

static inline uint32_t VK_ClassifySoftParticleBlend(unsigned int stateBits) {
    unsigned int src = stateBits & 0x0000000Fu; /* GLS_SRCBLEND_BITS */
    unsigned int dst = stateBits & 0x000000F0u; /* GLS_DSTBLEND_BITS */

    if (src == 0x00000005u && (dst == 0x00000060u || dst == 0x00000020u)) {
        /* SRC_ALPHA / (ONE_MINUS_SRC_ALPHA | ONE) */
        return VK_SOFT_FADE_ALPHA;
    }
    if ((src == 0x00000002u && (dst == 0x00000020u || dst == 0x00000040u)) ||
        (src == 0x00000001u && dst == 0x00000040u)) {
        /* ONE / (ONE | ONE_MINUS_SRC_COLOR) or ZERO / ONE_MINUS_SRC_COLOR */
        return VK_SOFT_FADE_RGB;
    }
    if (src == 0x00000003u && dst == 0x00000010u) {
        /* DST_COLOR / ZERO */
        return VK_SOFT_FADE_MULT_ONE;
    }
    return VK_SOFT_FADE_NONE;
}

static inline uint32_t VK_IsSoftParticleEligible(
    int softEnabled,
    int depthReady,
    int is2D,
    int isSky,
    int isPortalSky,
    int isDepthHack,
    int isParticleSurface,
    unsigned int stateBits)
{
    if (!softEnabled || !depthReady || is2D || isSky || isPortalSky || isDepthHack || !isParticleSurface) {
        return VK_SOFT_FADE_NONE;
    }
    /* Reject depth-test disabled, depth-writing, EQUAL passes, or polygon-offset decals */
    if ((stateBits & (0x00000800u | 0x00000100u | 0x00001000u | 0x10000000u)) != 0u) {
        return VK_SOFT_FADE_NONE;
    }
    return VK_ClassifySoftParticleBlend(stateBits);
}

static inline float VK_ComputeSoftParticleFade(float sceneLinearZ, float particleLinearZ, float fadeRange) {
    float delta = sceneLinearZ - particleLinearZ;
    float range = (fadeRange > 1e-3f) ? fadeRange : 1e-3f;
    float t;
    if (delta <= 0.0f) return 0.0f;
    t = delta / range;
    if (t >= 1.0f) return 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

#endif /* VK_SOFT_PARTICLES_MATH_H */
