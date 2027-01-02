#ifndef VK_SOFIA_TONEMAP_H
#define VK_SOFIA_TONEMAP_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"
#include <stdint.h>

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
} sofiaTonemapPC_t;

typedef struct sofiaBloomPC_s {
    float    invSrcSize[2];
    float    threshold;
    float    softKnee;
    float    filterRadius;
    float    maxLuminance;
    uint32_t flags;
    float    mipWeight;
} sofiaBloomPC_t;

typedef enum {
    SOFIA_AA_OFF  = 0,
    SOFIA_AA_FXAA = 1,
    SOFIA_AA_SMAA = 2
} sofiaAAMode_t;

typedef struct sofiaCasPC_s {
    float    invSrcSize[2];
    float    sharpness;
    uint32_t flags;
} sofiaCasPC_t;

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
    SOFIA_AO_OFF  = 0,
    SOFIA_AO_SSAO = 1,
    SOFIA_AO_GTAO = 2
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
} sofiaAoPC_t;

typedef struct sofiaAoBlurPC_s {
    float    invSrcSize[2];
    float    direction[2];
    float    depthSharpness;
    int32_t  blurRadius;
    float    pad0;
    float    pad1;
} sofiaAoBlurPC_t;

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
void     VK_SofiaTonemap_DrawImGuiTab(void);

#ifdef __cplusplus
}
#endif

#endif /* VK_SOFIA_TONEMAP_H */
