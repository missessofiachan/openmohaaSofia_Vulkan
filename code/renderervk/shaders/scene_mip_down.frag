#version 450

layout(std430, push_constant) uniform SceneMipPC {
    vec2  invSrcSize;
    float maxBounceLum;
    uint  flags;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uSrcTex;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

void main() {
    vec2 h  = pc.invSrcSize * 0.5;
    vec3 c0 = textureLod(uSrcTex, fragUV + vec2(-h.x, -h.y), 0.0).rgb;
    vec3 c1 = textureLod(uSrcTex, fragUV + vec2( h.x, -h.y), 0.0).rgb;
    vec3 c2 = textureLod(uSrcTex, fragUV + vec2(-h.x,  h.y), 0.0).rgb;
    vec3 c3 = textureLod(uSrcTex, fragUV + vec2( h.x,  h.y), 0.0).rgb;
    outColor = vec4((c0 + c1 + c2 + c3) * 0.25, 1.0);
}
