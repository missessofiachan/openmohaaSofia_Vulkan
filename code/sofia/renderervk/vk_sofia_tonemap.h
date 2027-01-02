#ifndef VK_SOFIA_TONEMAP_H
#define VK_SOFIA_TONEMAP_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"
#include <stdint.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct sofiaTonemapPC_s {
    uint32_t mode;
    float    exposure;
    float    whitePoint;
    float    gamma;

    float    contrast;
    float    saturation;
    float    bloomStrength;
    float    lift;

    float    tint[3];
    uint32_t flags;

    float    tonemapStrength;
    float    bloomDesat;
    float    aoStrength;
    float    aoLightProtect;

    float    ssgiStrength;
    float    ssgiLightProtect;
    float    ssgiAlbedoMod;
    float    ssgiPad;
} sofiaTonemapPC_t;

typedef struct sofiaBloomPC_s {
    float    invSrcSize[2];
    float    threshold;
    float    softKnee;
    float    filterRadius;
    float    maxLuminance;
    uint32_t flags;
    float    mipWeight;

    float    anamorphicStrength;
    float    anamorphicStretch;
    float    anamorphicVertTightness;
    float    anamorphicThresholdBoost;

    float    anamorphicTint[3];
    uint32_t mipIndex;
} sofiaBloomPC_t;

typedef enum {
    SOFIA_AA_OFF  = 0,
    SOFIA_AA_FXAA = 1,
    SOFIA_AA_SMAA = 2
} sofiaAAMode_t;

typedef enum {
    SOFIA_UPSCALER_BILINEAR  = 0,
    SOFIA_UPSCALER_FSR1_EASU = 1
} sofiaUpscalerMode_t;

typedef enum {
    SOFIA_SHARPEN_OFF  = 0,
    SOFIA_SHARPEN_CAS  = 1,
    SOFIA_SHARPEN_RCAS = 2
} sofiaSharpenMode_t;

typedef struct sofiaFsrEasuPC_s {
    float con0[4];
    float con1[4];
    float con2[4];
    float con3[4];
} sofiaFsrEasuPC_t;

static inline void VK_SofiaTonemap_FillFsrEasuConstants(
    uint32_t inW, uint32_t inH, uint32_t outW, uint32_t outH, sofiaFsrEasuPC_t *outPC)
{
    float fw = (float)(inW  > 0u ? inW  : 1u);
    float fh = (float)(inH  > 0u ? inH  : 1u);
    float ow = (float)(outW > 0u ? outW : 1u);
    float oh = (float)(outH > 0u ? outH : 1u);
    if (!outPC) return;
    outPC->con0[0] = fw / ow;
    outPC->con0[1] = fh / oh;
    outPC->con0[2] = 0.5f * (fw / ow) - 0.5f;
    outPC->con0[3] = 0.5f * (fh / oh) - 0.5f;
    outPC->con1[0] = 1.0f / fw;
    outPC->con1[1] = 1.0f / fh;
    outPC->con1[2] =  1.0f / fw;
    outPC->con1[3] = -1.0f / fh;
    outPC->con2[0] = -1.0f / fw;
    outPC->con2[1] =  2.0f / fh;
    outPC->con2[2] =  1.0f / fw;
    outPC->con2[3] =  2.0f / fh;
    outPC->con3[0] = 0.0f;
    outPC->con3[1] = 4.0f / fh;
    outPC->con3[2] = 0.0f;
    outPC->con3[3] = 0.0f;
}

typedef struct sofiaCasPC_s {
    float    invSrcSize[2];
    float    casSharpness;
    float    caStrength;

    float    caDeadzone;
    float    vignetteStrength;
    float    vignetteSmoothness;
    float    vignetteRoundness;

    float    grainStrength;
    float    grainLumaProtect;
    float    frameSeed;
    uint32_t flags;

    uint32_t sharpenMode;
    float    rcasSharpness;
    float    pad0;
    float    pad1;
} sofiaCasPC_t;

typedef struct sofiaAutoExpPC_s {
    uint32_t srcWidth;
    uint32_t srcHeight;
    float    minLogLum;
    float    invLogLumRange;

    float    deltaTime;
    float    speedUp;
    float    speedDown;
    float    lowPercent;

    float    highPercent;
    float    keyValue;
    float    minExposure;
    float    maxExposure;

    uint32_t flags;
    uint32_t pad0;
    float    pad1;
    float    pad2;
} sofiaAutoExpPC_t;

typedef struct sofiaFxaaPC_s {
    float    invSrcSize[2];
    float    edgeThreshold;
    float    edgeThresholdMin;
    float    subpixQuality;
    uint32_t flags;
    float    pad[2];
} sofiaFxaaPC_t;

typedef struct sofiaSmaaPC_s {
    float    rtMetrics[4];
    float    threshold;
    float    localContrast;
    int32_t  maxSearchSteps;
    float    cornerRounding;
    uint32_t flags;
    float    pad[3];
} sofiaSmaaPC_t;

typedef enum {
    SOFIA_AO_OFF       = 0,
    SOFIA_AO_SSAO      = 1,
    SOFIA_AO_GTAO      = 2,
    SOFIA_AO_GTAO_SSGI = 3
} sofiaAoMode_t;

typedef struct sofiaAoPC_s {
    float    invSrcSize[2];
    float    tanHalfFov[2];

    float    zNear;
    float    zFar;
    float    radius;
    float    bias;

    float    intensity;
    float    power;
    float    falloffStart;
    float    maxDistance;

    int32_t  sliceOrSampleCount;
    int32_t  stepsPerSlice;
    float    viewmodelCutoff;
    uint32_t flags;

    float    ssgiRadius;
    float    ssgiThickness;
    float    ssgiMaxBounceLum;
    float    ssgiSkyIntensity;

    float    ssgiMipBias;
    float    ssgiSaturation;
    float    ssgiPad[2];
} sofiaAoPC_t;

typedef struct sofiaSceneMipPC_s {
    float    invSrcSize[2];
    float    maxBounceLum;
    uint32_t flags;
} sofiaSceneMipPC_t;

typedef struct sofiaSsgiBlurPC_s {
    float    invSrcSize[2];
    float    direction[2];
    float    depthSharpness;
    int32_t  blurRadius;
    float    stepScale;
    float    pad;
} sofiaSsgiBlurPC_t;

typedef struct sofiaAoBlurPC_s {
    float    invSrcSize[2];
    float    direction[2];
    float    depthSharpness;
    int32_t  blurRadius;
    float    pad0;
    float    pad1;
} sofiaAoBlurPC_t;

typedef enum {
    SOFIA_SUN_AUTO     = 0,
    SOFIA_SUN_MANUAL   = 1,
    SOFIA_SUN_FIXED_UV = 2
} sofiaSunMode_t;

typedef struct sofiaAtmosphereUBO_s {
    float    camOriginAndZNear[4];
    float    camForwardAndZFar[4];
    float    camRightAndTanX[4];
    float    camUpAndTanY[4];

    float    sunDirAndAlign[4];
    float    sunScreenUVAndFade[4];

    float    fogColorAndDensity[4];
    float    sunScatterColorAndPower[4];
    float    heightParams[4];
    float    fogLimits[4];
    float    mistNoiseParams[4];

    float    godrayTintAndIntensity[4];
    uint32_t atmoFlags;
    float    pad0;
    float    pad1;
    float    pad2;

    float    shadowTintAndIntensity[4];
    float    shadowParams[4];
} sofiaAtmosphereUBO_t;

typedef enum {
    SOFIA_SHADOW_OFF          = 0,
    SOFIA_SHADOW_SSCS         = 1,
    SOFIA_SHADOW_ENTITY_ATLAS = 2,
    SOFIA_SHADOW_SUN_CSM      = 3,
    SOFIA_SHADOW_HYBRID       = 4
} sofiaShadowMode_t;

typedef struct sofiaEntityShadowTile_s {
    float lightViewProj[16];
    float worldCenterAndRadius[4];
    float atlasUvRect[4];
    float lightDirAndFade[4];
} sofiaEntityShadowTile_t;

typedef struct sofiaShadowUBO_s {
    float    csmViewProj[3][16];
    float    csmSplitsAndMaxDist[4];
    float    csmTexelSizes[4];
    float    pcssParams[4];
    float    sscsParams[4];
    float    sscsExtra[4];
    uint32_t shadowFlags;
    uint32_t activeEntityCount;
    float    pad0;
    float    pad1;
    sofiaEntityShadowTile_t tiles[16];
} sofiaShadowUBO_t;

static inline void VK_SofiaTonemap_ComputeCsmSplits(
    float zNear, float maxDist, float lambda, float outSplits[3])
{
    int i;
    float zn = (zNear > 1.0f) ? zNear : 4.0f;
    float zf = (maxDist > zn + 16.0f) ? maxDist : (zn + 2400.0f);
    for (i = 0; i < 3; i++) {
        float p = (float)(i + 1) / 3.0f;
        float logSplit = zn * powf(zf / zn, p);
        float uniSplit = zn + (zf - zn) * p;
        outSplits[i] = lambda * logSplit + (1.0f - lambda) * uniSplit;
    }
}

static inline void VK_SofiaTonemap_SmoothLightDir(
    float curDir[3], const float targetDir[3], float dt, float rate, float minElevDeg)
{
    float tx = targetDir[0], ty = targetDir[1], tz = targetDir[2];
    float tLen = sqrtf(tx * tx + ty * ty + tz * tz);
    if (tLen < 1e-4f) {
        tx = 0.35f; ty = 0.35f; tz = 0.87f;
        tLen = 1.0f;
    }
    tx /= tLen; ty /= tLen; tz /= tLen;

    float minSin = sinf(minElevDeg * (3.14159265f / 180.0f));
    if (tz < minSin) {
        float hLen = sqrtf(tx * tx + ty * ty);
        float newH = sqrtf(fmaxf(0.0f, 1.0f - minSin * minSin));
        if (hLen > 1e-4f) {
            tx *= (newH / hLen);
            ty *= (newH / hLen);
        } else {
            tx = newH; ty = 0.0f;
        }
        tz = minSin;
    }

    float alpha = 1.0f - expf(-fmaxf(dt, 0.001f) * fmaxf(rate, 0.1f));
    curDir[0] += (tx - curDir[0]) * alpha;
    curDir[1] += (ty - curDir[1]) * alpha;
    curDir[2] += (tz - curDir[2]) * alpha;
    float cLen = sqrtf(curDir[0] * curDir[0] + curDir[1] * curDir[1] + curDir[2] * curDir[2]);
    if (cLen > 1e-4f) {
        curDir[0] /= cLen; curDir[1] /= cLen; curDir[2] /= cLen;
    }
}

static inline void VK_SofiaTonemap_BuildOrthoLightVP(
    const float center[3], const float lightDir[3],
    float radius, float pullback, float zRange, uint32_t mapRes,
    float outVP[16], float *outTexelSize)
{
    float fwd[3] = { -lightDir[0], -lightDir[1], -lightDir[2] };
    float fLen = sqrtf(fwd[0]*fwd[0] + fwd[1]*fwd[1] + fwd[2]*fwd[2]);
    if (fLen < 1e-4f) { fwd[0] = 0.0f; fwd[1] = 0.0f; fwd[2] = -1.0f; }
    else { fwd[0] /= fLen; fwd[1] /= fLen; fwd[2] /= fLen; }

    float upRef[3] = { 0.0f, 0.0f, 1.0f };
    if (fabsf(fwd[2]) > 0.98f) { upRef[0] = 0.0f; upRef[1] = 1.0f; upRef[2] = 0.0f; }

    float right[3] = {
        fwd[1] * upRef[2] - fwd[2] * upRef[1],
        fwd[2] * upRef[0] - fwd[0] * upRef[2],
        fwd[0] * upRef[1] - fwd[1] * upRef[0]
    };
    float rLen = sqrtf(right[0]*right[0] + right[1]*right[1] + right[2]*right[2]);
    if (rLen > 1e-5f) { right[0] /= rLen; right[1] /= rLen; right[2] /= rLen; }

    float up[3] = {
        right[1] * fwd[2] - right[2] * fwd[1],
        right[2] * fwd[0] - right[0] * fwd[2],
        right[0] * fwd[1] - right[1] * fwd[0]
    };

    float texel = (2.0f * radius) / (float)(mapRes > 0u ? mapRes : 1024u);
    if (outTexelSize) *outTexelSize = texel;

    float cx = center[0]*right[0] + center[1]*right[1] + center[2]*right[2];
    float cy = center[0]*up[0]    + center[1]*up[1]    + center[2]*up[2];
    float cz = center[0]*fwd[0]   + center[1]*fwd[1]   + center[2]*fwd[2];
    cx = floorf(cx / texel) * texel;
    cy = floorf(cy / texel) * texel;

    float invR = 1.0f / (radius > 1.0f ? radius : 1.0f);
    float zn = -pullback;
    float zf = zn + zRange;
    float invZ = 1.0f / (zf - zn);

    /* Column-major Vulkan ortho matrix: x,y in [-1,1], z in [0,1] */
    outVP[0]  = right[0] * invR;
    outVP[1]  = -up[0]   * invR;
    outVP[2]  = fwd[0]   * invZ;
    outVP[3]  = 0.0f;

    outVP[4]  = right[1] * invR;
    outVP[5]  = -up[1]   * invR;
    outVP[6]  = fwd[1]   * invZ;
    outVP[7]  = 0.0f;

    outVP[8]  = right[2] * invR;
    outVP[9]  = -up[2]   * invR;
    outVP[10] = fwd[2]   * invZ;
    outVP[11] = 0.0f;

    outVP[12] = -cx * invR;
    outVP[13] =  cy * invR;
    outVP[14] = -(cz + zn) * invZ;
    outVP[15] = 1.0f;
}

typedef struct sofiaGodrayPC_s {
    float    sunUV[2];
    float    invQuarterSize[2];

    float    density;
    float    decay;
    float    weight;
    float    threshold;

    float    maxLuminance;
    float    radialFalloff;
    int32_t  sampleCount;
    uint32_t flags;
} sofiaGodrayPC_t;

static inline float VK_SofiaTonemap_HeightFogRayFactor(float x)
{
    return (fabsf(x) > 1e-4f) ? ((1.0f - expf(-x)) / x) : (1.0f - 0.5f * x);
}

static inline void VK_SofiaTonemap_ProjectSunToScreenUV(
    const float sunDir[3], const float camFwd[3], const float camRight[3], const float camUp[3],
    float tanX, float tanY, float outUV[2], float *outFade)
{
    float zProj = sunDir[0] * camFwd[0]   + sunDir[1] * camFwd[1]   + sunDir[2] * camFwd[2];
    float xProj = sunDir[0] * camRight[0] + sunDir[1] * camRight[1] + sunDir[2] * camRight[2];
    float yProj = sunDir[0] * camUp[0]    + sunDir[1] * camUp[1]    + sunDir[2] * camUp[2];

    float t = (zProj - (-0.10f)) / (0.35f - (-0.10f));
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    float fade = t * t * (3.0f - 2.0f * t);

    float zSafe = (zProj > 0.05f) ? zProj : 0.05f;
    float u = 0.5f + 0.5f * (xProj / (zSafe * (tanX > 0.01f ? tanX : 1.0f)));
    float v = 0.5f - 0.5f * (yProj / (zSafe * (tanY > 0.01f ? tanY : 1.0f)));
    if (u < -0.35f) u = -0.35f; else if (u > 1.35f) u = 1.35f;
    if (v < -0.35f) v = -0.35f; else if (v > 1.35f) v = 1.35f;

    if (outUV) { outUV[0] = u; outUV[1] = v; }
    if (outFade) { *outFade = fade; }
}

void     VK_SofiaTonemap_Init(void);
void     VK_SofiaTonemap_OnMapLoaded(const char *mapName);
void     VK_SofiaTonemap_GetFramePushConstants(float rGamma, sofiaTonemapPC_t *outPC);
qboolean VK_SofiaTonemap_GetBloomParams(sofiaBloomPC_t *outPC);
uint32_t VK_SofiaTonemap_GetAAMode(void);
qboolean VK_SofiaTonemap_GetCasParams(sofiaCasPC_t *outPC);
void     VK_SofiaTonemap_GetFxaaParams(sofiaFxaaPC_t *outPC);
void     VK_SofiaTonemap_GetSmaaParams(sofiaSmaaPC_t *outPC);
qboolean VK_SofiaTonemap_GetAoParams(uint32_t *outMode, qboolean *outHalfRes,
                                     sofiaAoPC_t *outAoPC, sofiaAoBlurPC_t *outBlurPC);
qboolean VK_SofiaTonemap_GetSsgiParams(sofiaSceneMipPC_t *outMipPC, sofiaSsgiBlurPC_t *outBlurPC,
                                       qboolean *outHighQualityBlur);
qboolean VK_SofiaTonemap_GetAutoExposureParams(float deltaTime, sofiaAutoExpPC_t *outPC);
void     VK_SofiaTonemap_ResetAutoExposure(void);
uint32_t VK_SofiaTonemap_GetUpscalerMode(void);
void     VK_SofiaTonemap_SetResolutionInfo(uint32_t inW, uint32_t inH, uint32_t outW, uint32_t outH, qboolean easuActive);
void     VK_SofiaTonemap_UpdateCameraState(const float origin[3], const float fwd[3], const float right[3], const float up[3],
                                           float zNear, float zFar, float tanX, float tanY, const float engineSunDir[3], float timeSec);
void     VK_SofiaTonemap_GetAtmosphereUBO(qboolean isLinearZ, sofiaAtmosphereUBO_t *outUBO);
qboolean VK_SofiaTonemap_GetGodrayParams(qboolean isLinearZ, sofiaGodrayPC_t *outPC);
qboolean VK_SofiaTonemap_IsAtmosphereActive(qboolean *outFogActive, qboolean *outGodraysActive);
qboolean VK_SofiaTonemap_ShouldSuppressBuiltInShadows(void);
uint32_t VK_SofiaTonemap_GetShadowMode(void);
qboolean VK_SofiaTonemap_GetShadowConfig(
    uint32_t *outMode, uint32_t *outCsmRes, float *outCsmMaxDist,
    qboolean *outCastWorld, qboolean *outPlayerSelf, qboolean *outDenoise,
    uint32_t *outMaxEntities, float *outEntityMaxDist, float *outMinElevDeg);
void     VK_SofiaTonemap_FillShadowUBOParams(sofiaShadowUBO_t *outUBO);
typedef struct sofiaAoCompositePC_s {
    float    aoStrength;
    float    aoLightProtect;
    float    ssgiStrength;
    float    ssgiLightProtect;

    float    ssgiAlbedoMod;
    float    viewmodelCutoff;
    uint32_t flags;
    float    zNear;
} sofiaAoCompositePC_t;

qboolean VK_SofiaTonemap_GetPreTranslucentAoParams(sofiaAoCompositePC_t *outPC);
void     VK_SofiaTonemap_SetSplitSurfCounts(int opaqueCount, int transCount);
void     VK_SofiaTonemap_DrawImGuiTab(void);

#ifdef __cplusplus
}
#endif

#endif /* VK_SOFIA_TONEMAP_H */
