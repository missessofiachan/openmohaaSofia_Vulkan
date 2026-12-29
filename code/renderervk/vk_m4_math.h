#ifndef VK_M4_MATH_H
#define VK_M4_MATH_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

#define VK_PIPE_CACHE_MAGIC   0x564B5043u /* 'VKPC' */
#define VK_PIPE_CACHE_VERSION 2u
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

#endif /* VK_M4_MATH_H */
