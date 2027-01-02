#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../code/sofia/renderervk/vk_sofia_tonemap.h"

static void test_push_constant_sizes(void) {
    assert(sizeof(sofiaTonemapPC_t) == 80);
    assert(sizeof(sofiaBloomPC_t) == 64);
    assert(sizeof(sofiaCasPC_t) == 64);
    assert(sizeof(sofiaFsrEasuPC_t) == 64);
    assert(sizeof(sofiaFxaaPC_t) == 32);
    assert(sizeof(sofiaSmaaPC_t) == 48);
    assert(sizeof(sofiaAoPC_t) == 96);
    assert(sizeof(sofiaAoBlurPC_t) == 32);
    assert(sizeof(sofiaAutoExpPC_t) == 64);
    assert(sizeof(sofiaSceneMipPC_t) == 16);
    assert(sizeof(sofiaSsgiBlurPC_t) == 32);
    assert(sizeof(sofiaAtmosphereUBO_t) == 240);
    assert(sizeof(sofiaGodrayPC_t) == 48);
    assert(sizeof(sofiaShadowUBO_t) == 2080);
}

static void test_ini_roundtrip_fields(void) {
    const char *sample =
        "[m3l1]\n"
        "autoExpEnabled=1\n"
        "aeMinLogLum=-8.0000\n"
        "aeMaxLogLum=4.0000\n"
        "aeSpeedUp=3.0000\n"
        "aeSpeedDown=1.2000\n"
        "aeLowPercent=0.1500\n"
        "aeHighPercent=0.9500\n"
        "aeKeyValue=0.1800\n"
        "aeMinExposure=0.3500\n"
        "aeMaxExposure=3.0000\n"
        "caStrength=0.1200\n"
        "caDeadzone=0.4500\n"
        "vignetteStrength=0.2000\n"
        "vignetteSmoothness=0.5500\n"
        "vignetteRoundness=0.5000\n"
        "grainStrength=0.0350\n"
        "grainLumaProtect=0.6500\n"
        "grainColored=1\n"
        "ssgiStrength=0.6500\n"
        "ssgiRadius=128.0000\n"
        "ssgiHighQualityBlur=1\n"
        "upscalerMode=1\n"
        "sharpenMode=2\n"
        "rcasSharpness=0.7500\n"
        "rcasDenoise=1\n"
        "fogEnabled=1\n"
        "fogBaseHeight=64.00\n"
        "godraysEnabled=1\n"
        "godrayIntensity=0.7500\n"
        "anamorphicStrength=0.5500\n"
        "anamorphicStretch=4.2000\n"
        "anamorphicVertTightness=0.4200\n"
        "anamorphicThresholdBoost=0.3500\n"
        "anamorphicTint=0.6500 0.8500 1.2500\n"
        "anamorphicChromaTails=1\n"
        "anamorphicPureMode=0\n"
        "shadowMode=4\n"
        "csmMaxDist=2400.0\n"
        "shadowIntensity=0.720\n"
        "shadowLightmapProtect=0.550\n";

    int aeEnabled = 0, grainColored = 0;
    float caStrength = 0.0f, vigStrength = 0.0f, grainStrength = 0.0f, keyValue = 0.0f;
    char line[128];
    const char *p = sample;

    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        if (len >= sizeof(line)) len = sizeof(line) - 1;
        memcpy(line, p, len);
        line[len] = '\0';
        p = nl ? (nl + 1) : (p + len);

        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        const char *key = line;
        const char *val = eq + 1;
        if (!strcmp(key, "autoExpEnabled")) aeEnabled = atoi(val);
        else if (!strcmp(key, "aeKeyValue")) keyValue = (float)atof(val);
        else if (!strcmp(key, "caStrength")) caStrength = (float)atof(val);
        else if (!strcmp(key, "vignetteStrength")) vigStrength = (float)atof(val);
        else if (!strcmp(key, "grainStrength")) grainStrength = (float)atof(val);
        else if (!strcmp(key, "grainColored")) grainColored = atoi(val);
    }

    assert(aeEnabled == 1);
    assert(grainColored == 1);
    assert(keyValue > 0.179f && keyValue < 0.181f);
    assert(caStrength > 0.119f && caStrength < 0.121f);
    assert(vigStrength > 0.199f && vigStrength < 0.201f);
    assert(grainStrength > 0.0349f && grainStrength < 0.0351f);
}

static void test_fsr_easu_constants(void) {
    sofiaFsrEasuPC_t pc;
    VK_SofiaTonemap_FillFsrEasuConstants(1920u, 1080u, 3840u, 2160u, &pc);
    assert(pc.con0[0] > 0.499f && pc.con0[0] < 0.501f);
    assert(pc.con0[2] > -0.251f && pc.con0[2] < -0.249f);

    VK_SofiaTonemap_FillFsrEasuConstants(2646u, 1108u, 3440u, 1440u, &pc);
    float lastX = 3439.0f * pc.con0[0] + pc.con0[2];
    float expectedLastX = 2646.0f - 0.5f * (2646.0f / 3440.0f) - 0.5f;
    assert(lastX > expectedLastX - 0.01f && lastX < expectedLastX + 0.01f);
}

static void test_atmosphere_math(void) {
    float fwd[3]   = { 1.0f, 0.0f, 0.0f };
    float right[3] = { 0.0f, -1.0f, 0.0f };
    float up[3]    = { 0.0f, 0.0f, 1.0f };
    float sunFront[3]  = { 1.0f, 0.0f, 0.0f };
    float sunBehind[3] = { -1.0f, 0.0f, 0.0f };
    float uv[2], fade = 0.0f;

    VK_SofiaTonemap_ProjectSunToScreenUV(sunFront, fwd, right, up, 1.0f, 1.0f, uv, &fade);
    assert(fabsf(uv[0] - 0.5f) < 1e-4f && fabsf(uv[1] - 0.5f) < 1e-4f);
    assert(fade > 0.999f);

    VK_SofiaTonemap_ProjectSunToScreenUV(sunBehind, fwd, right, up, 1.0f, 1.0f, uv, &fade);
    assert(fade == 0.0f);

    float rf0 = VK_SofiaTonemap_HeightFogRayFactor(0.0f);
    float rfTiny = VK_SofiaTonemap_HeightFogRayFactor(1e-6f);
    float rfNeg = VK_SofiaTonemap_HeightFogRayFactor(-1e-6f);
    float rf5 = VK_SofiaTonemap_HeightFogRayFactor(5.0f);
    assert(isfinite(rf0) && fabsf(rf0 - 1.0f) < 1e-5f);
    assert(isfinite(rfTiny) && fabsf(rfTiny - 1.0f) < 1e-4f);
    assert(isfinite(rfNeg) && fabsf(rfNeg - 1.0f) < 1e-4f);
    assert(isfinite(rf5) && rf5 > 0.19f && rf5 < 0.21f);
}

static void test_shadow_math(void) {
    float splits[3];
    float center[3] = { 100.0f, 200.0f, 50.0f };
    float ldir[3]   = { 0.4f, 0.3f, 0.866f };
    float vp[16], texel = 0.0f;
    float curDir[3] = { 1.0f, 0.0f, 0.0f };
    float flatDir[3] = { 1.0f, 0.0f, 0.05f };
    int i;

    VK_SofiaTonemap_ComputeCsmSplits(4.0f, 2400.0f, 0.65f, splits);
    assert(splits[0] > 4.0f && splits[0] < splits[1] && splits[1] < splits[2] && splits[2] <= 2400.1f);

    VK_SofiaTonemap_BuildOrthoLightVP(center, ldir, 500.0f, 1200.0f, 3200.0f, 2048u, vp, &texel);
    assert(texel > 0.48f && texel < 0.49f);
    for (i = 0; i < 16; i++) {
        assert(isfinite(vp[i]));
    }

    VK_SofiaTonemap_SmoothLightDir(curDir, flatDir, 0.1f, 6.0f, 35.0f);
    assert(isfinite(curDir[0]) && isfinite(curDir[1]) && isfinite(curDir[2]));
    assert(curDir[2] > 0.1f);
}

int main(void) {
    test_push_constant_sizes();
    test_ini_roundtrip_fields();
    test_fsr_easu_constants();
    test_atmosphere_math();
    test_shadow_math();
    printf("test_sofia_post_ini: all checks passed\n");
    return 0;
}
