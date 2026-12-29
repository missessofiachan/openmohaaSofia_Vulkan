#version 450

layout(push_constant) uniform PushConstants {
    vec4 ortho; // xy = scale, zw = offset
    uint alphaTestMode;
    float invGamma;
} pc;

layout(location = 0) in vec2 inPos;
layout(location = 1) in vec2 inUV;
layout(location = 2) in vec4 inColor;

layout(location = 0) out vec2 fragUV;
layout(location = 1) out vec4 fragColor;

void main() {
    gl_Position = vec4(inPos * pc.ortho.xy + pc.ortho.zw, 0.0, 1.0);
    fragUV = inUV;
    fragColor = inColor;
}
