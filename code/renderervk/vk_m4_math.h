#ifndef VK_M4_MATH_H
#define VK_M4_MATH_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

#define VK_PIPE_CACHE_MAGIC   0x564B5043u /* 'VKPC' */
#define VK_PIPE_CACHE_VERSION 3u
#define VK_PIPE_UUID_SIZE     16u
#define VK_DEPTHHACK_MIN_DEPTH 0.7f
#define VK_DEPTHHACK_MAX_DEPTH 1.0f

typedef struct vkPipelineCacheHeader_s {
    uint32_t magic;
    uint32_t version;
    uint32_t vendorID;
    uint32_t deviceID;
    uint8_t  uuid[VK_PIPE_UUID_SIZE];
    uint32_t blobSize;
    uint32_t checksum;
} vkPipelineCacheHeader_t;

static inline void VK_CalcScaledExtent(
    uint32_t swapW,
    uint32_t swapH,
    float scale,
    uint32_t maxDim,
    uint32_t *outW,
    uint32_t *outH)
{
    uint32_t cap = (maxDim > 0u && maxDim < 8192u) ? maxDim : 8192u;
    uint32_t w, h;

    if (!(scale >= 0.5f)) scale = 0.5f;
    if (scale > 2.0f) scale = 2.0f;

    w = (uint32_t)lroundf((float)swapW * scale);
    h = (uint32_t)lroundf((float)swapH * scale);

    if (w < 64u) w = 64u;
    if (h < 64u) h = 64u;
    if (w > cap) w = cap;
    if (h > cap) h = cap;

    if (outW) *outW = w;
    if (outH) *outH = h;
}

static inline uint32_t VK_FNV1a32(const uint8_t *data, size_t len) {
    uint32_t hash = 2166136261u;
    size_t i;
    for (i = 0; i < len; i++) {
        hash ^= (uint32_t)data[i];
        hash *= 16777619u;
    }
    return hash;
}

static inline void VK_BuildPipelineCacheHeader(
    vkPipelineCacheHeader_t *hdr,
    uint32_t vendorID,
    uint32_t deviceID,
    const uint8_t uuid[VK_PIPE_UUID_SIZE],
    const uint8_t *blob,
    size_t blobSize)
{
    memset(hdr, 0, sizeof(*hdr));
    hdr->magic    = VK_PIPE_CACHE_MAGIC;
    hdr->version  = VK_PIPE_CACHE_VERSION;
    hdr->vendorID = vendorID;
    hdr->deviceID = deviceID;
    if (uuid) memcpy(hdr->uuid, uuid, VK_PIPE_UUID_SIZE);
    hdr->blobSize = (uint32_t)blobSize;
    hdr->checksum = (blob && blobSize > 0) ? VK_FNV1a32(blob, blobSize) : 0u;
}

static inline int VK_ValidatePipelineCacheBlob(
    const uint8_t *fileBuf,
    size_t fileLen,
    uint32_t vendorID,
    uint32_t deviceID,
    const uint8_t uuid[VK_PIPE_UUID_SIZE],
    const uint8_t **outBlob,
    size_t *outBlobSize)
{
    vkPipelineCacheHeader_t hdr;
    const uint8_t *blob;

    if (!fileBuf || fileLen < sizeof(vkPipelineCacheHeader_t)) {
        return 0;
    }
    memcpy(&hdr, fileBuf, sizeof(hdr));
    if (hdr.magic != VK_PIPE_CACHE_MAGIC || hdr.version != VK_PIPE_CACHE_VERSION) {
        return 0;
    }
    if (hdr.vendorID != vendorID || hdr.deviceID != deviceID) {
        return 0;
    }
    if (uuid && memcmp(hdr.uuid, uuid, VK_PIPE_UUID_SIZE) != 0) {
        return 0;
    }
    if (hdr.blobSize == 0 || (size_t)hdr.blobSize != fileLen - sizeof(vkPipelineCacheHeader_t)) {
        return 0;
    }
    blob = fileBuf + sizeof(vkPipelineCacheHeader_t);
    if (VK_FNV1a32(blob, (size_t)hdr.blobSize) != hdr.checksum) {
        return 0;
    }
    if (outBlob) *outBlob = blob;
    if (outBlobSize) *outBlobSize = (size_t)hdr.blobSize;
    return 1;
}

/*
 * Build a column-major Vulkan Reversed-Z projection matrix directly from
 * frustum bounds and finite zNear / zFar.
 * Maps right-handed eye space: z_eye = -zNear -> z_ndc = 1.0,
 *                              z_eye = -zFar  -> z_ndc = 0.0.
 */
static inline void VK_BuildReversedZProjection(
    float out[16],
    float xmin,
    float xmax,
    float ymin,
    float ymax,
    float zNear,
    float zFar)
{
    float width  = xmax - xmin;
    float height = ymax - ymin;
    float depth  = zFar - zNear;

    out[0]  = 2.0f * zNear / width;
    out[4]  = 0.0f;
    out[8]  = (xmax + xmin) / width;
    out[12] = 0.0f;

    out[1]  = 0.0f;
    out[5]  = 2.0f * zNear / height;
    out[9]  = (ymax + ymin) / height;
    out[13] = 0.0f;

    out[2]  = 0.0f;
    out[6]  = 0.0f;
    out[10] = zNear / depth;
    out[14] = (zNear * zFar) / depth;

    out[3]  = 0.0f;
    out[7]  = 0.0f;
    out[11] = -1.0f;
    out[15] = 0.0f;
}

/* Reconstruct positive eye-space distance from finite Reversed-Z depth in [0, 1]. */
static inline float VK_LinearizeReversedZ(float depth, float zNear, float zFar) {
    float denom = zNear + depth * (zFar - zNear);
    if (denom < 1e-6f) denom = 1e-6f;
    return (zNear * zFar) / denom;
}

/* Map NDC depth in [0, 1] into a viewport [minDepth, maxDepth] range. */
static inline float VK_MapDepthHackViewport(float zNdc, float minDepth, float maxDepth) {
    return minDepth + zNdc * (maxDepth - minDepth);
}

#define VK_VIEWDIST_SCALE_MIN       1.0f
#define VK_VIEWDIST_SCALE_MAX       2.0f
#define VK_ZFAR_MAX_STD_DEPTH       32768.0f
#define VK_ZFAR_MAX_REVERSED_Z      65536.0f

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

static inline float VK_LinearizeStandardZ(float depth, float zNear, float zFar) {
    float denom = zFar - depth * (zFar - zNear);
    if (denom < 1e-6f) denom = 1e-6f;
    return (zNear * zFar) / denom;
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

#endif /* VK_M4_MATH_H */
