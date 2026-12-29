#ifndef VK_DEPTH_MATH_H
#define VK_DEPTH_MATH_H

#define VK_DEPTHHACK_MIN_DEPTH 0.7f
#define VK_DEPTHHACK_MAX_DEPTH 1.0f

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

/* Reconstruct positive eye-space distance from finite Standard-Z depth in [0, 1]. */
static inline float VK_LinearizeStandardZ(float depth, float zNear, float zFar) {
    float denom = zFar - depth * (zFar - zNear);
    if (denom < 1e-6f) denom = 1e-6f;
    return (zNear * zFar) / denom;
}

/* Map NDC depth in [0, 1] into a viewport [minDepth, maxDepth] range. */
static inline float VK_MapDepthHackViewport(float zNdc, float minDepth, float maxDepth) {
    return minDepth + zNdc * (maxDepth - minDepth);
}

#endif /* VK_DEPTH_MATH_H */
