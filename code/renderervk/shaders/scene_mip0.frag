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

    if ((pc.flags & 1u) != 0u) {
        c0 = pow(max(c0, vec3(0.0)), vec3(2.2));
        c1 = pow(max(c1, vec3(0.0)), vec3(2.2));
        c2 = pow(max(c2, vec3(0.0)), vec3(2.2));
        c3 = pow(max(c3, vec3(0.0)), vec3(2.2));
    }

    vec3 avg = (c0 + c1 + c2 + c3) * 0.25;
    float peak = max(avg.r, max(avg.g, avg.b));
    if (peak > pc.maxBounceLum && peak > 1e-5) {
        avg *= pc.maxBounceLum / peak;
    }
    outColor = vec4(max(avg, vec3(0.0)), 1.0);
}
