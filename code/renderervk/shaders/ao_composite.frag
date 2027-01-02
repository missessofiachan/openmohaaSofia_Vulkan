#version 450

layout(std430, push_constant) uniform AoCompositePC {
    float aoStrength;
    float aoLightProtect;
    float ssgiStrength;
    float ssgiLightProtect;

    float ssgiAlbedoMod;
    float viewmodelCutoff;
    uint  flags;
    float zNear;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uSceneOpaque;
layout(set = 1, binding = 0) uniform sampler2D uAoTex;
layout(set = 2, binding = 0) uniform sampler2D uGiTex;
layout(set = 3, binding = 0) uniform sampler2D uSceneDepth;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

vec3 gtaoMultiBounce(float ao, vec3 albedo) {
    vec3 a =  2.0404 * albedo - 0.3324;
    vec3 b = -4.7951 * albedo + 0.6417;
    vec3 c =  2.7552 * albedo + 0.6903;
    return max(vec3(ao), ((ao * a + b) * ao + c) * ao);
}

void main() {
    vec4 raw = textureLod(uSceneOpaque, fragUV, 0.0);
    float rawDepth = textureLod(uSceneDepth, fragUV, 0.0).r;

    bool inputIsGamma  = (pc.flags & 1u) != 0u;
    bool aoMultiBounce = (pc.flags & 2u) != 0u;
    bool aoDebugView   = (pc.flags & 4u) != 0u;
    bool ssgiDebugView = (pc.flags & 8u) != 0u;
    bool reversedZ     = (pc.flags & 16u) != 0u;
    bool inputIsLinear = (pc.flags & 32u) != 0u;

    if (!aoDebugView && !ssgiDebugView) {
        bool isSky = reversedZ ? (rawDepth <= 0.0001) : (rawDepth >= 0.9999);
        if (isSky) {
            outColor = raw;
            return;
        }
        if (!inputIsLinear && pc.viewmodelCutoff > 0.0) {
            bool isViewmodel = reversedZ ? (rawDepth >= 0.7) : (rawDepth < pc.viewmodelCutoff);
            if (isViewmodel) {
                outColor = raw;
                return;
            }
        }
    }

    vec3 col = inputIsGamma ? pow(max(raw.rgb, vec3(0.0)), vec3(2.2)) : max(raw.rgb, vec3(0.0));
    vec3 sceneLinear = col;

    if (aoDebugView) {
        float aoDbg = textureLod(uAoTex, fragUV, 0.0).r;
        float aoVal = mix(1.0, aoDbg, clamp(pc.aoStrength, 0.0, 2.0));
        vec3 dbg = inputIsGamma ? pow(vec3(clamp(aoVal, 0.0, 1.0)), vec3(1.0 / 2.2)) : vec3(clamp(aoVal, 0.0, 1.0));
        outColor = vec4(dbg, raw.a);
        return;
    }

    if (pc.aoStrength > 0.001) {
        float rawAo = textureLod(uAoTex, fragUV, 0.0).r;
        float ao = mix(1.0, rawAo, clamp(pc.aoStrength, 0.0, 2.0));
        float sceneLuma = dot(col, vec3(0.2126, 0.7152, 0.0722));
        float lightProtect = clamp(sceneLuma * pc.aoLightProtect, 0.0, 0.85);
        ao = mix(ao, 1.0, lightProtect);
        if (aoMultiBounce) {
            col *= gtaoMultiBounce(ao, clamp(col, vec3(0.0), vec3(1.0)));
        } else {
            col *= ao;
        }
    }

    if (ssgiDebugView) {
        vec3 giDbg = textureLod(uGiTex, fragUV, 0.0).rgb * max(pc.ssgiStrength, 0.0);
        vec3 dbg = inputIsGamma ? pow(clamp(giDbg, vec3(0.0), vec3(1.0)), vec3(1.0 / 2.2)) : clamp(giDbg, vec3(0.0), vec3(1.0));
        outColor = vec4(dbg, raw.a);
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

    vec3 outRGB = inputIsGamma ? pow(max(col, vec3(0.0)), vec3(1.0 / 2.2)) : max(col, vec3(0.0));
    outColor = vec4(outRGB, raw.a);
}
