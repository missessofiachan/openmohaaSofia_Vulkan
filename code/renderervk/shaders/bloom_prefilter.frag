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

vec3 prefilterColor(vec3 c) {
    if ((pc.flags & 1u) != 0u) {
        c = pow(max(c, vec3(0.0)), vec3(2.2));
    }
    float peak = max(c.r, max(c.g, c.b));
    if (peak > pc.maxLuminance && peak > 1e-5) {
        c *= pc.maxLuminance / peak;
        peak = pc.maxLuminance;
    }
    float knee = pc.threshold * pc.softKnee + 1e-5;
    float soft = clamp(peak - pc.threshold + knee, 0.0, 2.0 * knee);
    soft = (soft * soft) / (4.0 * knee);
    float contrib = max(soft, peak - pc.threshold) / max(peak, 1e-5);
    return c * max(contrib, 0.0);
}

void main() {
    vec2 t = pc.invSrcSize;
    vec3 a = prefilterColor(textureLod(uSrcTex, fragUV + t * vec2(-2.0, -2.0), 0.0).rgb);
    vec3 b = prefilterColor(textureLod(uSrcTex, fragUV + t * vec2( 0.0, -2.0), 0.0).rgb);
    vec3 c = prefilterColor(textureLod(uSrcTex, fragUV + t * vec2( 2.0, -2.0), 0.0).rgb);
    vec3 d = prefilterColor(textureLod(uSrcTex, fragUV + t * vec2(-1.0, -1.0), 0.0).rgb);
    vec3 e = prefilterColor(textureLod(uSrcTex, fragUV + t * vec2( 1.0, -1.0), 0.0).rgb);
    vec3 f = prefilterColor(textureLod(uSrcTex, fragUV + t * vec2(-2.0,  0.0), 0.0).rgb);
    vec3 g = prefilterColor(textureLod(uSrcTex, fragUV,                        0.0).rgb);
    vec3 h = prefilterColor(textureLod(uSrcTex, fragUV + t * vec2( 2.0,  0.0), 0.0).rgb);
    vec3 i = prefilterColor(textureLod(uSrcTex, fragUV + t * vec2(-1.0,  1.0), 0.0).rgb);
    vec3 j = prefilterColor(textureLod(uSrcTex, fragUV + t * vec2( 1.0,  1.0), 0.0).rgb);
    vec3 k = prefilterColor(textureLod(uSrcTex, fragUV + t * vec2(-2.0,  2.0), 0.0).rgb);
    vec3 l = prefilterColor(textureLod(uSrcTex, fragUV + t * vec2( 0.0,  2.0), 0.0).rgb);
    vec3 m = prefilterColor(textureLod(uSrcTex, fragUV + t * vec2( 2.0,  2.0), 0.0).rgb);

    vec3 g0 = (d + e + i + j) * 0.25;
    vec3 g1 = (a + b + f + g) * 0.25;
    vec3 g2 = (b + c + g + h) * 0.25;
    vec3 g3 = (f + g + k + l) * 0.25;
    vec3 g4 = (g + h + l + m) * 0.25;

    const vec3 lumaW = vec3(0.2126, 0.7152, 0.0722);
    float w0 = 0.5   / (1.0 + dot(g0, lumaW));
    float w1 = 0.125 / (1.0 + dot(g1, lumaW));
    float w2 = 0.125 / (1.0 + dot(g2, lumaW));
    float w3 = 0.125 / (1.0 + dot(g3, lumaW));
    float w4 = 0.125 / (1.0 + dot(g4, lumaW));
    float wSum = max(w0 + w1 + w2 + w3 + w4, 1e-5);

    outColor = vec4((g0 * w0 + g1 * w1 + g2 * w2 + g3 * w3 + g4 * w4) / wSum, 1.0);
}
