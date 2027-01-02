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

vec3 sampleDown(vec2 uv) {
    vec3 c = textureLod(uSrcTex, uv, 0.0).rgb;
    if (pc.anamorphicStrength > 0.001) {
        float edgeFade = smoothstep(0.0, 0.002, uv.x) * smoothstep(1.0, 0.998, uv.x);
        c *= edgeFade;
    }
    return c;
}

void main() {
    vec2 t = pc.invSrcSize;
    if (pc.anamorphicStrength > 0.001) {
        float mipFactor = clamp(float(pc.mipIndex) / 3.0, 0.0, 1.0);
        float stretchX  = mix(1.0, 1.0 + (pc.anamorphicStretch - 1.0) * (0.45 + 0.55 * mipFactor), pc.anamorphicStrength);
        float scaleY    = mix(1.0, pc.anamorphicVertTightness, pc.anamorphicStrength * (0.5 + 0.5 * mipFactor));
        t.x *= stretchX;
        t.y *= scaleY;
    }

    vec3 a = sampleDown(fragUV + t * vec2(-2.0, -2.0));
    vec3 b = sampleDown(fragUV + t * vec2( 0.0, -2.0));
    vec3 c = sampleDown(fragUV + t * vec2( 2.0, -2.0));
    vec3 d = sampleDown(fragUV + t * vec2(-1.0, -1.0));
    vec3 e = sampleDown(fragUV + t * vec2( 1.0, -1.0));
    vec3 f = sampleDown(fragUV + t * vec2(-2.0,  0.0));
    vec3 g = sampleDown(fragUV);
    vec3 h = sampleDown(fragUV + t * vec2( 2.0,  0.0));
    vec3 i = sampleDown(fragUV + t * vec2(-1.0,  1.0));
    vec3 j = sampleDown(fragUV + t * vec2( 1.0,  1.0));
    vec3 k = sampleDown(fragUV + t * vec2(-2.0,  2.0));
    vec3 l = sampleDown(fragUV + t * vec2( 0.0,  2.0));
    vec3 m = sampleDown(fragUV + t * vec2( 2.0,  2.0));

    vec3 g0 = (d + e + i + j) * 0.25;
    vec3 g1 = (a + b + f + g) * 0.25;
    vec3 g2 = (b + c + g + h) * 0.25;
    vec3 g3 = (f + g + k + l) * 0.25;
    vec3 g4 = (g + h + l + m) * 0.25;

    outColor = vec4(g0 * 0.5 + (g1 + g2 + g3 + g4) * 0.125, 1.0);
}
