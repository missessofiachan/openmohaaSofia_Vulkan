#version 450

layout(std430, push_constant) uniform ShadowBlurPC {
    vec2  invSrcSize;
    vec2  direction;
    float depthSharpness;
    int   blurRadius;
    float pad0;
    float pad1;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uSrcTex;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outShadow;

void main() {
    vec2  center = textureLod(uSrcTex, fragUV, 0.0).rg;
    float sum    = center.r;
    float wSum   = 1.0;

    int   rad    = clamp(pc.blurRadius, 1, 4);
    float sigma  = float(rad) * 0.55;
    float inv2S2 = 0.5 / max(sigma * sigma, 1e-4);

    for (int i = -rad; i <= rad; ++i) {
        if (i == 0) continue;
        vec2 tapUV = fragUV + pc.direction * pc.invSrcSize * float(i);
        vec2 tap   = textureLod(uSrcTex, tapUV, 0.0).rg;
        float relZ = abs(tap.g - center.g) / max(center.g, 1e-4);
        float w    = exp(-relZ * pc.depthSharpness) * exp(-float(i * i) * inv2S2);
        sum  += tap.r * w;
        wSum += w;
    }
    outShadow = vec4(sum / max(wSum, 1e-5), center.g, 0.0, 1.0);
}
