#version 450

layout(push_constant) uniform PushConstants {
    vec4 ortho; // xy = scale, zw = offset
    uint alphaTestMode;
    float invGamma;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uTex;

layout(location = 0) in vec2 fragUV;
layout(location = 1) in vec4 fragColor;

layout(location = 0) out vec4 outColor;

void main() {
    vec4 c = texture(uTex, fragUV) * fragColor;
    if (pc.alphaTestMode == 1u) {
        if (c.a <= 0.0) discard;
    } else if (pc.alphaTestMode == 2u) {
        if (c.a >= 0.5) discard;
    } else if (pc.alphaTestMode == 3u) {
        if (c.a < 0.5) discard;
    }
    if (abs(pc.invGamma - 1.0) > 0.001) {
        c.rgb = pow(max(c.rgb, vec3(0.0)), vec3(pc.invGamma));
    }
    outColor = c;
}
