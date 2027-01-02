#version 450

layout(std430, push_constant) uniform SsgiBlurPC {
    vec2  invSrcSize;
    vec2  direction;
    float depthSharpness;
    int   blurRadius;
    float stepScale;
    float pad;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uGiTex;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outGI;

void main() {
    vec4  center = textureLod(uGiTex, fragUV, 0.0);
    vec3  giSum  = center.rgb;
    float wSum   = 1.0;

    int   rad    = clamp(pc.blurRadius, 1, 6);
    float sigma  = float(rad) * 0.55;
    float inv2S2 = 0.5 / max(sigma * sigma, 1e-4);

    for (int i = -rad; i <= rad; ++i) {
        if (i == 0) continue;

        vec2 tapUV = fragUV + pc.direction * pc.invSrcSize * (float(i) * pc.stepScale);
        vec4 tap   = textureLod(uGiTex, tapUV, 0.0);

        float relZ = abs(tap.a - center.a) / max(center.a, 1e-4);
        float wZ   = exp(-pow(relZ * pc.depthSharpness, 2.0));
        float wS   = exp(-float(i * i) * inv2S2);
        float w    = wZ * wS;

        giSum += tap.rgb * w;
        wSum  += w;
    }

    outGI = vec4(giSum / max(wSum, 1e-5), center.a);
}
