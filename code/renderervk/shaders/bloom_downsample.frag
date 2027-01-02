#version 450

layout(std430, push_constant) uniform BloomPC {
    vec2  invSrcSize;
    float threshold;
    float softKnee;
    float filterRadius;
    float maxLuminance;
    uint  flags;
    float mipWeight;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uSrcTex;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

void main() {
    vec2 t = pc.invSrcSize;
    vec3 a = textureLod(uSrcTex, fragUV + t * vec2(-2.0, -2.0), 0.0).rgb;
    vec3 b = textureLod(uSrcTex, fragUV + t * vec2( 0.0, -2.0), 0.0).rgb;
    vec3 c = textureLod(uSrcTex, fragUV + t * vec2( 2.0, -2.0), 0.0).rgb;
    vec3 d = textureLod(uSrcTex, fragUV + t * vec2(-1.0, -1.0), 0.0).rgb;
    vec3 e = textureLod(uSrcTex, fragUV + t * vec2( 1.0, -1.0), 0.0).rgb;
    vec3 f = textureLod(uSrcTex, fragUV + t * vec2(-2.0,  0.0), 0.0).rgb;
    vec3 g = textureLod(uSrcTex, fragUV,                        0.0).rgb;
    vec3 h = textureLod(uSrcTex, fragUV + t * vec2( 2.0,  0.0), 0.0).rgb;
    vec3 i = textureLod(uSrcTex, fragUV + t * vec2(-1.0,  1.0), 0.0).rgb;
    vec3 j = textureLod(uSrcTex, fragUV + t * vec2( 1.0,  1.0), 0.0).rgb;
    vec3 k = textureLod(uSrcTex, fragUV + t * vec2(-2.0,  2.0), 0.0).rgb;
    vec3 l = textureLod(uSrcTex, fragUV + t * vec2( 0.0,  2.0), 0.0).rgb;
    vec3 m = textureLod(uSrcTex, fragUV + t * vec2( 2.0,  2.0), 0.0).rgb;

    vec3 g0 = (d + e + i + j) * 0.25;
    vec3 g1 = (a + b + f + g) * 0.25;
    vec3 g2 = (b + c + g + h) * 0.25;
    vec3 g3 = (f + g + k + l) * 0.25;
    vec3 g4 = (g + h + l + m) * 0.25;

    outColor = vec4(g0 * 0.5 + (g1 + g2 + g3 + g4) * 0.125, 1.0);
}
