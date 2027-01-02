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
} pc;

layout(set = 0, binding = 0) uniform sampler2D uScene;
layout(set = 1, binding = 0) uniform sampler2D uBloom;
layout(set = 2, binding = 0) uniform sampler2D uAoTex;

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

    if (pc.bloomStrength > 0.0) {
        vec3 bloom = textureLod(uBloom, fragUV, 0.0).rgb;
        if (pc.bloomDesat > 0.0) {
            float bLuma = dot(bloom, vec3(0.2126, 0.7152, 0.0722));
            bloom = mix(bloom, vec3(bLuma), clamp(pc.bloomDesat, 0.0, 1.0));
        }
        col += bloom * pc.bloomStrength;
    }

    col *= exp2(pc.exposure);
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
