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

static_assert(sizeof(sofiaTonemapPC_t) == 64, "sofiaTonemapPC_t must match 64-byte TonemapPC");
static_assert(sizeof(sofiaBloomPC_t) == 32, "sofiaBloomPC_t must match 32-byte BloomPC");
static_assert(sizeof(sofiaCasPC_t) == 16, "sofiaCasPC_t must match 16-byte CasPC");
static_assert(sizeof(sofiaFxaaPC_t) == 32, "sofiaFxaaPC_t must match 32-byte FxaaPC");
static_assert(sizeof(sofiaSmaaPC_t) == 48, "sofiaSmaaPC_t must match 48-byte SmaaPC");
static_assert(sizeof(sofiaAoPC_t) == 64, "sofiaAoPC_t must match 64-byte AoPC");
static_assert(sizeof(sofiaAoBlurPC_t) == 32, "sofiaAoBlurPC_t must match 32-byte AoBlurPC");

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
    prof.cas.sharpness           = 0.25f;
    prof.cas.flags               = 1u;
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
    fprintf(fp, "casSharpness=%.4f\n", prof.cas.sharpness);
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
    fprintf(fp, "aoDebugView=%d\n\n", prof.aoDebugView ? 1 : 0);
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
        else if (!strcmp(key, "casSharpness")) cur.cas.sharpness = (float)atof(val);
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
    outPC->mipWeight     = s_tm.active.bloomMipWeight;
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
        outPC->invSrcSize[0] = 0.0f;
        outPC->invSrcSize[1] = 0.0f;
        outPC->sharpness     = 0.0f;
        outPC->flags         = 1u;
        return qfalse;
    }
    *outPC       = s_tm.active.cas;
    outPC->flags = (s_tm.active.tonemap.flags & 2u) ? 1u : 0u;
    return (s_tm.active.casEnabled && s_tm.active.cas.sharpness > 0.001f) ? qtrue : qfalse;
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
        outAoPC->sliceOrSampleCount = (s_tm.active.aoMode == SOFIA_AO_GTAO)
                                          ? s_tm.active.aoSlices
                                          : s_tm.active.aoSsaoSamples;
        outAoPC->stepsPerSlice      = s_tm.active.aoSteps;
        outAoPC->viewmodelCutoff    = s_tm.active.aoViewmodelCutoff;
    }
    if (outBlurPC) {
        memset(outBlurPC, 0, sizeof(*outBlurPC));
        outBlurPC->depthSharpness = s_tm.active.aoDepthSharpness;
        outBlurPC->blurRadius     = s_tm.active.aoBlurRadius;
    }
    return qtrue;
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
            "2: GTAO (Horizon-Based)"
        };
        int aoMode = (int)s_tm.active.aoMode;
        if (aoMode < 0 || aoMode > 2) aoMode = 0;
        if (ImGui::Combo("AO Mode", &aoMode, kAoModes, 3)) {
            s_tm.active.aoMode = (uint32_t)aoMode;
        }
        if (s_tm.active.aoMode != SOFIA_AO_OFF) {
            ImGui::Checkbox("Half-Res AO", &s_tm.active.aoHalfRes);
            ImGui::SameLine();
            ImGui::Checkbox("Colored Multi-Bounce", &s_tm.active.aoMultiBounce);
            ImGui::SameLine();
            ImGui::Checkbox("Debug View (AO Only)", &s_tm.active.aoDebugView);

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

    if (ImGui::CollapsingHeader("FidelityFX CAS Sharpening", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("Enable CAS", &s_tm.active.casEnabled);
        ImGui::BeginDisabled(!s_tm.active.casEnabled);
        ImGui::SliderFloat("Sharpness", &s_tm.active.cas.sharpness, 0.0f, 1.0f, "%.2f");
        ImGui::EndDisabled();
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
