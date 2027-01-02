#version 450

layout(std430, push_constant) uniform TonemapPC {
    uint  mode;
    float exposure;
    float whitePoint;
    float gamma;

    float contrast;
    float saturation;
    float bloomStrength;
    float lift;

    vec3  tint;
    uint  flags;

    float tonemapStrength;
    float bloomDesat;
    float aoStrength;
    float aoLightProtect;

    float ssgiStrength;
    float ssgiLightProtect;
    float ssgiAlbedoMod;
    float ssgiPad;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uScene;
layout(set = 1, binding = 0) uniform sampler2D uBloom;
layout(set = 2, binding = 0) uniform sampler2D uAoTex;
layout(std430, set = 3, binding = 0) readonly buffer AutoExposureBuf {
    uint  histogram[256];
    float adaptedLuminance;
    float exposureMultiplier;
    float avgLuminance;
    uint  initialized;
} ae;
layout(set = 4, binding = 0) uniform sampler2D uGiTex;
layout(std140, set = 5, binding = 0) uniform AtmosphereUBO {
    vec4 camOriginAndZNear;
    vec4 camForwardAndZFar;
    vec4 camRightAndTanX;
    vec4 camUpAndTanY;

    vec4 sunDirAndAlign;
    vec4 sunScreenUVAndFade;

    vec4 fogColorAndDensity;
    vec4 sunScatterColorAndPower;
    vec4 heightParams;
    vec4 fogLimits;
    vec4 mistNoiseParams;

    vec4 godrayTintAndIntensity;
    uint atmoFlags;
    float pad0;
    float pad1;
    float pad2;

    vec4 shadowTintAndIntensity;
    vec4 shadowParams;
} atmo;
layout(set = 5, binding = 1) uniform sampler2D uSceneDepth;
layout(set = 5, binding = 2) uniform sampler2D uGodrayTex;
layout(set = 5, binding = 3) uniform sampler2D uShadowMask;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

vec3 tmReinhardExt(vec3 hdr, float wp) {
    float luma = dot(hdr, vec3(0.2126, 0.7152, 0.0722));
    float w2   = max(wp * wp, 1e-4);
    float num  = luma * (1.0 + luma / w2);
    float lOut = num / (1.0 + luma);
    return hdr * (lOut / max(luma, 1e-5));
}

vec3 tmACESFitted(vec3 hdr) {
    const mat3 ACESInput = mat3(
        0.59719, 0.07600, 0.02840,
        0.35458, 0.90834, 0.13383,
        0.04823, 0.01566, 0.83777
    );
    const mat3 ACESOutput = mat3(
         1.60475, -0.10208, -0.00327,
        -0.53108,  1.10813, -0.07276,
        -0.07367, -0.00605,  1.07602
    );
    vec3 v = ACESInput * hdr;
    vec3 a = v * (v + 0.0245786) - 0.000090537;
    vec3 b = v * (0.983729 * v + 0.4329510) + 0.238081;
    return clamp(ACESOutput * (a / b), 0.0, 1.0);
}

vec3 tmAgX(vec3 hdr) {
    const mat3 AgXMat = mat3(
        0.84247906, 0.04232824, 0.04237565,
        0.07843360, 0.87846864, 0.07843360,
        0.07922375, 0.07916613, 0.87914297
    );
    const mat3 AgXInv = mat3(
         1.19687900, -0.05289685, -0.05297163,
        -0.09802088,  1.15190313, -0.09804345,
        -0.09902974, -0.09896118,  1.15107367
    );
    const float minEv = -12.47393;
    const float maxEv =   4.026069;

    vec3 val = AgXMat * max(hdr, vec3(1e-10));
    val = clamp(log2(val), minEv, maxEv);
    val = (val - minEv) / (maxEv - minEv);

    vec3 x2 = val * val;
    vec3 x4 = x2 * x2;
    val = + 15.5     * x4 * x2
          - 40.14    * x4 * val
          + 31.96    * x4
          -  6.868   * x2 * val
          +  0.4298  * x2
          +  0.1191  * val
          -  0.00232;

    return clamp(AgXInv * val, 0.0, 1.0);
}

vec3 tmPBRNeutral(vec3 hdr) {
    const float startCompression = 0.8 - 0.04;
    const float desaturation     = 0.15;

    float x = min(hdr.r, min(hdr.g, hdr.b));
    float offset = x < 0.08 ? x - 6.25 * x * x : 0.04;
    vec3 c = hdr - offset;

    float peak = max(c.r, max(c.g, c.b));
    if (peak < startCompression) return c;

    const float d = 1.0 - startCompression;
    float newPeak = 1.0 - d * d / (peak + d - startCompression);
    c *= newPeak / peak;

    float g = 1.0 - 1.0 / (desaturation * (peak - newPeak) + 1.0);
    return mix(c, vec3(newPeak), g);
}

float atmoHash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float atmoValueNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = atmoHash21(i);
    float b = atmoHash21(i + vec2(1.0, 0.0));
    float c = atmoHash21(i + vec2(0.0, 1.0));
    float d = atmoHash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

vec3 applyAerialHeightFog(vec3 color, vec2 uv, float rawDepth, out float outFogFactor) {
    outFogFactor = 0.0;
    float zNear = atmo.camOriginAndZNear.w;
    float zFar  = atmo.camForwardAndZFar.w;
    bool  linZ  = (atmo.atmoFlags & 32u) != 0u;
    bool  revZ  = (atmo.atmoFlags & 4u) != 0u;

    float d;
    float viewZ;
    if (linZ) {
        viewZ = max(rawDepth, zNear);
        d = (zFar - (zNear * zFar) / viewZ) / max(zFar - zNear, 1e-4);
    } else {
        d = revZ ? (1.0 - rawDepth) : rawDepth;
        viewZ = (zNear * zFar) / max(zFar - d * (zFar - zNear), 1e-4);
    }

    if (d < atmo.sunScreenUVAndFade.w) {
        return color;
    }

    vec2 ndc = uv * 2.0 - 1.0;
    vec3 rayDir = normalize(
        atmo.camForwardAndZFar.xyz +
        atmo.camRightAndTanX.xyz * (ndc.x * atmo.camRightAndTanX.w) -
        atmo.camUpAndTanY.xyz    * (ndc.y * atmo.camUpAndTanY.w));

    float sunAmt = pow(clamp(dot(rayDir, atmo.sunDirAndAlign.xyz), 0.0, 1.0), max(atmo.sunScatterColorAndPower.w, 1.0));
    vec3 inScatter = atmo.fogColorAndDensity.rgb + atmo.sunScatterColorAndPower.rgb * (sunAmt * atmo.fogLimits.w);

    if (d >= 0.9999) {
        if (rayDir.z >= -0.05) {
            float horizon = exp(-max(rayDir.z, 0.0) / max(atmo.fogLimits.z, 0.01));
            outFogFactor = horizon * atmo.fogLimits.y * atmo.fogLimits.x;
        }
        return mix(color, inScatter, outFogFactor);
    }

    float dist   = viewZ / max(dot(rayDir, atmo.camForwardAndZFar.xyz), 1e-4);
    float segLen = max(0.0, dist - atmo.heightParams.w);
    if (segLen <= 0.0) {
        return color;
    }

    float startZ = atmo.camOriginAndZNear.z + rayDir.z * min(dist, atmo.heightParams.w);
    float k      = atmo.heightParams.y;
    float x      = k * rayDir.z * segLen;
    float rayFactor = (abs(x) > 1e-4) ? ((1.0 - exp(-x)) / x) : (1.0 - 0.5 * x);
    float baseExp   = clamp(-k * (startZ - atmo.heightParams.x), -20.0, 20.0);
    float heightOpticalDepth = atmo.heightParams.z * exp(baseExp) * segLen * rayFactor;

    if (atmo.mistNoiseParams.x > 0.001) {
        vec3 worldPos = atmo.camOriginAndZNear.xyz + rayDir * dist;
        vec2 muv = worldPos.xy * atmo.mistNoiseParams.y +
                   vec2(1.0, 0.6) * (atmo.mistNoiseParams.z * atmo.mistNoiseParams.w);
        float n = 0.65 * atmoValueNoise(muv) + 0.35 * atmoValueNoise(muv * 2.13 + 7.3);
        heightOpticalDepth *= mix(1.0, 0.6 + 0.8 * n, clamp(atmo.mistNoiseParams.x, 0.0, 1.0));
    }

    float distOpticalDepth = atmo.fogColorAndDensity.w * segLen;
    outFogFactor = min(1.0 - exp(-(heightOpticalDepth + distOpticalDepth)), atmo.fogLimits.x);
    return mix(color, inScatter, outFogFactor);
}

vec3 gtaoMultiBounce(float ao, vec3 albedo) {
    vec3 a =  2.0404 * albedo - 0.3324;
    vec3 b = -4.7951 * albedo + 0.6417;
    vec3 c =  2.7552 * albedo + 0.6903;
    return max(vec3(ao), ((ao * a + b) * ao + c) * ao);
}

void main() {
    vec3 col = textureLod(uScene, fragUV, 0.0).rgb;
    bool inputIsGamma = (pc.flags & 1u) != 0u;

    if (inputIsGamma) {
        col = pow(max(col, vec3(0.0)), vec3(2.2));
    }
    vec3 sceneLinear = col;

    if ((pc.flags & 64u) == 0u) {
        if ((pc.flags & 8u) != 0u) {
            float aoDbg = textureLod(uAoTex, fragUV, 0.0).r;
            float aoVal = mix(1.0, aoDbg, clamp(pc.aoStrength, 0.0, 2.0));
            vec3 dbg = pow(vec3(clamp(aoVal, 0.0, 1.0)), vec3(1.0 / 2.2));
            outColor = vec4(dbg, dot(dbg, vec3(0.299, 0.587, 0.114)));
            return;
        }

        if (pc.aoStrength > 0.001) {
            float rawAo = textureLod(uAoTex, fragUV, 0.0).r;
            float ao = mix(1.0, rawAo, clamp(pc.aoStrength, 0.0, 2.0));
            float sceneLuma = dot(col, vec3(0.2126, 0.7152, 0.0722));
            float lightProtect = clamp(sceneLuma * pc.aoLightProtect, 0.0, 0.85);
            ao = mix(ao, 1.0, lightProtect);
            if ((pc.flags & 4u) != 0u) {
                col *= gtaoMultiBounce(ao, clamp(col, vec3(0.0), vec3(1.0)));
            } else {
                col *= ao;
            }
        }

        if ((pc.flags & 32u) != 0u) {
            vec3 giDbg = textureLod(uGiTex, fragUV, 0.0).rgb * max(pc.ssgiStrength, 0.0);
            vec3 dbg = pow(clamp(giDbg, 0.0, 1.0), vec3(1.0 / 2.2));
            outColor = vec4(dbg, dot(dbg, vec3(0.299, 0.587, 0.114)));
            return;
        }

        if (pc.ssgiStrength > 0.001) {
            vec3  gi = textureLod(uGiTex, fragUV, 0.0).rgb;
            float sLuma = dot(sceneLinear, vec3(0.2126, 0.7152, 0.0722));
            vec3  albedoProxy = clamp(sceneLinear / max(sLuma, 0.12), 0.0, 1.0);
            vec3  receiverTint = mix(vec3(1.0), albedoProxy * 0.75 + 0.25, clamp(pc.ssgiAlbedoMod, 0.0, 1.0));
            float giMask = 1.0 - clamp(sLuma * pc.ssgiLightProtect, 0.0, 1.0) * 0.70;
            col += gi * receiverTint * (pc.ssgiStrength * giMask);
        }
    }

    if (atmo.shadowTintAndIntensity.w > 0.001) {
        float vis = textureLod(uShadowMask, fragUV, 0.0).r;
        if (atmo.shadowParams.y > 0.5) {
            vec3 dbg = pow(vec3(clamp(vis, 0.0, 1.0)), vec3(1.0 / 2.2));
            outColor = vec4(dbg, dot(dbg, vec3(0.299, 0.587, 0.114)));
            return;
        }
        float shLuma = dot(col, vec3(0.2126, 0.7152, 0.0722));
        float lmProt = atmo.shadowParams.x;
        float litWeight = smoothstep(0.02, 0.22 * max(lmProt, 0.1), shLuma);
        float effStrength = atmo.shadowTintAndIntensity.w * mix(1.0, litWeight, clamp(lmProt, 0.0, 1.0));
        vec3  shadowColor = mix(atmo.shadowTintAndIntensity.rgb * (1.0 - effStrength), vec3(1.0), vis);
        col *= shadowColor;
    }

    if ((atmo.atmoFlags & 1u) != 0u) {
        float rawD = textureLod(uSceneDepth, fragUV, 0.0).r;
        float fogF = 0.0;
        col = applyAerialHeightFog(col, fragUV, rawD, fogF);
        if ((atmo.atmoFlags & 8u) != 0u) {
            vec3 dbg = pow(vec3(clamp(fogF, 0.0, 1.0)), vec3(1.0 / 2.2));
            outColor = vec4(dbg, dot(dbg, vec3(0.299, 0.587, 0.114)));
            return;
        }
    }

    if ((atmo.atmoFlags & 2u) != 0u) {
        vec3 shafts = textureLod(uGodrayTex, fragUV, 0.0).rgb *
                      atmo.godrayTintAndIntensity.rgb *
                      (atmo.godrayTintAndIntensity.w * atmo.sunScreenUVAndFade.z);
        if ((atmo.atmoFlags & 16u) != 0u) {
            vec3 dbg = pow(clamp(shafts, 0.0, 1.0), vec3(1.0 / 2.2));
            outColor = vec4(dbg, dot(dbg, vec3(0.299, 0.587, 0.114)));
            return;
        }
        col += shafts;
    }

    if (pc.bloomStrength > 0.0) {
        vec3 bloom = textureLod(uBloom, fragUV, 0.0).rgb;
        if (pc.bloomDesat > 0.0) {
            float bLuma = dot(bloom, vec3(0.2126, 0.7152, 0.0722));
            bloom = mix(bloom, vec3(bLuma), clamp(pc.bloomDesat, 0.0, 1.0));
        }
        col += bloom * pc.bloomStrength;
    }

    float autoExp = ((pc.flags & 16u) != 0u) ? ae.exposureMultiplier : 1.0;
    col *= autoExp * exp2(pc.exposure);
    col += pc.lift;
    col  = max(col, vec3(0.0));
    if (abs(pc.contrast - 1.0) > 0.001) {
        col = 0.18 * pow(max(col / 0.18, vec3(1e-5)), vec3(pc.contrast));
    }

    float luma = dot(col, vec3(0.2126, 0.7152, 0.0722));
    col = mix(vec3(luma), col, pc.saturation) * pc.tint;

    float tmStrength = clamp(pc.tonemapStrength, 0.0, 1.0);
    if (pc.mode != 0u && tmStrength > 0.0) {
        vec3 mapped;
        if (pc.mode == 1u) {
            mapped = tmReinhardExt(col, pc.whitePoint);
        } else if (pc.mode == 2u) {
            mapped = tmACESFitted(col);
        } else if (pc.mode == 3u) {
            mapped = tmAgX(col);
        } else if (pc.mode == 4u) {
            mapped = tmPBRNeutral(col);
        } else {
            mapped = clamp(col, 0.0, 1.0);
        }
        col = mix(clamp(col, 0.0, 1.0), mapped, tmStrength);
    } else {
        col = clamp(col, 0.0, 1.0);
    }

    float outGamma = inputIsGamma ? (2.2 * pc.gamma) : pc.gamma;
    if (abs(outGamma - 1.0) > 0.001) {
        col = pow(clamp(col, 0.0, 1.0), vec3(1.0 / max(outGamma, 0.1)));
    }

    vec3 outRGB = clamp(col, 0.0, 1.0);
    if ((pc.flags & 2u) != 0u) {
        float ign = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
        outRGB = clamp(outRGB + (ign - 0.5) / 255.0, 0.0, 1.0);
    }

    outColor = vec4(outRGB, dot(outRGB, vec3(0.299, 0.587, 0.114)));
}
