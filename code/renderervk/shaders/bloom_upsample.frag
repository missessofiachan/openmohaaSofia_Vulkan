#version 450

layout(std430, push_constant) uniform BloomPC {
    vec2  invSrcSize;
    float threshold;
    float softKnee;
    float filterRadius;
    float maxLuminance;
    uint  flags;
    float mipWeight;

    float anamorphicStrength;
    float anamorphicStretch;
    float anamorphicVertTightness;
    float anamorphicThresholdBoost;

    vec3  anamorphicTint;
    uint  mipIndex;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uSrcTex;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

void main() {
    vec2 r = pc.invSrcSize * pc.filterRadius;
    vec3 a = textureLod(uSrcTex, fragUV + vec2(-r.x, -r.y), 0.0).rgb;
    vec3 b = textureLod(uSrcTex, fragUV + vec2( 0.0, -r.y), 0.0).rgb;
    vec3 c = textureLod(uSrcTex, fragUV + vec2( r.x, -r.y), 0.0).rgb;
    vec3 d = textureLod(uSrcTex, fragUV + vec2(-r.x,  0.0), 0.0).rgb;
    vec3 e = textureLod(uSrcTex, fragUV,                     0.0).rgb;
    vec3 f = textureLod(uSrcTex, fragUV + vec2( r.x,  0.0), 0.0).rgb;
    vec3 g = textureLod(uSrcTex, fragUV + vec2(-r.x,  r.y), 0.0).rgb;
    vec3 h = textureLod(uSrcTex, fragUV + vec2( 0.0,  r.y), 0.0).rgb;
    vec3 i = textureLod(uSrcTex, fragUV + vec2( r.x,  r.y), 0.0).rgb;

    vec3 tent = (e * 4.0 + (b + d + f + h) * 2.0 + (a + c + g + i)) * (1.0 / 16.0);
    vec3 result = tent;

    if (pc.anamorphicStrength > 0.001) {
        const float kW[9] = float[9](0.05, 0.09, 0.12, 0.15, 0.18, 0.15, 0.12, 0.09, 0.05);
        float dx = pc.invSrcSize.x * pc.filterRadius * pc.anamorphicStretch * (0.65 + 0.35 * float(pc.mipIndex));
        bool chromaTails = (pc.flags & 2u) != 0u;
        bool pureMode    = (pc.flags & 4u) != 0u;

        vec3  streak = vec3(0.0);
        float wSum   = 0.0;
        for (int idx = 0; idx < 9; ++idx) {
            int   k   = idx - 4;
            float off = float(k) * dx;
            vec3  tap;
            if (chromaTails && k != 0) {
                tap.r = textureLod(uSrcTex, vec2(fragUV.x + off * 0.94, fragUV.y), 0.0).r;
                tap.g = textureLod(uSrcTex, vec2(fragUV.x + off,        fragUV.y), 0.0).g;
                tap.b = textureLod(uSrcTex, vec2(fragUV.x + off * 1.08, fragUV.y), 0.0).b;
            } else {
                tap = textureLod(uSrcTex, vec2(fragUV.x + off, fragUV.y), 0.0).rgb;
            }

            float w = kW[idx];
            if (k != 0 && pc.anamorphicThresholdBoost > 0.001) {
                float luma = dot(tap, vec3(0.2126, 0.7152, 0.0722));
                w *= smoothstep(pc.anamorphicThresholdBoost * 0.25, pc.anamorphicThresholdBoost + 0.5, luma);
            }
            if (k != 0) {
                float tintFrac = abs(float(k)) * 0.25;
                tap *= mix(vec3(1.0), pc.anamorphicTint, tintFrac);
            }
            streak += tap * w;
            wSum   += w;
        }
        streak /= max(wSum, 1e-4);

        float s = clamp(pc.anamorphicStrength, 0.0, 1.0);
        result = pureMode ? mix(tent, streak, s) : mix(tent, tent * 0.45 + streak * 0.75, s);
    }

    outColor = vec4(result * pc.mipWeight, 1.0);
}
