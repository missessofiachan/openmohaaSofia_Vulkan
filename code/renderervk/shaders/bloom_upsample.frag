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
    outColor = vec4(tent * pc.mipWeight, 1.0);
}
