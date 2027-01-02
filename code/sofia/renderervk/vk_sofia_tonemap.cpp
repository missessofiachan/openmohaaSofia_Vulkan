#include "vk_sofia_tonemap.h"
#include "../../renderervk/tr_local.h"

#if USE_SOFIA_IMGUI
#include "imgui.h"
#endif

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unordered_map>

static_assert(sizeof(sofiaTonemapPC_t) == 80, "sofiaTonemapPC_t must match 80-byte TonemapPC");
static_assert(sizeof(sofiaBloomPC_t) == 64, "sofiaBloomPC_t must match 64-byte BloomPC");
static_assert(sizeof(sofiaCasPC_t) == 64, "sofiaCasPC_t must match 64-byte CasLensPC");
static_assert(sizeof(sofiaFsrEasuPC_t) == 64, "sofiaFsrEasuPC_t must match 64-byte FsrEasuPC");
static_assert(sizeof(sofiaAutoExpPC_t) == 64, "sofiaAutoExpPC_t must match 64-byte AutoExposurePC");
static_assert(sizeof(sofiaFxaaPC_t) == 32, "sofiaFxaaPC_t must match 32-byte FxaaPC");
static_assert(sizeof(sofiaSmaaPC_t) == 48, "sofiaSmaaPC_t must match 48-byte SmaaPC");
static_assert(sizeof(sofiaAoPC_t) == 96, "sofiaAoPC_t must match 96-byte AoPC");
static_assert(sizeof(sofiaAoBlurPC_t) == 32, "sofiaAoBlurPC_t must match 32-byte AoBlurPC");
static_assert(sizeof(sofiaSceneMipPC_t) == 16, "sofiaSceneMipPC_t must match 16-byte SceneMipPC");
static_assert(sizeof(sofiaSsgiBlurPC_t) == 32, "sofiaSsgiBlurPC_t must match 32-byte SsgiBlurPC");
static_assert(sizeof(sofiaAtmosphereUBO_t) == 240, "sofiaAtmosphereUBO_t must match 240-byte AtmosphereUBO");
static_assert(sizeof(sofiaGodrayPC_t) == 48, "sofiaGodrayPC_t must match 48-byte GodrayPC");
static_assert(sizeof(sofiaShadowUBO_t) == 2080, "sofiaShadowUBO_t must match 2080-byte ShadowUBO");

typedef struct {
    sofiaTonemapPC_t tonemap;
    bool             bloomEnabled;
    float            bloomThreshold;
    float            bloomKnee;
    float            bloomRadius;
    float            bloomMaxLuma;
    float            bloomMipWeight;
    uint32_t         aaMode;
    sofiaFxaaPC_t    fxaa;
    sofiaSmaaPC_t    smaa;
    bool             casEnabled;
    sofiaCasPC_t     cas;
    uint32_t         aoMode;
    bool             aoHalfRes;
    float            aoRadius;
    float            aoBias;
    float            aoIntensity;
    float            aoPower;
    float            aoFalloffStart;
    float            aoMaxDistance;
    int32_t          aoSlices;
    int32_t          aoSteps;
    int32_t          aoSsaoSamples;
    float            aoViewmodelCutoff;
    int32_t          aoBlurRadius;
    float            aoDepthSharpness;
    bool             aoMultiBounce;
    bool             aoDebugView;
    bool             aoPreTranslucent;
    bool             autoExpEnabled;
    float            aeMinLogLum;
    float            aeMaxLogLum;
    float            aeSpeedUp;
    float            aeSpeedDown;
    float            aeLowPercent;
    float            aeHighPercent;
    float            aeKeyValue;
    float            aeMinExposure;
    float            aeMaxExposure;
    bool             grainColored;
    float            ssgiRadius;
    float            ssgiThickness;
    float            ssgiMaxBounceLum;
    float            ssgiSkyIntensity;
    float            ssgiMipBias;
    float            ssgiSaturation;
    int32_t          ssgiBlurRadius;
    float            ssgiDepthSharpness;
    bool             ssgiHighQualityBlur;
    bool             ssgiDebugView;
    uint32_t         upscalerMode;
    bool             rcasDenoise;
    bool             caOnHit;
    float            caHitStrength;

    /* Sun, Height Fog & God Rays */
    uint32_t         sunMode;
    float            sunAzimuthDeg;
    float            sunElevationDeg;
    float            sunFixedUV[2];
    bool             fogEnabled;
    bool             fogDebugView;
    float            fogColor[3];
    float            fogDistDensity;
    float            fogBaseHeight;
    float            fogFalloffHeight;
    float            fogHeightDensity;
    float            fogStartDist;
    float            fogMaxOpacity;
    float            skyHazeStrength;
    float            skyHazeHeight;
    float            sunScatterColor[3];
    float            sunScatterStrength;
    float            sunScatterPower;
    float            mistNoiseStrength;
    float            mistNoiseScale;
    float            mistWindSpeed;
    bool             godraysEnabled;
    bool             godrayDebugView;
    float            godrayIntensity;
    float            godrayTint[3];
    float            godrayDensity;
    float            godrayDecay;
    float            godrayWeight;
    float            godrayThreshold;
    float            godrayMaxLum;
    float            godrayRadialFalloff;
    int32_t          godraySamples;
    bool             godraySkyOnly;
    bool             godrayIgnJitter;

    /* Anamorphic Bloom Streaks */
    float            anamorphicStrength;
    float            anamorphicStretch;
    float            anamorphicVertTightness;
    float            anamorphicThresholdBoost;
    float            anamorphicTint[3];
    bool             anamorphicChromaTails;
    bool             anamorphicPureMode;

    /* Unified Slang Shadows (CSM + Entity Atlas + SSCS) */
    uint32_t         shadowMode;
    uint32_t         csmRes;
    float            csmMaxDist;
    bool             csmCastWorld;
    bool             playerSelfShadow;
    bool             pcssEnabled;
    float            pcssLightSize;
    float            pcfRadius;
    float            normalBias;
    float            depthBias;
    bool             sscsEnabled;
    float            sscsLength;
    float            sscsThickness;
    float            sscsBias;
    float            sscsStrength;
    float            sscsMaxDist;
    int32_t          sscsSteps;
    int32_t          maxShadowEntities;
    float            entityMaxDist;
    float            minLightElevDeg;
    bool             shadowDenoise;
    float            shadowIntensity;
    float            shadowLightmapProtect;
    float            shadowTint[3];
    bool             shadowDebugView;
} sofiaPostProfile_t;

static sofiaPostProfile_t SofiaTonemap_MakeVanillaDefault(void)
{
    sofiaPostProfile_t prof;
    prof.tonemap.mode            = 0u; /* VanillaClamp 1:1 baseline */
    prof.tonemap.exposure        = 0.0f;
    prof.tonemap.whitePoint      = 4.0f;
    prof.tonemap.gamma           = 1.0f;
    prof.tonemap.contrast        = 1.0f;
    prof.tonemap.saturation      = 1.0f;
    prof.tonemap.bloomStrength   = 0.08f;
    prof.tonemap.lift            = 0.0f;
    prof.tonemap.tint[0]         = 1.0f;
    prof.tonemap.tint[1]         = 1.0f;
    prof.tonemap.tint[2]         = 1.0f;
    prof.tonemap.flags           = 0x3u; /* bit 0: inputIsGamma, bit 1: IGN dither */
    prof.tonemap.tonemapStrength = 1.0f;
    prof.tonemap.bloomDesat      = 0.15f;
    prof.tonemap.aoStrength      = 1.0f;
    prof.tonemap.aoLightProtect  = 0.45f;
    prof.tonemap.ssgiStrength    = 0.65f;
    prof.tonemap.ssgiLightProtect = 0.50f;
    prof.tonemap.ssgiAlbedoMod   = 0.60f;
    prof.tonemap.ssgiPad         = 0.0f;
    prof.bloomEnabled            = false;
    prof.bloomThreshold          = 0.90f;
    prof.bloomKnee               = 0.50f;
    prof.bloomRadius             = 1.00f;
    prof.bloomMaxLuma            = 8.00f;
    prof.bloomMipWeight          = 1.00f;
    prof.aaMode                  = SOFIA_AA_OFF;
    prof.fxaa.invSrcSize[0]      = 0.0f;
    prof.fxaa.invSrcSize[1]      = 0.0f;
    prof.fxaa.edgeThreshold      = 0.125f;
    prof.fxaa.edgeThresholdMin   = 0.0625f;
    prof.fxaa.subpixQuality      = 0.75f;
    prof.fxaa.flags              = 1u;
    prof.fxaa.pad[0]             = 0.0f;
    prof.fxaa.pad[1]             = 0.0f;
    prof.smaa.rtMetrics[0]       = 0.0f;
    prof.smaa.rtMetrics[1]       = 0.0f;
    prof.smaa.rtMetrics[2]       = 0.0f;
    prof.smaa.rtMetrics[3]       = 0.0f;
    prof.smaa.threshold          = 0.10f;
    prof.smaa.localContrast      = 2.0f;
    prof.smaa.maxSearchSteps     = 16;
    prof.smaa.cornerRounding     = 0.25f;
    prof.smaa.flags              = 0u;
    prof.smaa.pad[0]             = 0.0f;
    prof.smaa.pad[1]             = 0.0f;
    prof.smaa.pad[2]             = 0.0f;
    prof.casEnabled              = false;
    prof.cas.invSrcSize[0]       = 0.0f;
    prof.cas.invSrcSize[1]       = 0.0f;
    prof.cas.casSharpness        = 0.25f;
    prof.cas.caStrength          = 0.0f;
    prof.cas.caDeadzone          = 0.45f;
    prof.cas.vignetteStrength    = 0.0f;
    prof.cas.vignetteSmoothness  = 0.55f;
    prof.cas.vignetteRoundness   = 0.50f;
    prof.cas.grainStrength       = 0.0f;
    prof.cas.grainLumaProtect    = 0.65f;
    prof.cas.frameSeed           = 0.0f;
    prof.cas.flags               = 1u;
    prof.cas.sharpenMode         = SOFIA_SHARPEN_OFF;
    prof.cas.rcasSharpness       = 0.75f;
    prof.cas.pad0                = 0.0f;
    prof.cas.pad1                = 0.0f;
    prof.aoMode                  = SOFIA_AO_OFF;
    prof.aoHalfRes               = true;
    prof.aoRadius                = 36.0f;
    prof.aoBias                  = 1.5f;
    prof.aoIntensity             = 1.15f;
    prof.aoPower                 = 1.8f;
    prof.aoFalloffStart          = 0.615f;
    prof.aoMaxDistance           = 2400.0f;
    prof.aoSlices                = 3;
    prof.aoSteps                 = 4;
    prof.aoSsaoSamples           = 16;
    prof.aoViewmodelCutoff       = 0.305f;
    prof.aoBlurRadius            = 3;
    prof.aoDepthSharpness        = 30.0f;
    prof.aoMultiBounce           = true;
    prof.aoDebugView             = false;
    prof.aoPreTranslucent        = true;
    prof.autoExpEnabled          = false;
    prof.aeMinLogLum             = -8.0f;
    prof.aeMaxLogLum             = 4.0f;
    prof.aeSpeedUp               = 3.0f;
    prof.aeSpeedDown             = 1.2f;
    prof.aeLowPercent            = 0.15f;
    prof.aeHighPercent           = 0.95f;
    prof.aeKeyValue              = 0.18f;
    prof.aeMinExposure           = 0.35f;
    prof.aeMaxExposure           = 3.0f;
    prof.grainColored            = false;
    prof.ssgiRadius              = 128.0f;
    prof.ssgiThickness           = 48.0f;
    prof.ssgiMaxBounceLum        = 3.0f;
    prof.ssgiSkyIntensity        = 0.20f;
    prof.ssgiMipBias             = 0.5f;
    prof.ssgiSaturation          = 1.15f;
    prof.ssgiBlurRadius          = 4;
    prof.ssgiDepthSharpness      = 25.0f;
    prof.ssgiHighQualityBlur     = true;
    prof.ssgiDebugView           = false;
    prof.upscalerMode            = SOFIA_UPSCALER_BILINEAR;
    prof.rcasDenoise             = true;
    prof.caOnHit                 = false;
    prof.caHitStrength           = 0.65f;

    prof.sunMode                 = SOFIA_SUN_AUTO;
    prof.sunAzimuthDeg           = 45.0f;
    prof.sunElevationDeg         = 38.0f;
    prof.sunFixedUV[0]           = 0.5f;
    prof.sunFixedUV[1]           = 0.25f;
    prof.fogEnabled              = false;
    prof.fogDebugView            = false;
    prof.fogColor[0]             = 0.58f; prof.fogColor[1] = 0.66f; prof.fogColor[2] = 0.76f;
    prof.fogDistDensity          = 0.00015f;
    prof.fogBaseHeight           = 0.0f;
    prof.fogFalloffHeight        = 256.0f;
    prof.fogHeightDensity        = 0.00080f;
    prof.fogStartDist            = 128.0f;
    prof.fogMaxOpacity           = 0.85f;
    prof.skyHazeStrength         = 0.35f;
    prof.skyHazeHeight           = 0.22f;
    prof.sunScatterColor[0]      = 1.00f; prof.sunScatterColor[1] = 0.84f; prof.sunScatterColor[2] = 0.62f;
    prof.sunScatterStrength      = 0.65f;
    prof.sunScatterPower         = 8.0f;
    prof.mistNoiseStrength       = 0.25f;
    prof.mistNoiseScale          = 0.0025f;
    prof.mistWindSpeed           = 12.0f;
    prof.godraysEnabled          = false;
    prof.godrayDebugView         = false;
    prof.godrayIntensity         = 0.75f;
    prof.godrayTint[0]           = 1.00f; prof.godrayTint[1] = 0.90f; prof.godrayTint[2] = 0.72f;
    prof.godrayDensity           = 0.85f;
    prof.godrayDecay             = 0.95f;
    prof.godrayWeight            = 0.35f;
    prof.godrayThreshold         = 0.65f;
    prof.godrayMaxLum            = 4.0f;
    prof.godrayRadialFalloff     = 0.65f;
    prof.godraySamples           = 40;
    prof.godraySkyOnly           = false;
    prof.godrayIgnJitter         = true;
    prof.anamorphicStrength      = 0.0f;
    prof.anamorphicStretch       = 3.5f;
    prof.anamorphicVertTightness = 0.45f;
    prof.anamorphicThresholdBoost = 0.35f;
    prof.anamorphicTint[0]       = 0.65f;
    prof.anamorphicTint[1]       = 0.85f;
    prof.anamorphicTint[2]       = 1.25f;
    prof.anamorphicChromaTails   = true;
    prof.anamorphicPureMode      = false;

    prof.shadowMode              = SOFIA_SHADOW_OFF;
    prof.csmRes                  = 2048u;
    prof.csmMaxDist              = 2400.0f;
    prof.csmCastWorld            = false;
    prof.playerSelfShadow        = false;
    prof.pcssEnabled             = true;
    prof.pcssLightSize           = 2.0f;
    prof.pcfRadius               = 1.5f;
    prof.normalBias              = 1.8f;
    prof.depthBias               = 0.0005f;
    prof.sscsEnabled             = true;
    prof.sscsLength              = 24.0f;
    prof.sscsThickness           = 14.0f;
    prof.sscsBias                = 0.35f;
    prof.sscsStrength            = 0.85f;
    prof.sscsMaxDist             = 900.0f;
    prof.sscsSteps               = 12;
    prof.maxShadowEntities       = 16;
    prof.entityMaxDist           = 1400.0f;
    prof.minLightElevDeg         = 35.0f;
    prof.shadowDenoise           = true;
    prof.shadowIntensity         = 0.72f;
    prof.shadowLightmapProtect   = 0.55f;
    prof.shadowTint[0]           = 0.88f;
    prof.shadowTint[1]           = 0.93f;
    prof.shadowTint[2]           = 1.00f;
    prof.shadowDebugView         = false;
    return prof;
}

static struct {
    sofiaPostProfile_t                              active;
    sofiaPostProfile_t                              globalDefault;
    std::unordered_map<std::string, sofiaPostProfile_t> perMap;
    std::string                                     currentMap;
    char                                            iniPath[MAX_OSPATH];
    bool                                            autoLoadPerMap = true;
    bool                                            bypassCompare  = false;
    bool                                            initialized    = false;
    bool                                            aeSnapReset    = true;
    uint32_t                                        inW            = 0u;
    uint32_t                                        inH            = 0u;
    uint32_t                                        outW           = 0u;
    uint32_t                                        outH           = 0u;
    bool                                            easuActive     = false;
    float                                           camOrigin[3]   = { 0.0f, 0.0f, 0.0f };
    float                                           camFwd[3]      = { 1.0f, 0.0f, 0.0f };
    float                                           camRight[3]    = { 0.0f, -1.0f, 0.0f };
    float                                           camUp[3]       = { 0.0f, 0.0f, 1.0f };
    float                                           zNear          = 4.0f;
    float                                           zFar           = 2048.0f;
    float                                           tanX           = 1.0f;
    float                                           tanY           = 1.0f;
    float                                           engineSunDir[3] = { 0.55f, 0.55f, 0.62f };
    float                                           timeSec        = 0.0f;
} s_tm;

static std::string SofiaTonemap_BaseNameLower(const char *mapName)
{
    if (!mapName || !mapName[0]) {
        return "";
    }
    const char *slash = strrchr(mapName, '/');
    const char *bslash = strrchr(mapName, '\\');
    const char *base = mapName;
    if (slash && slash + 1 > base) base = slash + 1;
    if (bslash && bslash + 1 > base) base = bslash + 1;

    std::string out;
    for (const char *p = base; *p && *p != '.'; ++p) {
        out.push_back((char)tolower((unsigned char)*p));
    }
    return out;
}

static void SofiaTonemap_WriteSection(FILE *fp, const char *name, const sofiaPostProfile_t &prof)
{
    const sofiaTonemapPC_t &p = prof.tonemap;
    fprintf(fp, "[%s]\n", name);
    fprintf(fp, "mode=%u\n", p.mode);
    fprintf(fp, "exposure=%.4f\n", p.exposure);
    fprintf(fp, "whitePoint=%.4f\n", p.whitePoint);
    fprintf(fp, "contrast=%.4f\n", p.contrast);
    fprintf(fp, "saturation=%.4f\n", p.saturation);
    fprintf(fp, "bloomStrength=%.4f\n", p.bloomStrength);
    fprintf(fp, "lift=%.4f\n", p.lift);
    fprintf(fp, "tint=%.4f %.4f %.4f\n", p.tint[0], p.tint[1], p.tint[2]);
    fprintf(fp, "flags=%u\n", p.flags);
    fprintf(fp, "tonemapStrength=%.4f\n", p.tonemapStrength);
    fprintf(fp, "bloomDesat=%.4f\n", p.bloomDesat);
    fprintf(fp, "bloomEnabled=%d\n", prof.bloomEnabled ? 1 : 0);
    fprintf(fp, "bloomThreshold=%.4f\n", prof.bloomThreshold);
    fprintf(fp, "bloomKnee=%.4f\n", prof.bloomKnee);
    fprintf(fp, "bloomRadius=%.4f\n", prof.bloomRadius);
    fprintf(fp, "bloomMaxLuma=%.4f\n", prof.bloomMaxLuma);
    fprintf(fp, "bloomMipWeight=%.4f\n", prof.bloomMipWeight);
    fprintf(fp, "aaMode=%u\n", prof.aaMode);
    fprintf(fp, "fxaaEdgeThreshold=%.4f\n", prof.fxaa.edgeThreshold);
    fprintf(fp, "fxaaEdgeThresholdMin=%.4f\n", prof.fxaa.edgeThresholdMin);
    fprintf(fp, "fxaaSubpix=%.4f\n", prof.fxaa.subpixQuality);
    fprintf(fp, "smaaThreshold=%.4f\n", prof.smaa.threshold);
    fprintf(fp, "smaaLocalContrast=%.4f\n", prof.smaa.localContrast);
    fprintf(fp, "smaaMaxSearchSteps=%d\n", prof.smaa.maxSearchSteps);
    fprintf(fp, "smaaCornerRounding=%.4f\n", prof.smaa.cornerRounding);
    fprintf(fp, "smaaFlags=%u\n", prof.smaa.flags);
    fprintf(fp, "casEnabled=%d\n", prof.casEnabled ? 1 : 0);
    fprintf(fp, "casSharpness=%.4f\n", prof.cas.casSharpness);
    fprintf(fp, "caStrength=%.4f\n", prof.cas.caStrength);
    fprintf(fp, "caDeadzone=%.4f\n", prof.cas.caDeadzone);
    fprintf(fp, "vignetteStrength=%.4f\n", prof.cas.vignetteStrength);
    fprintf(fp, "vignetteSmoothness=%.4f\n", prof.cas.vignetteSmoothness);
    fprintf(fp, "vignetteRoundness=%.4f\n", prof.cas.vignetteRoundness);
    fprintf(fp, "grainStrength=%.4f\n", prof.cas.grainStrength);
    fprintf(fp, "grainLumaProtect=%.4f\n", prof.cas.grainLumaProtect);
    fprintf(fp, "grainColored=%d\n", prof.grainColored ? 1 : 0);
    fprintf(fp, "autoExpEnabled=%d\n", prof.autoExpEnabled ? 1 : 0);
    fprintf(fp, "aeMinLogLum=%.4f\n", prof.aeMinLogLum);
    fprintf(fp, "aeMaxLogLum=%.4f\n", prof.aeMaxLogLum);
    fprintf(fp, "aeSpeedUp=%.4f\n", prof.aeSpeedUp);
    fprintf(fp, "aeSpeedDown=%.4f\n", prof.aeSpeedDown);
    fprintf(fp, "aeLowPercent=%.4f\n", prof.aeLowPercent);
    fprintf(fp, "aeHighPercent=%.4f\n", prof.aeHighPercent);
    fprintf(fp, "aeKeyValue=%.4f\n", prof.aeKeyValue);
    fprintf(fp, "aeMinExposure=%.4f\n", prof.aeMinExposure);
    fprintf(fp, "aeMaxExposure=%.4f\n", prof.aeMaxExposure);
    fprintf(fp, "ssgiStrength=%.4f\n", p.ssgiStrength);
    fprintf(fp, "ssgiLightProtect=%.4f\n", p.ssgiLightProtect);
    fprintf(fp, "ssgiAlbedoMod=%.4f\n", p.ssgiAlbedoMod);
    fprintf(fp, "ssgiRadius=%.4f\n", prof.ssgiRadius);
    fprintf(fp, "ssgiThickness=%.4f\n", prof.ssgiThickness);
    fprintf(fp, "ssgiMaxBounceLum=%.4f\n", prof.ssgiMaxBounceLum);
    fprintf(fp, "ssgiSkyIntensity=%.4f\n", prof.ssgiSkyIntensity);
    fprintf(fp, "ssgiMipBias=%.4f\n", prof.ssgiMipBias);
    fprintf(fp, "ssgiSaturation=%.4f\n", prof.ssgiSaturation);
    fprintf(fp, "ssgiBlurRadius=%d\n", prof.ssgiBlurRadius);
    fprintf(fp, "ssgiDepthSharpness=%.4f\n", prof.ssgiDepthSharpness);
    fprintf(fp, "ssgiHighQualityBlur=%d\n", prof.ssgiHighQualityBlur ? 1 : 0);
    fprintf(fp, "ssgiDebugView=%d\n", prof.ssgiDebugView ? 1 : 0);
    fprintf(fp, "upscalerMode=%u\n", prof.upscalerMode);
    fprintf(fp, "sharpenMode=%u\n", prof.cas.sharpenMode);
    fprintf(fp, "rcasSharpness=%.4f\n", prof.cas.rcasSharpness);
    fprintf(fp, "rcasDenoise=%d\n", prof.rcasDenoise ? 1 : 0);
    fprintf(fp, "caOnHit=%d\n", prof.caOnHit ? 1 : 0);
    fprintf(fp, "caHitStrength=%.4f\n", prof.caHitStrength);
    fprintf(fp, "sunMode=%u\n", prof.sunMode);
    fprintf(fp, "sunAzimuthDeg=%.2f\n", prof.sunAzimuthDeg);
    fprintf(fp, "sunElevationDeg=%.2f\n", prof.sunElevationDeg);
    fprintf(fp, "sunFixedUV=%.4f %.4f\n", prof.sunFixedUV[0], prof.sunFixedUV[1]);
    fprintf(fp, "fogEnabled=%d\n", prof.fogEnabled ? 1 : 0);
    fprintf(fp, "fogColor=%.4f %.4f %.4f\n", prof.fogColor[0], prof.fogColor[1], prof.fogColor[2]);
    fprintf(fp, "fogDistDensity=%.6f\n", prof.fogDistDensity);
    fprintf(fp, "fogBaseHeight=%.2f\n", prof.fogBaseHeight);
    fprintf(fp, "fogFalloffHeight=%.2f\n", prof.fogFalloffHeight);
    fprintf(fp, "fogHeightDensity=%.6f\n", prof.fogHeightDensity);
    fprintf(fp, "fogStartDist=%.2f\n", prof.fogStartDist);
    fprintf(fp, "fogMaxOpacity=%.4f\n", prof.fogMaxOpacity);
    fprintf(fp, "skyHazeStrength=%.4f\n", prof.skyHazeStrength);
    fprintf(fp, "skyHazeHeight=%.4f\n", prof.skyHazeHeight);
    fprintf(fp, "sunScatterColor=%.4f %.4f %.4f\n", prof.sunScatterColor[0], prof.sunScatterColor[1], prof.sunScatterColor[2]);
    fprintf(fp, "sunScatterStrength=%.4f\n", prof.sunScatterStrength);
    fprintf(fp, "sunScatterPower=%.2f\n", prof.sunScatterPower);
    fprintf(fp, "mistNoiseStrength=%.4f\n", prof.mistNoiseStrength);
    fprintf(fp, "mistNoiseScale=%.5f\n", prof.mistNoiseScale);
    fprintf(fp, "mistWindSpeed=%.2f\n", prof.mistWindSpeed);
    fprintf(fp, "godraysEnabled=%d\n", prof.godraysEnabled ? 1 : 0);
    fprintf(fp, "godrayIntensity=%.4f\n", prof.godrayIntensity);
    fprintf(fp, "godrayTint=%.4f %.4f %.4f\n", prof.godrayTint[0], prof.godrayTint[1], prof.godrayTint[2]);
    fprintf(fp, "godrayDensity=%.4f\n", prof.godrayDensity);
    fprintf(fp, "godrayDecay=%.4f\n", prof.godrayDecay);
    fprintf(fp, "godrayWeight=%.4f\n", prof.godrayWeight);
    fprintf(fp, "godrayThreshold=%.4f\n", prof.godrayThreshold);
    fprintf(fp, "godrayMaxLum=%.4f\n", prof.godrayMaxLum);
    fprintf(fp, "godrayRadialFalloff=%.4f\n", prof.godrayRadialFalloff);
    fprintf(fp, "godraySamples=%d\n", prof.godraySamples);
    fprintf(fp, "godraySkyOnly=%d\n", prof.godraySkyOnly ? 1 : 0);
    fprintf(fp, "godrayIgnJitter=%d\n", prof.godrayIgnJitter ? 1 : 0);
    fprintf(fp, "anamorphicStrength=%.4f\n", prof.anamorphicStrength);
    fprintf(fp, "anamorphicStretch=%.4f\n", prof.anamorphicStretch);
    fprintf(fp, "anamorphicVertTightness=%.4f\n", prof.anamorphicVertTightness);
    fprintf(fp, "anamorphicThresholdBoost=%.4f\n", prof.anamorphicThresholdBoost);
    fprintf(fp, "anamorphicTint=%.4f %.4f %.4f\n", prof.anamorphicTint[0], prof.anamorphicTint[1], prof.anamorphicTint[2]);
    fprintf(fp, "anamorphicChromaTails=%d\n", prof.anamorphicChromaTails ? 1 : 0);
    fprintf(fp, "anamorphicPureMode=%d\n", prof.anamorphicPureMode ? 1 : 0);
    fprintf(fp, "shadowMode=%u\n", prof.shadowMode);
    fprintf(fp, "csmRes=%u\n", prof.csmRes);
    fprintf(fp, "csmMaxDist=%.1f\n", prof.csmMaxDist);
    fprintf(fp, "csmCastWorld=%d\n", prof.csmCastWorld ? 1 : 0);
    fprintf(fp, "playerSelfShadow=%d\n", prof.playerSelfShadow ? 1 : 0);
    fprintf(fp, "pcssEnabled=%d\n", prof.pcssEnabled ? 1 : 0);
    fprintf(fp, "pcssLightSize=%.3f\n", prof.pcssLightSize);
    fprintf(fp, "pcfRadius=%.3f\n", prof.pcfRadius);
    fprintf(fp, "normalBias=%.3f\n", prof.normalBias);
    fprintf(fp, "depthBias=%.5f\n", prof.depthBias);
    fprintf(fp, "sscsEnabled=%d\n", prof.sscsEnabled ? 1 : 0);
    fprintf(fp, "sscsLength=%.2f\n", prof.sscsLength);
    fprintf(fp, "sscsThickness=%.2f\n", prof.sscsThickness);
    fprintf(fp, "sscsBias=%.3f\n", prof.sscsBias);
    fprintf(fp, "sscsStrength=%.3f\n", prof.sscsStrength);
    fprintf(fp, "sscsMaxDist=%.1f\n", prof.sscsMaxDist);
    fprintf(fp, "sscsSteps=%d\n", prof.sscsSteps);
    fprintf(fp, "maxShadowEntities=%d\n", prof.maxShadowEntities);
    fprintf(fp, "entityMaxDist=%.1f\n", prof.entityMaxDist);
    fprintf(fp, "minLightElevDeg=%.1f\n", prof.minLightElevDeg);
    fprintf(fp, "shadowDenoise=%d\n", prof.shadowDenoise ? 1 : 0);
    fprintf(fp, "shadowIntensity=%.3f\n", prof.shadowIntensity);
    fprintf(fp, "shadowLightmapProtect=%.3f\n", prof.shadowLightmapProtect);
    fprintf(fp, "shadowTint=%.3f %.3f %.3f\n", prof.shadowTint[0], prof.shadowTint[1], prof.shadowTint[2]);
    fprintf(fp, "aoMode=%u\n", prof.aoMode);
    fprintf(fp, "aoHalfRes=%d\n", prof.aoHalfRes ? 1 : 0);
    fprintf(fp, "aoStrength=%.4f\n", p.aoStrength);
    fprintf(fp, "aoLightProtect=%.4f\n", p.aoLightProtect);
    fprintf(fp, "aoRadius=%.4f\n", prof.aoRadius);
    fprintf(fp, "aoBias=%.4f\n", prof.aoBias);
    fprintf(fp, "aoIntensity=%.4f\n", prof.aoIntensity);
    fprintf(fp, "aoPower=%.4f\n", prof.aoPower);
    fprintf(fp, "aoFalloffStart=%.4f\n", prof.aoFalloffStart);
    fprintf(fp, "aoMaxDistance=%.4f\n", prof.aoMaxDistance);
    fprintf(fp, "aoSlices=%d\n", prof.aoSlices);
    fprintf(fp, "aoSteps=%d\n", prof.aoSteps);
    fprintf(fp, "aoSsaoSamples=%d\n", prof.aoSsaoSamples);
    fprintf(fp, "aoViewmodelCutoff=%.4f\n", prof.aoViewmodelCutoff);
    fprintf(fp, "aoBlurRadius=%d\n", prof.aoBlurRadius);
    fprintf(fp, "aoDepthSharpness=%.4f\n", prof.aoDepthSharpness);
    fprintf(fp, "aoMultiBounce=%d\n", prof.aoMultiBounce ? 1 : 0);
    fprintf(fp, "aoDebugView=%d\n", prof.aoDebugView ? 1 : 0);
    fprintf(fp, "aoPreTranslucent=%d\n\n", prof.aoPreTranslucent ? 1 : 0);
}

static void SofiaTonemap_SaveIni(void)
{
    if (!s_tm.iniPath[0]) {
        return;
    }
    FILE *fp = fopen(s_tm.iniPath, "wb");
    if (!fp) {
        return;
    }
    SofiaTonemap_WriteSection(fp, "default", s_tm.globalDefault);
    for (const auto &kv : s_tm.perMap) {
        SofiaTonemap_WriteSection(fp, kv.first.c_str(), kv.second);
    }
    fclose(fp);
}

static void SofiaTonemap_LoadIni(void)
{
    if (!s_tm.iniPath[0]) {
        return;
    }
    FILE *fp = fopen(s_tm.iniPath, "rb");
    if (!fp) {
        return;
    }
    char line[256];
    std::string section;
    sofiaPostProfile_t cur = s_tm.globalDefault;

    auto flushSection = [&]() {
        if (section == "default") {
            s_tm.globalDefault = cur;
        } else if (!section.empty()) {
            s_tm.perMap[section] = cur;
        }
    };

    while (fgets(line, sizeof(line), fp)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0' || *p == '\n' || *p == '\r' || *p == '#' || *p == ';') {
            continue;
        }
        if (*p == '[') {
            flushSection();
            char *end = strchr(p + 1, ']');
            if (end) {
                *end = '\0';
                section = SofiaTonemap_BaseNameLower(p + 1);
                cur = s_tm.globalDefault;
            }
            continue;
        }
        char *eq = strchr(p, '=');
        if (!eq) continue;
        *eq = '\0';
        const char *key = p;
        const char *val = eq + 1;
        if (!strcmp(key, "mode")) cur.tonemap.mode = (uint32_t)atoi(val);
        else if (!strcmp(key, "exposure")) cur.tonemap.exposure = (float)atof(val);
        else if (!strcmp(key, "whitePoint")) cur.tonemap.whitePoint = (float)atof(val);
        else if (!strcmp(key, "contrast")) cur.tonemap.contrast = (float)atof(val);
        else if (!strcmp(key, "saturation")) cur.tonemap.saturation = (float)atof(val);
        else if (!strcmp(key, "bloomStrength")) cur.tonemap.bloomStrength = (float)atof(val);
        else if (!strcmp(key, "lift")) cur.tonemap.lift = (float)atof(val);
        else if (!strcmp(key, "flags")) cur.tonemap.flags = (uint32_t)atoi(val);
        else if (!strcmp(key, "tonemapStrength")) cur.tonemap.tonemapStrength = (float)atof(val);
        else if (!strcmp(key, "bloomDesat")) cur.tonemap.bloomDesat = (float)atof(val);
        else if (!strcmp(key, "bloomEnabled")) cur.bloomEnabled = (atoi(val) != 0);
        else if (!strcmp(key, "bloomThreshold")) cur.bloomThreshold = (float)atof(val);
        else if (!strcmp(key, "bloomKnee")) cur.bloomKnee = (float)atof(val);
        else if (!strcmp(key, "bloomRadius")) cur.bloomRadius = (float)atof(val);
        else if (!strcmp(key, "bloomMaxLuma")) cur.bloomMaxLuma = (float)atof(val);
        else if (!strcmp(key, "bloomMipWeight")) cur.bloomMipWeight = (float)atof(val);
        else if (!strcmp(key, "aaMode")) cur.aaMode = (uint32_t)atoi(val);
        else if (!strcmp(key, "fxaaEdgeThreshold")) cur.fxaa.edgeThreshold = (float)atof(val);
        else if (!strcmp(key, "fxaaEdgeThresholdMin")) cur.fxaa.edgeThresholdMin = (float)atof(val);
        else if (!strcmp(key, "fxaaSubpix")) cur.fxaa.subpixQuality = (float)atof(val);
        else if (!strcmp(key, "smaaThreshold")) cur.smaa.threshold = (float)atof(val);
        else if (!strcmp(key, "smaaLocalContrast")) cur.smaa.localContrast = (float)atof(val);
        else if (!strcmp(key, "smaaMaxSearchSteps")) cur.smaa.maxSearchSteps = atoi(val);
        else if (!strcmp(key, "smaaCornerRounding")) cur.smaa.cornerRounding = (float)atof(val);
        else if (!strcmp(key, "smaaFlags")) cur.smaa.flags = (uint32_t)atoi(val);
        else if (!strcmp(key, "casEnabled")) cur.casEnabled = (atoi(val) != 0);
        else if (!strcmp(key, "casSharpness")) cur.cas.casSharpness = (float)atof(val);
        else if (!strcmp(key, "caStrength")) cur.cas.caStrength = (float)atof(val);
        else if (!strcmp(key, "caDeadzone")) cur.cas.caDeadzone = (float)atof(val);
        else if (!strcmp(key, "vignetteStrength")) cur.cas.vignetteStrength = (float)atof(val);
        else if (!strcmp(key, "vignetteSmoothness")) cur.cas.vignetteSmoothness = (float)atof(val);
        else if (!strcmp(key, "vignetteRoundness")) cur.cas.vignetteRoundness = (float)atof(val);
        else if (!strcmp(key, "grainStrength")) cur.cas.grainStrength = (float)atof(val);
        else if (!strcmp(key, "grainLumaProtect")) cur.cas.grainLumaProtect = (float)atof(val);
        else if (!strcmp(key, "grainColored")) cur.grainColored = (atoi(val) != 0);
        else if (!strcmp(key, "autoExpEnabled")) cur.autoExpEnabled = (atoi(val) != 0);
        else if (!strcmp(key, "aeMinLogLum")) cur.aeMinLogLum = (float)atof(val);
        else if (!strcmp(key, "aeMaxLogLum")) cur.aeMaxLogLum = (float)atof(val);
        else if (!strcmp(key, "aeSpeedUp")) cur.aeSpeedUp = (float)atof(val);
        else if (!strcmp(key, "aeSpeedDown")) cur.aeSpeedDown = (float)atof(val);
        else if (!strcmp(key, "aeLowPercent")) cur.aeLowPercent = (float)atof(val);
        else if (!strcmp(key, "aeHighPercent")) cur.aeHighPercent = (float)atof(val);
        else if (!strcmp(key, "aeKeyValue")) cur.aeKeyValue = (float)atof(val);
        else if (!strcmp(key, "aeMinExposure")) cur.aeMinExposure = (float)atof(val);
        else if (!strcmp(key, "aeMaxExposure")) cur.aeMaxExposure = (float)atof(val);
        else if (!strcmp(key, "ssgiStrength")) cur.tonemap.ssgiStrength = (float)atof(val);
        else if (!strcmp(key, "ssgiLightProtect")) cur.tonemap.ssgiLightProtect = (float)atof(val);
        else if (!strcmp(key, "ssgiAlbedoMod")) cur.tonemap.ssgiAlbedoMod = (float)atof(val);
        else if (!strcmp(key, "ssgiRadius")) cur.ssgiRadius = (float)atof(val);
        else if (!strcmp(key, "ssgiThickness")) cur.ssgiThickness = (float)atof(val);
        else if (!strcmp(key, "ssgiMaxBounceLum")) cur.ssgiMaxBounceLum = (float)atof(val);
        else if (!strcmp(key, "ssgiSkyIntensity")) cur.ssgiSkyIntensity = (float)atof(val);
        else if (!strcmp(key, "ssgiMipBias")) cur.ssgiMipBias = (float)atof(val);
        else if (!strcmp(key, "ssgiSaturation")) cur.ssgiSaturation = (float)atof(val);
        else if (!strcmp(key, "ssgiBlurRadius")) cur.ssgiBlurRadius = atoi(val);
        else if (!strcmp(key, "ssgiDepthSharpness")) cur.ssgiDepthSharpness = (float)atof(val);
        else if (!strcmp(key, "ssgiHighQualityBlur")) cur.ssgiHighQualityBlur = (atoi(val) != 0);
        else if (!strcmp(key, "ssgiDebugView")) cur.ssgiDebugView = (atoi(val) != 0);
        else if (!strcmp(key, "upscalerMode")) cur.upscalerMode = (uint32_t)atoi(val);
        else if (!strcmp(key, "sharpenMode")) cur.cas.sharpenMode = (uint32_t)atoi(val);
        else if (!strcmp(key, "rcasSharpness")) cur.cas.rcasSharpness = (float)atof(val);
        else if (!strcmp(key, "rcasDenoise")) cur.rcasDenoise = (atoi(val) != 0);
        else if (!strcmp(key, "caOnHit")) cur.caOnHit = (atoi(val) != 0);
        else if (!strcmp(key, "caHitStrength")) cur.caHitStrength = (float)atof(val);
        else if (!strcmp(key, "sunMode")) cur.sunMode = (uint32_t)atoi(val);
        else if (!strcmp(key, "sunAzimuthDeg")) cur.sunAzimuthDeg = (float)atof(val);
        else if (!strcmp(key, "sunElevationDeg")) cur.sunElevationDeg = (float)atof(val);
        else if (!strcmp(key, "sunFixedUV")) sscanf(val, "%f %f", &cur.sunFixedUV[0], &cur.sunFixedUV[1]);
        else if (!strcmp(key, "fogEnabled")) cur.fogEnabled = (atoi(val) != 0);
        else if (!strcmp(key, "fogColor")) sscanf(val, "%f %f %f", &cur.fogColor[0], &cur.fogColor[1], &cur.fogColor[2]);
        else if (!strcmp(key, "fogDistDensity")) cur.fogDistDensity = (float)atof(val);
        else if (!strcmp(key, "fogBaseHeight")) cur.fogBaseHeight = (float)atof(val);
        else if (!strcmp(key, "fogFalloffHeight")) cur.fogFalloffHeight = (float)atof(val);
        else if (!strcmp(key, "fogHeightDensity")) cur.fogHeightDensity = (float)atof(val);
        else if (!strcmp(key, "fogStartDist")) cur.fogStartDist = (float)atof(val);
        else if (!strcmp(key, "fogMaxOpacity")) cur.fogMaxOpacity = (float)atof(val);
        else if (!strcmp(key, "skyHazeStrength")) cur.skyHazeStrength = (float)atof(val);
        else if (!strcmp(key, "skyHazeHeight")) cur.skyHazeHeight = (float)atof(val);
        else if (!strcmp(key, "sunScatterColor")) sscanf(val, "%f %f %f", &cur.sunScatterColor[0], &cur.sunScatterColor[1], &cur.sunScatterColor[2]);
        else if (!strcmp(key, "sunScatterStrength")) cur.sunScatterStrength = (float)atof(val);
        else if (!strcmp(key, "sunScatterPower")) cur.sunScatterPower = (float)atof(val);
        else if (!strcmp(key, "mistNoiseStrength")) cur.mistNoiseStrength = (float)atof(val);
        else if (!strcmp(key, "mistNoiseScale")) cur.mistNoiseScale = (float)atof(val);
        else if (!strcmp(key, "mistWindSpeed")) cur.mistWindSpeed = (float)atof(val);
        else if (!strcmp(key, "godraysEnabled")) cur.godraysEnabled = (atoi(val) != 0);
        else if (!strcmp(key, "godrayIntensity")) cur.godrayIntensity = (float)atof(val);
        else if (!strcmp(key, "godrayTint")) sscanf(val, "%f %f %f", &cur.godrayTint[0], &cur.godrayTint[1], &cur.godrayTint[2]);
        else if (!strcmp(key, "godrayDensity")) cur.godrayDensity = (float)atof(val);
        else if (!strcmp(key, "godrayDecay")) cur.godrayDecay = (float)atof(val);
        else if (!strcmp(key, "godrayWeight")) cur.godrayWeight = (float)atof(val);
        else if (!strcmp(key, "godrayThreshold")) cur.godrayThreshold = (float)atof(val);
        else if (!strcmp(key, "godrayMaxLum")) cur.godrayMaxLum = (float)atof(val);
        else if (!strcmp(key, "godrayRadialFalloff")) cur.godrayRadialFalloff = (float)atof(val);
        else if (!strcmp(key, "godraySamples")) cur.godraySamples = atoi(val);
        else if (!strcmp(key, "godraySkyOnly")) cur.godraySkyOnly = (atoi(val) != 0);
        else if (!strcmp(key, "godrayIgnJitter")) cur.godrayIgnJitter = (atoi(val) != 0);
        else if (!strcmp(key, "anamorphicStrength")) cur.anamorphicStrength = (float)atof(val);
        else if (!strcmp(key, "anamorphicStretch")) cur.anamorphicStretch = (float)atof(val);
        else if (!strcmp(key, "anamorphicVertTightness")) cur.anamorphicVertTightness = (float)atof(val);
        else if (!strcmp(key, "anamorphicThresholdBoost")) cur.anamorphicThresholdBoost = (float)atof(val);
        else if (!strcmp(key, "anamorphicTint")) sscanf(val, "%f %f %f", &cur.anamorphicTint[0], &cur.anamorphicTint[1], &cur.anamorphicTint[2]);
        else if (!strcmp(key, "anamorphicChromaTails")) cur.anamorphicChromaTails = (atoi(val) != 0);
        else if (!strcmp(key, "anamorphicPureMode")) cur.anamorphicPureMode = (atoi(val) != 0);
        else if (!strcmp(key, "shadowMode")) cur.shadowMode = (uint32_t)atoi(val);
        else if (!strcmp(key, "csmRes")) cur.csmRes = (uint32_t)atoi(val);
        else if (!strcmp(key, "csmMaxDist")) cur.csmMaxDist = (float)atof(val);
        else if (!strcmp(key, "csmCastWorld")) cur.csmCastWorld = (atoi(val) != 0);
        else if (!strcmp(key, "playerSelfShadow")) cur.playerSelfShadow = (atoi(val) != 0);
        else if (!strcmp(key, "pcssEnabled")) cur.pcssEnabled = (atoi(val) != 0);
        else if (!strcmp(key, "pcssLightSize")) cur.pcssLightSize = (float)atof(val);
        else if (!strcmp(key, "pcfRadius")) cur.pcfRadius = (float)atof(val);
        else if (!strcmp(key, "normalBias")) cur.normalBias = (float)atof(val);
        else if (!strcmp(key, "depthBias")) cur.depthBias = (float)atof(val);
        else if (!strcmp(key, "sscsEnabled")) cur.sscsEnabled = (atoi(val) != 0);
        else if (!strcmp(key, "sscsLength")) cur.sscsLength = (float)atof(val);
        else if (!strcmp(key, "sscsThickness")) cur.sscsThickness = (float)atof(val);
        else if (!strcmp(key, "sscsBias")) cur.sscsBias = (float)atof(val);
        else if (!strcmp(key, "sscsStrength")) cur.sscsStrength = (float)atof(val);
        else if (!strcmp(key, "sscsMaxDist")) cur.sscsMaxDist = (float)atof(val);
        else if (!strcmp(key, "sscsSteps")) cur.sscsSteps = atoi(val);
        else if (!strcmp(key, "maxShadowEntities")) cur.maxShadowEntities = atoi(val);
        else if (!strcmp(key, "entityMaxDist")) cur.entityMaxDist = (float)atof(val);
        else if (!strcmp(key, "minLightElevDeg")) cur.minLightElevDeg = (float)atof(val);
        else if (!strcmp(key, "shadowDenoise")) cur.shadowDenoise = (atoi(val) != 0);
        else if (!strcmp(key, "shadowIntensity")) cur.shadowIntensity = (float)atof(val);
        else if (!strcmp(key, "shadowLightmapProtect")) cur.shadowLightmapProtect = (float)atof(val);
        else if (!strcmp(key, "shadowTint")) sscanf(val, "%f %f %f", &cur.shadowTint[0], &cur.shadowTint[1], &cur.shadowTint[2]);
        else if (!strcmp(key, "aoMode")) cur.aoMode = (uint32_t)atoi(val);
        else if (!strcmp(key, "aoHalfRes")) cur.aoHalfRes = (atoi(val) != 0);
        else if (!strcmp(key, "aoStrength")) cur.tonemap.aoStrength = (float)atof(val);
        else if (!strcmp(key, "aoLightProtect")) cur.tonemap.aoLightProtect = (float)atof(val);
        else if (!strcmp(key, "aoRadius")) cur.aoRadius = (float)atof(val);
        else if (!strcmp(key, "aoBias")) cur.aoBias = (float)atof(val);
        else if (!strcmp(key, "aoIntensity")) cur.aoIntensity = (float)atof(val);
        else if (!strcmp(key, "aoPower")) cur.aoPower = (float)atof(val);
        else if (!strcmp(key, "aoFalloffStart")) cur.aoFalloffStart = (float)atof(val);
        else if (!strcmp(key, "aoMaxDistance")) cur.aoMaxDistance = (float)atof(val);
        else if (!strcmp(key, "aoSlices")) cur.aoSlices = atoi(val);
        else if (!strcmp(key, "aoSteps")) cur.aoSteps = atoi(val);
        else if (!strcmp(key, "aoSsaoSamples")) cur.aoSsaoSamples = atoi(val);
        else if (!strcmp(key, "aoViewmodelCutoff")) cur.aoViewmodelCutoff = (float)atof(val);
        else if (!strcmp(key, "aoBlurRadius")) cur.aoBlurRadius = atoi(val);
        else if (!strcmp(key, "aoDepthSharpness")) cur.aoDepthSharpness = (float)atof(val);
        else if (!strcmp(key, "aoMultiBounce")) cur.aoMultiBounce = (atoi(val) != 0);
        else if (!strcmp(key, "aoDebugView")) cur.aoDebugView = (atoi(val) != 0);
        else if (!strcmp(key, "aoPreTranslucent")) cur.aoPreTranslucent = (atoi(val) != 0);
        else if (!strcmp(key, "tint")) {
            sscanf(val, "%f %f %f", &cur.tonemap.tint[0], &cur.tonemap.tint[1], &cur.tonemap.tint[2]);
        }
    }
    flushSection();
    fclose(fp);
}

void VK_SofiaTonemap_Init(void)
{
    if (s_tm.initialized) {
        return;
    }
    s_tm.globalDefault = SofiaTonemap_MakeVanillaDefault();
    s_tm.active        = s_tm.globalDefault;
    s_tm.perMap.clear();
    s_tm.currentMap.clear();

    const char *home = ri.Cvar_Get("fs_homeconfigpath", "", 0)->string;
    if (!home || !home[0]) {
        home = ri.Cvar_Get("fs_homepath", "", 0)->string;
    }
    if (home && home[0]) {
        Com_sprintf(s_tm.iniPath, sizeof(s_tm.iniPath), "%s/main/sofia_tonemap.ini", home);
        SofiaTonemap_LoadIni();
        s_tm.active = s_tm.globalDefault;
    } else {
        s_tm.iniPath[0] = '\0';
    }
    s_tm.initialized = true;
}

void VK_SofiaTonemap_OnMapLoaded(const char *mapName)
{
    if (!s_tm.initialized) {
        VK_SofiaTonemap_Init();
    }
    s_tm.currentMap = SofiaTonemap_BaseNameLower(mapName);
    if (!s_tm.autoLoadPerMap) {
        return;
    }
    auto it = s_tm.perMap.find(s_tm.currentMap);
    s_tm.active = (it != s_tm.perMap.end()) ? it->second : s_tm.globalDefault;
    s_tm.aeSnapReset = true;
}

void VK_SofiaTonemap_GetFramePushConstants(float rGamma, sofiaTonemapPC_t *outPC)
{
    if (!outPC) {
        return;
    }
    if (!s_tm.initialized) {
        *outPC = SofiaTonemap_MakeVanillaDefault().tonemap;
        outPC->gamma         = rGamma;
        outPC->bloomStrength = 0.0f;
        outPC->aoStrength    = 0.0f;
        return;
    }
    *outPC = s_tm.active.tonemap;
    outPC->gamma = rGamma;
    if (!s_tm.active.bloomEnabled || s_tm.bypassCompare) {
        outPC->bloomStrength = 0.0f;
    }
    if (s_tm.active.aoMode == SOFIA_AO_OFF || s_tm.bypassCompare) {
        outPC->aoStrength = 0.0f;
        outPC->flags &= ~8u;
    } else {
        if (s_tm.active.aoMultiBounce) outPC->flags |= 4u; else outPC->flags &= ~4u;
        if (s_tm.active.aoDebugView)   outPC->flags |= 8u; else outPC->flags &= ~8u;
    }
    if (s_tm.active.autoExpEnabled && !s_tm.bypassCompare) {
        outPC->flags |= 16u;
    } else {
        outPC->flags &= ~16u;
    }
    if (s_tm.active.aoMode == SOFIA_AO_GTAO_SSGI && !s_tm.bypassCompare) {
        if (s_tm.active.ssgiDebugView && !s_tm.active.aoDebugView) outPC->flags |= 32u;
        else outPC->flags &= ~32u;
    } else {
        outPC->ssgiStrength = 0.0f;
        outPC->flags &= ~32u;
    }
    if (s_tm.bypassCompare) {
        outPC->mode            = 0u;
        outPC->exposure        = 0.0f;
        outPC->contrast        = 1.0f;
        outPC->saturation      = 1.0f;
        outPC->lift            = 0.0f;
        outPC->tonemapStrength = 0.0f;
        outPC->tint[0]         = 1.0f;
        outPC->tint[1]         = 1.0f;
        outPC->tint[2]         = 1.0f;
    }
}

qboolean VK_SofiaTonemap_GetBloomParams(sofiaBloomPC_t *outPC)
{
    if (!outPC || !s_tm.initialized || s_tm.bypassCompare ||
        !s_tm.active.bloomEnabled || s_tm.active.tonemap.bloomStrength <= 0.0f) {
        return qfalse;
    }
    outPC->invSrcSize[0] = 0.0f;
    outPC->invSrcSize[1] = 0.0f;
    outPC->threshold     = s_tm.active.bloomThreshold;
    outPC->softKnee      = s_tm.active.bloomKnee;
    outPC->filterRadius  = s_tm.active.bloomRadius;
    outPC->maxLuminance  = s_tm.active.bloomMaxLuma;
    outPC->flags         = (s_tm.active.tonemap.flags & 1u);
    if (s_tm.active.anamorphicChromaTails) outPC->flags |= 2u;
    if (s_tm.active.anamorphicPureMode)    outPC->flags |= 4u;
    outPC->mipWeight                = s_tm.active.bloomMipWeight;
    outPC->anamorphicStrength       = s_tm.active.anamorphicStrength;
    outPC->anamorphicStretch        = s_tm.active.anamorphicStretch;
    outPC->anamorphicVertTightness  = s_tm.active.anamorphicVertTightness;
    outPC->anamorphicThresholdBoost = s_tm.active.anamorphicThresholdBoost;
    outPC->anamorphicTint[0]        = s_tm.active.anamorphicTint[0];
    outPC->anamorphicTint[1]        = s_tm.active.anamorphicTint[1];
    outPC->anamorphicTint[2]        = s_tm.active.anamorphicTint[2];
    outPC->mipIndex                 = 0u;
    return qtrue;
}

uint32_t VK_SofiaTonemap_GetAAMode(void)
{
    if (!s_tm.initialized || s_tm.bypassCompare) {
        return SOFIA_AA_OFF;
    }
    return s_tm.active.aaMode;
}

qboolean VK_SofiaTonemap_GetCasParams(sofiaCasPC_t *outPC)
{
    if (!outPC) {
        return qfalse;
    }
    if (!s_tm.initialized || s_tm.bypassCompare) {
        memset(outPC, 0, sizeof(*outPC));
        outPC->flags = 1u;
        return qfalse;
    }
    *outPC = s_tm.active.cas;
    uint32_t f = (s_tm.active.tonemap.flags & 2u) ? 1u : 0u;
    if (s_tm.active.grainColored) f |= 2u;
    if (s_tm.active.cas.sharpenMode == SOFIA_SHARPEN_CAS && s_tm.active.cas.casSharpness > 0.001f) f |= 4u;
    else if (s_tm.active.casEnabled && s_tm.active.cas.sharpenMode == SOFIA_SHARPEN_OFF && s_tm.active.cas.casSharpness > 0.001f) {
        outPC->sharpenMode = SOFIA_SHARPEN_CAS;
        f |= 4u;
    }
    if (s_tm.active.rcasDenoise) f |= 8u;
    outPC->flags = f;
    if (s_tm.active.caOnHit) {
        cvar_t *pulseCv = ri.Cvar_Get("r_sofiaHitCaPulse", "0", 0);
        float   pulse   = pulseCv ? pulseCv->value : 0.0f;
        if (pulse < 0.0f) pulse = 0.0f;
        if (pulse > 1.0f) pulse = 1.0f;
        outPC->caStrength += pulse * s_tm.active.caHitStrength;
        if (outPC->caStrength > 1.5f) outPC->caStrength = 1.5f;
    }
    return (outPC->sharpenMode != SOFIA_SHARPEN_OFF ||
            outPC->caStrength > 0.0001f ||
            s_tm.active.cas.vignetteStrength > 0.0001f ||
            s_tm.active.cas.grainStrength > 0.0001f) ? qtrue : qfalse;
}

void VK_SofiaTonemap_GetFxaaParams(sofiaFxaaPC_t *outPC)
{
    if (!outPC) return;
    *outPC = s_tm.initialized ? s_tm.active.fxaa : SofiaTonemap_MakeVanillaDefault().fxaa;
}

void VK_SofiaTonemap_GetSmaaParams(sofiaSmaaPC_t *outPC)
{
    if (!outPC) return;
    *outPC = s_tm.initialized ? s_tm.active.smaa : SofiaTonemap_MakeVanillaDefault().smaa;
}

static int s_splitOpaqueSurfs = 0;
static int s_splitTransSurfs  = 0;

void VK_SofiaTonemap_SetSplitSurfCounts(int opaqueCount, int transCount)
{
    s_splitOpaqueSurfs = opaqueCount;
    s_splitTransSurfs  = transCount;
}

qboolean VK_SofiaTonemap_GetPreTranslucentAoParams(sofiaAoCompositePC_t *outPC)
{
    if (!outPC) return qfalse;
    if (s_tm.bypassCompare || !s_tm.active.aoPreTranslucent || s_tm.active.aoMode == SOFIA_AO_OFF) {
        return qfalse;
    }
    memset(outPC, 0, sizeof(*outPC));
    outPC->aoStrength       = s_tm.active.tonemap.aoStrength;
    outPC->aoLightProtect   = s_tm.active.tonemap.aoLightProtect;
    outPC->ssgiStrength     = (s_tm.active.aoMode == SOFIA_AO_GTAO_SSGI) ? s_tm.active.tonemap.ssgiStrength : 0.0f;
    outPC->ssgiLightProtect = s_tm.active.tonemap.ssgiLightProtect;
    outPC->ssgiAlbedoMod    = s_tm.active.tonemap.ssgiAlbedoMod;
    outPC->viewmodelCutoff  = s_tm.active.aoViewmodelCutoff;
    outPC->flags            = (s_tm.active.aoMultiBounce ? 2u : 0u) |
                              (s_tm.active.aoDebugView ? 4u : 0u) |
                              ((s_tm.active.aoMode == SOFIA_AO_GTAO_SSGI && s_tm.active.ssgiDebugView && !s_tm.active.aoDebugView) ? 8u : 0u);
    outPC->zNear            = 4.0f;
    return qtrue;
}

qboolean VK_SofiaTonemap_GetAoParams(uint32_t *outMode, qboolean *outHalfRes,
                                     sofiaAoPC_t *outAoPC, sofiaAoBlurPC_t *outBlurPC)
{
    if (!s_tm.initialized || s_tm.bypassCompare || s_tm.active.aoMode == SOFIA_AO_OFF) {
        return qfalse;
    }
    if (outMode)    *outMode    = s_tm.active.aoMode;
    if (outHalfRes) *outHalfRes = s_tm.active.aoHalfRes ? qtrue : qfalse;
    if (outAoPC) {
        memset(outAoPC, 0, sizeof(*outAoPC));
        outAoPC->radius             = s_tm.active.aoRadius;
        outAoPC->bias               = s_tm.active.aoBias;
        outAoPC->intensity          = s_tm.active.aoIntensity;
        outAoPC->power              = s_tm.active.aoPower;
        outAoPC->falloffStart       = s_tm.active.aoFalloffStart;
        outAoPC->maxDistance        = s_tm.active.aoMaxDistance;
        outAoPC->sliceOrSampleCount = (s_tm.active.aoMode == SOFIA_AO_SSAO)
                                          ? s_tm.active.aoSsaoSamples
                                          : s_tm.active.aoSlices;
        outAoPC->stepsPerSlice      = s_tm.active.aoSteps;
        outAoPC->viewmodelCutoff    = s_tm.active.aoViewmodelCutoff;
        outAoPC->ssgiRadius         = s_tm.active.ssgiRadius;
        outAoPC->ssgiThickness      = s_tm.active.ssgiThickness;
        outAoPC->ssgiMaxBounceLum   = s_tm.active.ssgiMaxBounceLum;
        outAoPC->ssgiSkyIntensity   = s_tm.active.ssgiSkyIntensity;
        outAoPC->ssgiMipBias        = s_tm.active.ssgiMipBias;
        outAoPC->ssgiSaturation     = s_tm.active.ssgiSaturation;
    }
    if (outBlurPC) {
        memset(outBlurPC, 0, sizeof(*outBlurPC));
        outBlurPC->depthSharpness = s_tm.active.aoDepthSharpness;
        outBlurPC->blurRadius     = s_tm.active.aoBlurRadius;
    }
    return qtrue;
}

qboolean VK_SofiaTonemap_GetSsgiParams(sofiaSceneMipPC_t *outMipPC, sofiaSsgiBlurPC_t *outBlurPC,
                                       qboolean *outHighQualityBlur)
{
    if (!s_tm.initialized || s_tm.bypassCompare || s_tm.active.aoMode != SOFIA_AO_GTAO_SSGI) {
        return qfalse;
    }
    if (outMipPC) {
        memset(outMipPC, 0, sizeof(*outMipPC));
        outMipPC->maxBounceLum = s_tm.active.ssgiMaxBounceLum;
        outMipPC->flags        = (s_tm.active.tonemap.flags & 1u) ? 1u : 0u;
    }
    if (outBlurPC) {
        memset(outBlurPC, 0, sizeof(*outBlurPC));
        outBlurPC->depthSharpness = s_tm.active.ssgiDepthSharpness;
        outBlurPC->blurRadius     = s_tm.active.ssgiBlurRadius;
        outBlurPC->stepScale      = 1.0f;
    }
    if (outHighQualityBlur) {
        *outHighQualityBlur = s_tm.active.ssgiHighQualityBlur ? qtrue : qfalse;
    }
    return qtrue;
}

uint32_t VK_SofiaTonemap_GetUpscalerMode(void)
{
    if (!s_tm.initialized || s_tm.bypassCompare) {
        return SOFIA_UPSCALER_BILINEAR;
    }
    return s_tm.active.upscalerMode;
}

void VK_SofiaTonemap_SetResolutionInfo(uint32_t inW, uint32_t inH, uint32_t outW, uint32_t outH, qboolean easuActive)
{
    s_tm.inW        = inW;
    s_tm.inH        = inH;
    s_tm.outW       = outW;
    s_tm.outH       = outH;
    s_tm.easuActive = (easuActive != qfalse);
}

static void SofiaTonemap_ComputeSunDirAndUV(float outSunDir[3], float outUV[2], float *outFade)
{
    if (s_tm.active.sunMode == SOFIA_SUN_FIXED_UV) {
        outSunDir[0] = s_tm.camFwd[0];
        outSunDir[1] = s_tm.camFwd[1];
        outSunDir[2] = s_tm.camFwd[2];
        outUV[0] = s_tm.active.sunFixedUV[0];
        outUV[1] = s_tm.active.sunFixedUV[1];
        *outFade = 1.0f;
        return;
    }

    if (s_tm.active.sunMode == SOFIA_SUN_AUTO) {
        float len2 = s_tm.engineSunDir[0] * s_tm.engineSunDir[0] +
                     s_tm.engineSunDir[1] * s_tm.engineSunDir[1] +
                     s_tm.engineSunDir[2] * s_tm.engineSunDir[2];
        if (len2 > 1e-4f) {
            float invL = 1.0f / sqrtf(len2);
            outSunDir[0] = s_tm.engineSunDir[0] * invL;
            outSunDir[1] = s_tm.engineSunDir[1] * invL;
            outSunDir[2] = s_tm.engineSunDir[2] * invL;
        } else {
            float az = 45.0f * (3.14159265f / 180.0f);
            float el = 38.0f * (3.14159265f / 180.0f);
            float ce = cosf(el);
            outSunDir[0] = cosf(az) * ce;
            outSunDir[1] = sinf(az) * ce;
            outSunDir[2] = sinf(el);
        }
    } else {
        float az = s_tm.active.sunAzimuthDeg * (3.14159265f / 180.0f);
        float el = s_tm.active.sunElevationDeg * (3.14159265f / 180.0f);
        float ce = cosf(el);
        outSunDir[0] = cosf(az) * ce;
        outSunDir[1] = sinf(az) * ce;
        outSunDir[2] = sinf(el);
    }

    VK_SofiaTonemap_ProjectSunToScreenUV(
        outSunDir, s_tm.camFwd, s_tm.camRight, s_tm.camUp,
        s_tm.tanX, s_tm.tanY, outUV, outFade);
}

void VK_SofiaTonemap_UpdateCameraState(
    const float origin[3], const float fwd[3], const float right[3], const float up[3],
    float zNear, float zFar, float tanX, float tanY, const float engineSunDir[3], float timeSec)
{
    if (origin) memcpy(s_tm.camOrigin, origin, sizeof(s_tm.camOrigin));
    if (fwd)    memcpy(s_tm.camFwd,    fwd,    sizeof(s_tm.camFwd));
    if (right)  memcpy(s_tm.camRight,  right,  sizeof(s_tm.camRight));
    if (up)     memcpy(s_tm.camUp,     up,     sizeof(s_tm.camUp));
    s_tm.zNear   = (zNear > 0.001f) ? zNear : 4.0f;
    s_tm.zFar    = (zFar > s_tm.zNear + 1.0f) ? zFar : 2048.0f;
    s_tm.tanX    = (tanX > 0.01f) ? tanX : 1.0f;
    s_tm.tanY    = (tanY > 0.01f) ? tanY : 1.0f;
    if (engineSunDir) memcpy(s_tm.engineSunDir, engineSunDir, sizeof(s_tm.engineSunDir));
    s_tm.timeSec = timeSec;
}

qboolean VK_SofiaTonemap_IsAtmosphereActive(qboolean *outFogActive, qboolean *outGodraysActive)
{
    bool fog = s_tm.initialized && !s_tm.bypassCompare && s_tm.active.fogEnabled;
    bool gr  = s_tm.initialized && !s_tm.bypassCompare && s_tm.active.godraysEnabled && s_tm.active.godrayIntensity > 0.001f;
    if (outFogActive)     *outFogActive     = fog ? qtrue : qfalse;
    if (outGodraysActive) *outGodraysActive = gr  ? qtrue : qfalse;
    return (fog || gr) ? qtrue : qfalse;
}

void VK_SofiaTonemap_GetAtmosphereUBO(qboolean isLinearZ, sofiaAtmosphereUBO_t *outUBO)
{
    float sunDir[3], sunUV[2], sunFade = 0.0f;
    if (!outUBO) return;
    memset(outUBO, 0, sizeof(*outUBO));
    if (!s_tm.initialized || s_tm.bypassCompare) {
        return;
    }

    SofiaTonemap_ComputeSunDirAndUV(sunDir, sunUV, &sunFade);

    outUBO->camOriginAndZNear[0] = s_tm.camOrigin[0];
    outUBO->camOriginAndZNear[1] = s_tm.camOrigin[1];
    outUBO->camOriginAndZNear[2] = s_tm.camOrigin[2];
    outUBO->camOriginAndZNear[3] = s_tm.zNear;

    outUBO->camForwardAndZFar[0] = s_tm.camFwd[0];
    outUBO->camForwardAndZFar[1] = s_tm.camFwd[1];
    outUBO->camForwardAndZFar[2] = s_tm.camFwd[2];
    outUBO->camForwardAndZFar[3] = s_tm.zFar;

    outUBO->camRightAndTanX[0]   = s_tm.camRight[0];
    outUBO->camRightAndTanX[1]   = s_tm.camRight[1];
    outUBO->camRightAndTanX[2]   = s_tm.camRight[2];
    outUBO->camRightAndTanX[3]   = s_tm.tanX;

    outUBO->camUpAndTanY[0]      = s_tm.camUp[0];
    outUBO->camUpAndTanY[1]      = s_tm.camUp[1];
    outUBO->camUpAndTanY[2]      = s_tm.camUp[2];
    outUBO->camUpAndTanY[3]      = s_tm.tanY;

    outUBO->sunDirAndAlign[0]    = sunDir[0];
    outUBO->sunDirAndAlign[1]    = sunDir[1];
    outUBO->sunDirAndAlign[2]    = sunDir[2];
    outUBO->sunDirAndAlign[3]    = sunDir[0]*s_tm.camFwd[0] + sunDir[1]*s_tm.camFwd[1] + sunDir[2]*s_tm.camFwd[2];

    outUBO->sunScreenUVAndFade[0] = sunUV[0];
    outUBO->sunScreenUVAndFade[1] = sunUV[1];
    outUBO->sunScreenUVAndFade[2] = sunFade;
    outUBO->sunScreenUVAndFade[3] = 0.305f;

    outUBO->fogColorAndDensity[0] = s_tm.active.fogColor[0];
    outUBO->fogColorAndDensity[1] = s_tm.active.fogColor[1];
    outUBO->fogColorAndDensity[2] = s_tm.active.fogColor[2];
    outUBO->fogColorAndDensity[3] = s_tm.active.fogDistDensity;

    outUBO->sunScatterColorAndPower[0] = s_tm.active.sunScatterColor[0];
    outUBO->sunScatterColorAndPower[1] = s_tm.active.sunScatterColor[1];
    outUBO->sunScatterColorAndPower[2] = s_tm.active.sunScatterColor[2];
    outUBO->sunScatterColorAndPower[3] = s_tm.active.sunScatterPower;

    outUBO->heightParams[0] = s_tm.active.fogBaseHeight;
    outUBO->heightParams[1] = 1.0f / (s_tm.active.fogFalloffHeight > 1.0f ? s_tm.active.fogFalloffHeight : 1.0f);
    outUBO->heightParams[2] = s_tm.active.fogHeightDensity;
    outUBO->heightParams[3] = s_tm.active.fogStartDist;

    outUBO->fogLimits[0] = s_tm.active.fogMaxOpacity;
    outUBO->fogLimits[1] = s_tm.active.skyHazeStrength;
    outUBO->fogLimits[2] = s_tm.active.skyHazeHeight;
    outUBO->fogLimits[3] = s_tm.active.sunScatterStrength;

    outUBO->mistNoiseParams[0] = s_tm.active.mistNoiseStrength;
    outUBO->mistNoiseParams[1] = s_tm.active.mistNoiseScale;
    outUBO->mistNoiseParams[2] = s_tm.timeSec;
    outUBO->mistNoiseParams[3] = s_tm.active.mistWindSpeed;

    outUBO->godrayTintAndIntensity[0] = s_tm.active.godrayTint[0];
    outUBO->godrayTintAndIntensity[1] = s_tm.active.godrayTint[1];
    outUBO->godrayTintAndIntensity[2] = s_tm.active.godrayTint[2];
    outUBO->godrayTintAndIntensity[3] = s_tm.active.godrayIntensity;

    uint32_t f = 4u; /* reversedZ */
    if (s_tm.active.fogEnabled)     f |= 1u;
    if (s_tm.active.godraysEnabled && s_tm.active.godrayIntensity > 0.001f && sunFade > 0.001f) f |= 2u;
    if (s_tm.active.fogDebugView)   f |= 8u;
    if (s_tm.active.godrayDebugView) f |= 16u;
    if (isLinearZ)                  f |= 32u;
    outUBO->atmoFlags = f;

    if (s_tm.active.shadowMode != SOFIA_SHADOW_OFF && s_tm.active.shadowIntensity > 0.001f) {
        outUBO->shadowTintAndIntensity[0] = s_tm.active.shadowTint[0];
        outUBO->shadowTintAndIntensity[1] = s_tm.active.shadowTint[1];
        outUBO->shadowTintAndIntensity[2] = s_tm.active.shadowTint[2];
        outUBO->shadowTintAndIntensity[3] = s_tm.active.shadowIntensity;
        outUBO->shadowParams[0]           = s_tm.active.shadowLightmapProtect;
        outUBO->shadowParams[1]           = s_tm.active.shadowDebugView ? 1.0f : 0.0f;
    }
}

qboolean VK_SofiaTonemap_GetGodrayParams(qboolean isLinearZ, sofiaGodrayPC_t *outPC)
{
    float sunDir[3], sunUV[2], sunFade = 0.0f;
    if (!outPC || !s_tm.initialized || s_tm.bypassCompare ||
        !s_tm.active.godraysEnabled || s_tm.active.godrayIntensity <= 0.001f) {
        return qfalse;
    }
    SofiaTonemap_ComputeSunDirAndUV(sunDir, sunUV, &sunFade);
    if (sunFade <= 0.001f) {
        return qfalse;
    }
    memset(outPC, 0, sizeof(*outPC));
    outPC->sunUV[0]      = sunUV[0];
    outPC->sunUV[1]      = sunUV[1];
    outPC->density       = s_tm.active.godrayDensity;
    outPC->decay         = s_tm.active.godrayDecay;
    outPC->weight        = s_tm.active.godrayWeight;
    outPC->threshold     = s_tm.active.godrayThreshold;
    outPC->maxLuminance  = s_tm.active.godrayMaxLum;
    outPC->radialFalloff = s_tm.active.godrayRadialFalloff;
    outPC->sampleCount   = s_tm.active.godraySamples;
    uint32_t f = 2u; /* reversedZ */
    if ((s_tm.active.tonemap.flags & 1u) != 0u) f |= 1u;
    if (s_tm.active.godraySkyOnly)   f |= 4u;
    if (s_tm.active.godrayIgnJitter) f |= 8u;
    if (isLinearZ)                   f |= 16u;
    outPC->flags = f;
    return qtrue;
}

void VK_SofiaTonemap_ResetAutoExposure(void)
{
    s_tm.aeSnapReset = true;
}

qboolean VK_SofiaTonemap_GetAutoExposureParams(float deltaTime, sofiaAutoExpPC_t *outPC)
{
    if (!outPC || !s_tm.initialized || s_tm.bypassCompare || !s_tm.active.autoExpEnabled) {
        return qfalse;
    }
    memset(outPC, 0, sizeof(*outPC));
    float range = s_tm.active.aeMaxLogLum - s_tm.active.aeMinLogLum;
    if (range < 0.5f) range = 0.5f;
    outPC->minLogLum      = s_tm.active.aeMinLogLum;
    outPC->invLogLumRange = 1.0f / range;
    outPC->deltaTime      = (deltaTime < 0.001f) ? 0.001f : ((deltaTime > 0.1f) ? 0.1f : deltaTime);
    outPC->speedUp        = s_tm.active.aeSpeedUp;
    outPC->speedDown      = s_tm.active.aeSpeedDown;
    outPC->lowPercent     = s_tm.active.aeLowPercent;
    outPC->highPercent    = s_tm.active.aeHighPercent;
    outPC->keyValue       = s_tm.active.aeKeyValue;
    outPC->minExposure    = s_tm.active.aeMinExposure;
    outPC->maxExposure    = s_tm.active.aeMaxExposure;
    outPC->flags          = (s_tm.active.tonemap.flags & 1u) ? 1u : 0u;
    if (s_tm.aeSnapReset) {
        outPC->flags |= 2u;
        s_tm.aeSnapReset = false;
    }
    return qtrue;
}

qboolean VK_SofiaTonemap_ShouldSuppressBuiltInShadows(void)
{
    return (s_tm.initialized && !s_tm.bypassCompare && s_tm.active.shadowMode != SOFIA_SHADOW_OFF)
               ? qtrue : qfalse;
}

uint32_t VK_SofiaTonemap_GetShadowMode(void)
{
    if (!s_tm.initialized || s_tm.bypassCompare) {
        return SOFIA_SHADOW_OFF;
    }
    return s_tm.active.shadowMode;
}

qboolean VK_SofiaTonemap_GetShadowConfig(
    uint32_t *outMode, uint32_t *outCsmRes, float *outCsmMaxDist,
    qboolean *outCastWorld, qboolean *outPlayerSelf, qboolean *outDenoise,
    uint32_t *outMaxEntities, float *outEntityMaxDist, float *outMinElevDeg)
{
    if (!s_tm.initialized || s_tm.bypassCompare || s_tm.active.shadowMode == SOFIA_SHADOW_OFF) {
        return qfalse;
    }
    if (outMode)        *outMode        = s_tm.active.shadowMode;
    if (outCsmRes)      *outCsmRes      = s_tm.active.csmRes;
    if (outCsmMaxDist)  *outCsmMaxDist  = s_tm.active.csmMaxDist;
    if (outCastWorld)   *outCastWorld   = s_tm.active.csmCastWorld ? qtrue : qfalse;
    if (outPlayerSelf)  *outPlayerSelf  = s_tm.active.playerSelfShadow ? qtrue : qfalse;
    if (outDenoise)     *outDenoise     = s_tm.active.shadowDenoise ? qtrue : qfalse;
    if (outMaxEntities) *outMaxEntities = (uint32_t)(s_tm.active.maxShadowEntities > 16 ? 16 : (s_tm.active.maxShadowEntities < 1 ? 1 : s_tm.active.maxShadowEntities));
    if (outEntityMaxDist)*outEntityMaxDist = s_tm.active.entityMaxDist;
    if (outMinElevDeg)  *outMinElevDeg  = s_tm.active.minLightElevDeg;
    return qtrue;
}

void VK_SofiaTonemap_FillShadowUBOParams(sofiaShadowUBO_t *outUBO)
{
    if (!outUBO) return;
    outUBO->csmTexelSizes[3] = s_tm.active.normalBias;
    outUBO->pcssParams[0]    = s_tm.active.pcssLightSize;
    outUBO->pcssParams[1]    = s_tm.active.pcfRadius;
    outUBO->pcssParams[2]    = s_tm.active.depthBias;
    outUBO->pcssParams[3]    = 0.12f;
    outUBO->sscsParams[0]    = s_tm.active.sscsLength;
    outUBO->sscsParams[1]    = s_tm.active.sscsThickness;
    outUBO->sscsParams[2]    = s_tm.active.sscsBias;
    outUBO->sscsParams[3]    = s_tm.active.sscsStrength;
    outUBO->sscsExtra[0]     = s_tm.active.sscsMaxDist;
    outUBO->sscsExtra[1]     = (float)s_tm.active.sscsSteps;
    if (s_tm.active.pcssEnabled) outUBO->shadowFlags |= 8u;
}

void VK_SofiaTonemap_DrawImGuiTab(void)
{
#if USE_SOFIA_IMGUI
    static const char *kModes[] = {
        "0: Vanilla 1:1 (Clamp)",
        "1: Extended Reinhard",
        "2: ACES Fitted",
        "3: AgX",
        "4: Khronos PBR Neutral"
    };

    bool hasMapOverride = !s_tm.currentMap.empty() && s_tm.perMap.count(s_tm.currentMap) > 0;
    ImGui::Text("Map: %s (%s)",
        s_tm.currentMap.empty() ? "<menu>" : s_tm.currentMap.c_str(),
        hasMapOverride ? "Custom Map Profile" : "Using Global Default");

    ImGui::Checkbox("Auto-load per-map profile", &s_tm.autoLoadPerMap);
    ImGui::SameLine();
    ImGui::Checkbox("A/B Vanilla Bypass", &s_tm.bypassCompare);
    ImGui::Separator();

    if (ImGui::CollapsingHeader("Ambient Occlusion (GTAO / SSAO)")) {
        static const char *kAoModes[] = {
            "0: Off",
            "1: SSAO (Hemisphere)",
            "2: GTAO (Horizon-Based)",
            "3: GTAO + SSGI (Diffuse Bounce)"
        };
        int aoMode = (int)s_tm.active.aoMode;
        if (aoMode < 0 || aoMode > 3) aoMode = 0;
        if (ImGui::Combo("AO Mode", &aoMode, kAoModes, 4)) {
            s_tm.active.aoMode = (uint32_t)aoMode;
        }
        if (s_tm.active.aoMode != SOFIA_AO_OFF) {
            ImGui::Checkbox("Half-Res AO", &s_tm.active.aoHalfRes);
            ImGui::SameLine();
            ImGui::Checkbox("Colored Multi-Bounce", &s_tm.active.aoMultiBounce);
            ImGui::SameLine();
            if (ImGui::Checkbox("Debug View (AO Only)", &s_tm.active.aoDebugView)) {
                if (s_tm.active.aoDebugView) s_tm.active.ssgiDebugView = false;
            }
            ImGui::Checkbox("Hide Behind Smoke / Translucents (Pre-Translucent)", &s_tm.active.aoPreTranslucent);
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Applies SSAO/GTAO/SSGI before smoke, explosions, fire, and particles so wall AO never bleeds through smoke clouds.");
            }
            ImGui::SameLine();
            ImGui::TextDisabled("(Opaque: %d | Translucent/Smoke: %d surfs)", s_splitOpaqueSurfs, s_splitTransSurfs);

            ImGui::SliderFloat("AO Strength",         &s_tm.active.tonemap.aoStrength,     0.0f, 2.0f,   "%.2f");
            ImGui::SliderFloat("Radius (units)",      &s_tm.active.aoRadius,               8.0f, 128.0f, "%.1f");
            ImGui::SliderFloat("Intensity",           &s_tm.active.aoIntensity,            0.1f, 3.0f,   "%.2f");
            ImGui::SliderFloat("Power",               &s_tm.active.aoPower,                0.5f, 4.0f,   "%.2f");
            ImGui::SliderFloat("Lightmap Protection", &s_tm.active.tonemap.aoLightProtect, 0.0f, 2.0f,   "%.2f");

            if (ImGui::TreeNode("Advanced AO & Denoiser")) {
                if (s_tm.active.aoMode == SOFIA_AO_GTAO) {
                    ImGui::SliderInt("GTAO Slices",          &s_tm.active.aoSlices, 1, 6);
                    ImGui::SliderInt("GTAO Steps / Slice",   &s_tm.active.aoSteps,  2, 8);
                } else {
                    ImGui::SliderInt("SSAO Samples",         &s_tm.active.aoSsaoSamples, 4, 48);
                }
                ImGui::SliderFloat("Bias",                 &s_tm.active.aoBias,            0.0f, 8.0f,    "%.2f");
                ImGui::SliderFloat("Falloff Start",        &s_tm.active.aoFalloffStart,    0.1f, 0.95f,   "%.2f");
                ImGui::SliderFloat("Max Distance",         &s_tm.active.aoMaxDistance,     256.0f, 8192.0f, "%.0f");
                ImGui::SliderFloat("Viewmodel Cutoff",     &s_tm.active.aoViewmodelCutoff, 0.0f, 0.35f,   "%.3f");
                ImGui::SliderInt("Blur Radius",            &s_tm.active.aoBlurRadius,      1, 6);
                ImGui::SliderFloat("Depth Edge Sharpness", &s_tm.active.aoDepthSharpness,  5.0f, 100.0f,  "%.1f");
                ImGui::TreePop();
            }
            if (s_tm.active.aoMode == SOFIA_AO_GTAO_SSGI && ImGui::TreeNode("SSGI Diffuse Bounce")) {
                ImGui::SliderFloat("SSGI Bounce Strength", &s_tm.active.tonemap.ssgiStrength,     0.0f, 2.5f, "%.2f");
                ImGui::SliderFloat("SSGI Radius (units)",  &s_tm.active.ssgiRadius,               32.0f, 256.0f, "%.1f");
                ImGui::SliderFloat("SSGI Thickness",       &s_tm.active.ssgiThickness,            8.0f, 128.0f, "%.1f");
                ImGui::SliderFloat("Bounce Saturation",    &s_tm.active.ssgiSaturation,           0.5f, 2.0f, "%.2f");
                ImGui::SliderFloat("Max Bounce Lum",       &s_tm.active.ssgiMaxBounceLum,         0.5f, 8.0f, "%.2f");
                ImGui::SliderFloat("Sky Bounce",           &s_tm.active.ssgiSkyIntensity,         0.0f, 1.0f, "%.2f");
                ImGui::SliderFloat("Light Protect",        &s_tm.active.tonemap.ssgiLightProtect, 0.0f, 1.5f, "%.2f");
                ImGui::SliderFloat("Albedo Modulation",    &s_tm.active.tonemap.ssgiAlbedoMod,    0.0f, 1.0f, "%.2f");
                ImGui::SliderInt("GI Blur Radius",         &s_tm.active.ssgiBlurRadius,           1, 6);
                ImGui::SliderFloat("GI Edge Sharpness",    &s_tm.active.ssgiDepthSharpness,       5.0f, 60.0f, "%.1f");
                ImGui::Checkbox("2-Pass A-Trous Smooth",   &s_tm.active.ssgiHighQualityBlur);
                ImGui::SameLine();
                if (ImGui::Checkbox("Debug GI Bounce",     &s_tm.active.ssgiDebugView)) {
                    if (s_tm.active.ssgiDebugView) s_tm.active.aoDebugView = false;
                }
                ImGui::TreePop();
            }
        }
    }

    if (ImGui::CollapsingHeader("Tonemapping", ImGuiTreeNodeFlags_DefaultOpen)) {
        int mode = (int)s_tm.active.tonemap.mode;
        if (mode < 0 || mode > 4) mode = 0;
        if (ImGui::Combo("Tonemap Operator", &mode, kModes, 5)) {
            s_tm.active.tonemap.mode = (uint32_t)mode;
        }
        ImGui::SliderFloat("Tonemap Strength", &s_tm.active.tonemap.tonemapStrength, 0.0f, 1.0f, "%.2f");
        ImGui::SliderFloat("Exposure (EV)",    &s_tm.active.tonemap.exposure,       -3.0f, 3.0f, "%.2f");
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Acts as EV Compensation when Auto-Exposure is enabled");
        }
        if (s_tm.active.tonemap.mode == 1u) {
            ImGui::SliderFloat("White Point",  &s_tm.active.tonemap.whitePoint,      1.0f, 12.0f, "%.2f");
        }
        ImGui::SliderFloat("Contrast",         &s_tm.active.tonemap.contrast,        0.5f, 1.6f, "%.2f");
        ImGui::SliderFloat("Saturation",       &s_tm.active.tonemap.saturation,      0.0f, 1.8f, "%.2f");
        ImGui::SliderFloat("Shadow Lift",      &s_tm.active.tonemap.lift,           -0.08f, 0.08f, "%.3f");
        ImGui::ColorEdit3("Map Tint",           s_tm.active.tonemap.tint);

        bool linearize = (s_tm.active.tonemap.flags & 1u) != 0u;
        bool dither    = (s_tm.active.tonemap.flags & 2u) != 0u;
        if (ImGui::Checkbox("Linearize Gamma-Space Scene", &linearize)) {
            s_tm.active.tonemap.flags = (s_tm.active.tonemap.flags & ~1u) | (linearize ? 1u : 0u);
        }
        ImGui::SameLine();
        if (ImGui::Checkbox("8-bit IGN Dithering", &dither)) {
            s_tm.active.tonemap.flags = (s_tm.active.tonemap.flags & ~2u) | (dither ? 2u : 0u);
        }
    }

    if (ImGui::CollapsingHeader("Dual-Filter Bloom", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("Enable Bloom",        &s_tm.active.bloomEnabled);
        ImGui::BeginDisabled(!s_tm.active.bloomEnabled);
        ImGui::SliderFloat("Bloom Strength",   &s_tm.active.tonemap.bloomStrength, 0.0f, 0.5f, "%.3f");
        ImGui::SliderFloat("Threshold",        &s_tm.active.bloomThreshold,        0.2f, 3.0f, "%.2f");
        ImGui::SliderFloat("Soft Knee",        &s_tm.active.bloomKnee,             0.0f, 1.0f, "%.2f");
        ImGui::SliderFloat("Filter Radius",    &s_tm.active.bloomRadius,           0.25f, 2.5f, "%.2f");
        ImGui::SliderFloat("Firefly Clamp",    &s_tm.active.bloomMaxLuma,          1.0f, 20.0f, "%.1f");
        ImGui::SliderFloat("Bloom Desat",      &s_tm.active.tonemap.bloomDesat,    0.0f, 1.0f, "%.2f");
        ImGui::Separator();
        ImGui::TextUnformatted("Anamorphic Streaks");
        ImGui::SliderFloat("Anamorphic Strength", &s_tm.active.anamorphicStrength, 0.0f, 1.0f, "%.2f");
        if (ImGui::Button("Off")) {
            s_tm.active.anamorphicStrength = 0.0f;
        }
        ImGui::SameLine();
        if (ImGui::Button("Subtle WWII")) {
            s_tm.active.anamorphicStrength       = 0.30f;
            s_tm.active.anamorphicStretch        = 2.8f;
            s_tm.active.anamorphicVertTightness  = 0.50f;
            s_tm.active.anamorphicThresholdBoost = 0.35f;
            s_tm.active.anamorphicTint[0]        = 1.05f;
            s_tm.active.anamorphicTint[1]        = 0.95f;
            s_tm.active.anamorphicTint[2]        = 0.85f;
        }
        ImGui::SameLine();
        if (ImGui::Button("Panavision Blue")) {
            s_tm.active.anamorphicStrength       = 0.55f;
            s_tm.active.anamorphicStretch        = 4.2f;
            s_tm.active.anamorphicVertTightness  = 0.42f;
            s_tm.active.anamorphicThresholdBoost = 0.35f;
            s_tm.active.anamorphicTint[0]        = 0.65f;
            s_tm.active.anamorphicTint[1]        = 0.85f;
            s_tm.active.anamorphicTint[2]        = 1.25f;
        }
        ImGui::SameLine();
        if (ImGui::Button("Paranormal")) {
            s_tm.active.anamorphicStrength       = 0.65f;
            s_tm.active.anamorphicStretch        = 5.0f;
            s_tm.active.anamorphicVertTightness  = 0.35f;
            s_tm.active.anamorphicThresholdBoost = 0.65f;
            s_tm.active.anamorphicTint[0]        = 0.70f;
            s_tm.active.anamorphicTint[1]        = 0.95f;
            s_tm.active.anamorphicTint[2]        = 1.35f;
        }
        ImGui::SliderFloat("Horizontal Stretch",     &s_tm.active.anamorphicStretch,        1.0f,  8.0f, "%.2f");
        ImGui::SliderFloat("Vertical Tightness",     &s_tm.active.anamorphicVertTightness,  0.15f, 1.0f, "%.2f");
        ImGui::SliderFloat("Streak Threshold Boost", &s_tm.active.anamorphicThresholdBoost, 0.0f,  3.0f, "%.2f");
        ImGui::ColorEdit3("Streak Tint",             s_tm.active.anamorphicTint);
        ImGui::Checkbox("Spectral Chroma Tails",     &s_tm.active.anamorphicChromaTails);
        ImGui::SameLine();
        ImGui::Checkbox("Pure Anamorphic (Replace Round Glow)", &s_tm.active.anamorphicPureMode);
        ImGui::EndDisabled();
    }

    if (ImGui::CollapsingHeader("Anti-Aliasing", ImGuiTreeNodeFlags_DefaultOpen)) {
        static const char *kAAModes[] = {"Off", "FXAA 3.11 (1-pass)", "SMAA 1x (3-pass)"};
        int aa = (int)s_tm.active.aaMode;
        if (aa < 0 || aa > 2) aa = 0;
        if (ImGui::Combo("AA Mode", &aa, kAAModes, 3)) {
            s_tm.active.aaMode = (uint32_t)aa;
        }
        if (s_tm.active.aaMode == SOFIA_AA_FXAA) {
            ImGui::SliderFloat("Subpixel Softness", &s_tm.active.fxaa.subpixQuality,    0.0f, 1.0f, "%.2f");
            ImGui::SliderFloat("Edge Threshold",    &s_tm.active.fxaa.edgeThreshold,    0.063f, 0.25f, "%.3f");
            ImGui::SliderFloat("Dark Cutoff",       &s_tm.active.fxaa.edgeThresholdMin, 0.031f, 0.083f, "%.4f");
        } else if (s_tm.active.aaMode == SOFIA_AA_SMAA) {
            bool colorDetect = (s_tm.active.smaa.flags & 1u) != 0u;
            if (ImGui::Checkbox("Color Edge Detect (vs Luma)", &colorDetect)) {
                s_tm.active.smaa.flags = colorDetect ? 1u : 0u;
            }
            ImGui::SliderFloat("Edge Threshold",   &s_tm.active.smaa.threshold,      0.04f, 0.20f, "%.3f");
            ImGui::SliderInt("Max Search Steps",   &s_tm.active.smaa.maxSearchSteps, 4, 32);
            ImGui::SliderFloat("Corner Rounding",  &s_tm.active.smaa.cornerRounding, 0.0f, 1.0f, "%.2f");
        }
    }

    if (ImGui::CollapsingHeader("Upscaling & Sharpening (FSR 1.0 / CAS)", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (s_tm.inW > 0u && s_tm.outW > 0u) {
            int pct = (int)((100.0f * (float)s_tm.inW / (float)s_tm.outW) + 0.5f);
            const char *status = s_tm.easuActive ? "FSR 1.0 EASU Active" : "Bypassed - Native / SSAA";
            ImGui::Text("Internal: %ux%u (%d%%) -> Display: %ux%u [%s]",
                        s_tm.inW, s_tm.inH, pct, s_tm.outW, s_tm.outH, status);
        }
        cvar_t *cvScale = ri.Cvar_Get("r_sofiaRenderScale", "1.0", 0);
        if (cvScale) {
            float v = cvScale->value;
            if (ImGui::SliderFloat("Render Scale", &v, 0.50f, 2.00f, "%.2f")) {
                char buf[32];
                snprintf(buf, sizeof(buf), "%.2f", v);
                ri.Cvar_Set("r_sofiaRenderScale", buf);
            }
            if (ImGui::Button("Perf (59%)"))       { ri.Cvar_Set("r_sofiaRenderScale", "0.59"); } ImGui::SameLine();
            if (ImGui::Button("Balanced (67%)"))   { ri.Cvar_Set("r_sofiaRenderScale", "0.67"); } ImGui::SameLine();
            if (ImGui::Button("Quality (77%)"))    { ri.Cvar_Set("r_sofiaRenderScale", "0.77"); } ImGui::SameLine();
            if (ImGui::Button("Ultra Qual (85%)")) { ri.Cvar_Set("r_sofiaRenderScale", "0.85"); } ImGui::SameLine();
            if (ImGui::Button("Native (100%)"))    { ri.Cvar_Set("r_sofiaRenderScale", "1.00"); } ImGui::SameLine();
            if (ImGui::Button("SSAA (125%)"))      { ri.Cvar_Set("r_sofiaRenderScale", "1.25"); }
        }
        static const char *kUpscalers[] = { "0: Bilinear", "1: FSR 1.0 (EASU)" };
        int upMode = (int)s_tm.active.upscalerMode;
        if (upMode < 0 || upMode > 1) upMode = 0;
        if (ImGui::Combo("Upscaler Mode", &upMode, kUpscalers, 2)) {
            s_tm.active.upscalerMode = (uint32_t)upMode;
        }
        static const char *kSharpeners[] = { "0: Off", "1: FidelityFX CAS (9-tap)", "2: FSR 1.0 RCAS (5-tap)" };
        int shMode = (int)s_tm.active.cas.sharpenMode;
        if (shMode < 0 || shMode > 2) shMode = 0;
        if (ImGui::Combo("Sharpener Mode", &shMode, kSharpeners, 3)) {
            s_tm.active.cas.sharpenMode = (uint32_t)shMode;
            s_tm.active.casEnabled = (shMode == SOFIA_SHARPEN_CAS);
        }
        if (s_tm.active.cas.sharpenMode == SOFIA_SHARPEN_CAS) {
            ImGui::SliderFloat("CAS Sharpness", &s_tm.active.cas.casSharpness, 0.0f, 1.0f, "%.2f");
        } else if (s_tm.active.cas.sharpenMode == SOFIA_SHARPEN_RCAS) {
            ImGui::SliderFloat("RCAS Sharpness", &s_tm.active.cas.rcasSharpness, 0.0f, 1.0f, "%.2f");
            ImGui::Checkbox("RCAS Denoise", &s_tm.active.rcasDenoise);
        }
    }

    if (ImGui::CollapsingHeader("Auto-Exposure (Compute)")) {
        bool aeWas = s_tm.active.autoExpEnabled;
        if (ImGui::Checkbox("Enable Auto-Exposure", &s_tm.active.autoExpEnabled)) {
            if (!aeWas && s_tm.active.autoExpEnabled) {
                s_tm.aeSnapReset = true;
            }
        }
        if (s_tm.active.autoExpEnabled) {
            ImGui::SliderFloat("Min Exposure",     &s_tm.active.aeMinExposure, 0.05f, 2.0f, "%.2f");
            ImGui::SliderFloat("Max Exposure",     &s_tm.active.aeMaxExposure, 0.5f,  8.0f, "%.2f");
            ImGui::SliderFloat("Key Value",        &s_tm.active.aeKeyValue,    0.08f, 0.35f, "%.2f");
            ImGui::SliderFloat("Adapt Up Speed",   &s_tm.active.aeSpeedUp,     0.2f,  10.0f, "%.2f");
            ImGui::SliderFloat("Adapt Down Speed", &s_tm.active.aeSpeedDown,   0.2f,  10.0f, "%.2f");
            ImGui::SliderFloat("Low Percentile",   &s_tm.active.aeLowPercent,  0.0f,  0.5f, "%.2f");
            ImGui::SliderFloat("High Percentile",  &s_tm.active.aeHighPercent, 0.5f,  1.0f, "%.2f");
            if (ImGui::TreeNode("Advanced Auto-Exposure")) {
                ImGui::SliderFloat("Min Log Lum", &s_tm.active.aeMinLogLum, -12.0f, 0.0f, "%.1f");
                ImGui::SliderFloat("Max Log Lum", &s_tm.active.aeMaxLogLum,  0.5f,  8.0f, "%.1f");
                ImGui::TreePop();
            }
            if (ImGui::Button("Snap Exposure Now")) {
                s_tm.aeSnapReset = true;
            }
        }
    }

    if (ImGui::CollapsingHeader("Shadows (CSM + Entity Atlas + SSCS)")) {
        static const char *kShadowModes[] = {
            "0: Off (Built-in Vanilla Shadows)",
            "1: SSCS Contact Shadows Only",
            "2: Entity Shadow Atlas + SSCS",
            "3: Sun CSM + SSCS",
            "4: Hybrid (Sun CSM + Entity Atlas + SSCS)"
        };
        int sm = (int)s_tm.active.shadowMode;
        if (sm < 0 || sm > 4) sm = 0;
        if (ImGui::Combo("Shadow Mode", &sm, kShadowModes, 5)) {
            s_tm.active.shadowMode = (uint32_t)sm;
        }
        if (s_tm.active.shadowMode != SOFIA_SHADOW_OFF) {
            ImGui::TextDisabled("Built-in game shadows automatically suppressed (non-destructive)");
            ImGui::SliderFloat("Shadow Intensity",        &s_tm.active.shadowIntensity,       0.0f, 1.0f, "%.2f");
            ImGui::SliderFloat("Lightmap Protection",     &s_tm.active.shadowLightmapProtect, 0.0f, 1.5f, "%.2f");
            ImGui::ColorEdit3("Shadow Tint",              s_tm.active.shadowTint);
            ImGui::Checkbox("Denoise Shadow Mask",        &s_tm.active.shadowDenoise);
            ImGui::SameLine();
            ImGui::Checkbox("Debug Shadow Mask",          &s_tm.active.shadowDebugView);
            ImGui::Checkbox("Player Self-Shadow",         &s_tm.active.playerSelfShadow);

            if (s_tm.active.shadowMode == SOFIA_SHADOW_SUN_CSM || s_tm.active.shadowMode == SOFIA_SHADOW_HYBRID) {
                if (ImGui::TreeNode("Sun CSM & PCSS")) {
                    ImGui::SliderFloat("CSM Max Distance",    &s_tm.active.csmMaxDist,    600.0f, 4800.0f, "%.0f");
                    ImGui::Checkbox("Cast Static BSP World",  &s_tm.active.csmCastWorld);
                    ImGui::Checkbox("PCSS Soft Penumbra",     &s_tm.active.pcssEnabled);
                    ImGui::SliderFloat("PCSS Light Size",     &s_tm.active.pcssLightSize, 0.5f,   6.0f,    "%.2f");
                    ImGui::SliderFloat("PCF Filter Radius",   &s_tm.active.pcfRadius,     0.5f,   4.0f,    "%.2f");
                    ImGui::SliderFloat("Normal-Offset Bias",  &s_tm.active.normalBias,    0.0f,   5.0f,    "%.2f");
                    ImGui::SliderFloat("Depth Bias",          &s_tm.active.depthBias,     0.0f,   0.005f,  "%.5f");
                    ImGui::TreePop();
                }
            }
            if (s_tm.active.shadowMode == SOFIA_SHADOW_ENTITY_ATLAS || s_tm.active.shadowMode == SOFIA_SHADOW_HYBRID) {
                if (ImGui::TreeNode("Dynamic Entity Atlas (Lightgrid)")) {
                    ImGui::SliderInt("Max Shadow Entities",   &s_tm.active.maxShadowEntities, 1, 16);
                    ImGui::SliderFloat("Entity Max Distance", &s_tm.active.entityMaxDist,     300.0f, 2400.0f, "%.0f");
                    ImGui::SliderFloat("Min Light Elev (deg)",&s_tm.active.minLightElevDeg,   20.0f,  80.0f,   "%.1f");
                    ImGui::TreePop();
                }
            }
            if (ImGui::TreeNode("Screen-Space Contact Shadows (SSCS)")) {
                ImGui::Checkbox("Enable SSCS",                &s_tm.active.sscsEnabled);
                ImGui::SliderFloat("SSCS Strength",           &s_tm.active.sscsStrength,  0.0f, 1.0f,   "%.2f");
                ImGui::SliderFloat("SSCS Length (units)",     &s_tm.active.sscsLength,    4.0f, 64.0f,  "%.1f");
                ImGui::SliderFloat("SSCS Thickness",          &s_tm.active.sscsThickness, 2.0f, 40.0f,  "%.1f");
                ImGui::SliderFloat("SSCS Bias",               &s_tm.active.sscsBias,      0.05f, 2.0f,  "%.2f");
                ImGui::SliderFloat("SSCS Max Distance",       &s_tm.active.sscsMaxDist,   200.0f, 2000.0f, "%.0f");
                ImGui::SliderInt("SSCS Steps",                &s_tm.active.sscsSteps,     6, 20);
                ImGui::TreePop();
            }
        }
    }

    if (ImGui::CollapsingHeader("Atmosphere: Sun, Height Fog & God Rays")) {
        static const char *kSunModes[] = {
            "0: Auto (Engine Sun)",
            "1: Manual World Angle",
            "2: Fixed Screen UV"
        };
        int sm = (int)s_tm.active.sunMode;
        if (sm < 0 || sm > 2) sm = 0;
        if (ImGui::Combo("Sun Mode", &sm, kSunModes, 3)) {
            s_tm.active.sunMode = (uint32_t)sm;
        }
        if (s_tm.active.sunMode == SOFIA_SUN_MANUAL) {
            ImGui::SliderFloat("Sun Azimuth (deg)",   &s_tm.active.sunAzimuthDeg,   0.0f, 360.0f, "%.1f");
            ImGui::SliderFloat("Sun Elevation (deg)", &s_tm.active.sunElevationDeg, 5.0f, 85.0f,  "%.1f");
            if (ImGui::Button("Set Sun to Current Look Dir")) {
                float az = atan2f(s_tm.camFwd[1], s_tm.camFwd[0]) * (180.0f / 3.14159265f);
                if (az < 0.0f) az += 360.0f;
                float el = asinf(fmaxf(-1.0f, fminf(1.0f, s_tm.camFwd[2]))) * (180.0f / 3.14159265f);
                if (el < 5.0f) el = 5.0f;
                if (el > 85.0f) el = 85.0f;
                s_tm.active.sunAzimuthDeg   = az;
                s_tm.active.sunElevationDeg = el;
            }
        } else if (s_tm.active.sunMode == SOFIA_SUN_FIXED_UV) {
            ImGui::SliderFloat2("Fixed Sun UV", s_tm.active.sunFixedUV, 0.0f, 1.0f, "%.2f");
        }

        ImGui::Separator();
        ImGui::Checkbox("Enable Height Fog", &s_tm.active.fogEnabled);
        ImGui::SameLine();
        if (ImGui::Checkbox("Debug Fog Mask", &s_tm.active.fogDebugView)) {
            if (s_tm.active.fogDebugView) s_tm.active.godrayDebugView = false;
        }
        if (s_tm.active.fogEnabled) {
            ImGui::SliderFloat("Base Height (World Z)", &s_tm.active.fogBaseHeight, -2048.0f, 2048.0f, "%.1f");
            ImGui::SameLine();
            if (ImGui::Button("Set to Feet")) {
                s_tm.active.fogBaseHeight = s_tm.camOrigin[2] - 56.0f;
            }
            ImGui::SliderFloat("Height Falloff (u)",   &s_tm.active.fogFalloffHeight,   32.0f, 2048.0f, "%.1f");
            ImGui::SliderFloat("Height Fog Density",   &s_tm.active.fogHeightDensity,   0.0f,  0.005f,  "%.5f");
            ImGui::SliderFloat("Distance Haze",        &s_tm.active.fogDistDensity,     0.0f,  0.002f,  "%.5f");
            ImGui::SliderFloat("Start Distance (u)",   &s_tm.active.fogStartDist,       0.0f,  2048.0f, "%.0f");
            ImGui::SliderFloat("Max Fog Opacity",      &s_tm.active.fogMaxOpacity,      0.0f,  1.0f,    "%.2f");
            ImGui::SliderFloat("Sky Horizon Haze",     &s_tm.active.skyHazeStrength,    0.0f,  1.0f,    "%.2f");
            ImGui::SliderFloat("Sky Haze Height",      &s_tm.active.skyHazeHeight,      0.05f, 0.60f,   "%.2f");
            ImGui::ColorEdit3("Fog Color",             s_tm.active.fogColor);
            ImGui::ColorEdit3("Sun Scatter Color",     s_tm.active.sunScatterColor);
            ImGui::SliderFloat("Sun Scatter Strength", &s_tm.active.sunScatterStrength, 0.0f,  2.0f,    "%.2f");
            ImGui::SliderFloat("Sun Scatter Power",    &s_tm.active.sunScatterPower,    2.0f,  32.0f,   "%.1f");
            ImGui::SliderFloat("Drifting Mist Noise",  &s_tm.active.mistNoiseStrength,  0.0f,  1.0f,    "%.2f");
            ImGui::SliderFloat("Mist Scale",           &s_tm.active.mistNoiseScale,     0.0005f, 0.01f, "%.4f");
            ImGui::SliderFloat("Wind Speed",           &s_tm.active.mistWindSpeed,      0.0f,  64.0f,   "%.1f");
        }

        ImGui::Separator();
        ImGui::Checkbox("Enable God Rays", &s_tm.active.godraysEnabled);
        ImGui::SameLine();
        if (ImGui::Checkbox("Debug Shafts", &s_tm.active.godrayDebugView)) {
            if (s_tm.active.godrayDebugView) s_tm.active.fogDebugView = false;
        }
        if (s_tm.active.godraysEnabled) {
            ImGui::SliderFloat("Shaft Intensity",  &s_tm.active.godrayIntensity,     0.0f,  2.5f,  "%.2f");
            ImGui::ColorEdit3("Shaft Tint",        s_tm.active.godrayTint);
            ImGui::SliderFloat("Density (Length)", &s_tm.active.godrayDensity,       0.2f,  1.5f,  "%.2f");
            ImGui::SliderFloat("Decay",            &s_tm.active.godrayDecay,         0.85f, 0.99f, "%.3f");
            ImGui::SliderFloat("Weight",           &s_tm.active.godrayWeight,        0.05f, 1.0f,  "%.2f");
            ImGui::Checkbox("Sky Only Mask",       &s_tm.active.godraySkyOnly);
            ImGui::SameLine();
            ImGui::Checkbox("IGN Jitter",          &s_tm.active.godrayIgnJitter);
            ImGui::SliderFloat("Window Threshold", &s_tm.active.godrayThreshold,     0.1f,  2.0f,  "%.2f");
            ImGui::SliderFloat("Radial Falloff",   &s_tm.active.godrayRadialFalloff, 0.2f,  1.5f,  "%.2f");
            ImGui::SliderFloat("Max Luminance",    &s_tm.active.godrayMaxLum,        1.0f,  10.0f, "%.1f");
            ImGui::SliderInt("Samples",            &s_tm.active.godraySamples,       16,    64);
        }
    }

    if (ImGui::CollapsingHeader("Lens & Film Effects (CA / Vignette / Grain)")) {
        ImGui::SliderFloat("Radial CA Strength",  &s_tm.active.cas.caStrength,         0.0f, 1.0f, "%.2f");
        ImGui::SliderFloat("CA Center Deadzone",  &s_tm.active.cas.caDeadzone,         0.0f, 0.9f, "%.2f");
        ImGui::Checkbox("CA Pulse on Player Hit", &s_tm.active.caOnHit);
        if (s_tm.active.caOnHit) {
            ImGui::SliderFloat("Hit CA Strength", &s_tm.active.caHitStrength,          0.0f, 1.0f, "%.2f");
        }
        ImGui::Separator();
        ImGui::SliderFloat("Vignette Strength",   &s_tm.active.cas.vignetteStrength,   0.0f, 1.0f, "%.2f");
        ImGui::SliderFloat("Vignette Smoothness", &s_tm.active.cas.vignetteSmoothness, 0.1f, 1.0f, "%.2f");
        ImGui::SliderFloat("Vignette Roundness",  &s_tm.active.cas.vignetteRoundness,  0.0f, 1.0f, "%.2f");
        ImGui::Separator();
        ImGui::SliderFloat("35mm Film Grain",     &s_tm.active.cas.grainStrength,      0.0f, 0.25f, "%.3f");
        ImGui::SliderFloat("Highlight Protect",   &s_tm.active.cas.grainLumaProtect,   0.0f, 1.0f, "%.2f");
        ImGui::Checkbox("Colored Grain",          &s_tm.active.grainColored);
    }

    if (ImGui::Button("Save for Current Map") && !s_tm.currentMap.empty()) {
        s_tm.perMap[s_tm.currentMap] = s_tm.active;
        SofiaTonemap_SaveIni();
    }
    ImGui::SameLine();
    if (ImGui::Button("Save as Global Default")) {
        s_tm.globalDefault = s_tm.active;
        SofiaTonemap_SaveIni();
    }
    if (hasMapOverride) {
        ImGui::SameLine();
        if (ImGui::Button("Delete Map Override")) {
            s_tm.perMap.erase(s_tm.currentMap);
            s_tm.active = s_tm.globalDefault;
            SofiaTonemap_SaveIni();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset to Vanilla")) {
        s_tm.active = SofiaTonemap_MakeVanillaDefault();
    }

    ImGui::Separator();
    ImGui::TextDisabled("Live Vulkan Shader & Renderer Controls");
    {
        cvar_t *cvHdr = ri.Cvar_Get("r_hdr", "1", 0);
        if (cvHdr) {
            bool b = (cvHdr->integer != 0);
            if (ImGui::Checkbox("16-bit HDR Offscreen (r_hdr)", &b)) {
                ri.Cvar_Set("r_hdr", b ? "1" : "0");
            }
        }
        cvar_t *cvScale = ri.Cvar_Get("r_sofiaRenderScale", "1.0", 0);
        if (cvScale) {
            float v = cvScale->value;
            if (ImGui::SliderFloat("Render Scale (r_sofiaRenderScale)", &v, 0.5f, 2.0f, "%.2f")) {
                char buf[32];
                snprintf(buf, sizeof(buf), "%.2f", v);
                ri.Cvar_Set("r_sofiaRenderScale", buf);
            }
        }
        cvar_t *cvView = ri.Cvar_Get("r_sofiaViewDistScale", "1.25", 0);
        if (cvView) {
            float v = cvView->value;
            if (ImGui::SliderFloat("View Dist Scale (r_sofiaViewDistScale)", &v, 1.0f, 8.0f, "%.2f")) {
                char buf[32];
                snprintf(buf, sizeof(buf), "%.2f", v);
                ri.Cvar_Set("r_sofiaViewDistScale", buf);
            }
        }
        cvar_t *cvSoft = ri.Cvar_Get("r_sofiaSoftParticles", "1", 0);
        if (cvSoft) {
            bool b = (cvSoft->integer != 0);
            if (ImGui::Checkbox("Soft Particles (r_sofiaSoftParticles)", &b)) {
                ri.Cvar_Set("r_sofiaSoftParticles", b ? "1" : "0");
            }
        }
        cvar_t *cvGamma = ri.Cvar_Get("r_gamma", "1.0", 0);
        if (cvGamma) {
            float v = cvGamma->value;
            if (ImGui::SliderFloat("Gamma (r_gamma)", &v, 0.5f, 2.5f, "%.2f")) {
                char buf[32];
                snprintf(buf, sizeof(buf), "%.2f", v);
                ri.Cvar_Set("r_gamma", buf);
            }
        }
    }
#endif
}
