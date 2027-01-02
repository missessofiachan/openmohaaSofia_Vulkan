#version 450

layout(std430, push_constant) uniform GodrayPC {
    vec2  sunUV;
    vec2  invQuarterSize;

    float density;
    float decay;
    float weight;
    float threshold;

    float maxLuminance;
    float radialFalloff;
    int   sampleCount;
    uint  flags;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uSceneHDR;
layout(set = 1, binding = 0) uniform sampler2D uSceneDepth;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outMask;

void main() {
    float rawDepth = textureLod(uSceneDepth, fragUV, 0.0).r;
    float d;
    if ((pc.flags & 16u) != 0u) {
        d = (rawDepth >= 2000.0) ? 1.0 : 0.5;
    } else {
        bool revZ = (pc.flags & 2u) != 0u;
        d = revZ ? (1.0 - rawDepth) : rawDepth;
    }

    if (d < 0.305) {
        outMask = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    vec3 col = textureLod(uSceneHDR, fragUV, 0.0).rgb;
    if ((pc.flags & 1u) != 0u) {
        col = pow(max(col, vec3(0.0)), vec3(2.2));
    }
    float peak = max(col.r, max(col.g, col.b));
    if (peak > pc.maxLuminance && peak > 1e-5) {
        col *= pc.maxLuminance / peak;
    }

    float luma = dot(col, vec3(0.2126, 0.7152, 0.0722));
    float mask = 0.0;
    if (d >= 0.9999) {
        mask = smoothstep(pc.threshold * 0.25, max(pc.threshold, 0.05), luma);
    } else if ((pc.flags & 4u) == 0u) {
        mask = smoothstep(pc.threshold, pc.threshold * 2.0 + 0.25, luma) * 0.65;
    }

    float distToSun = length(fragUV - pc.sunUV);
    float radial    = 1.0 - smoothstep(0.0, max(pc.radialFalloff, 0.05), distToSun);
    outMask = vec4(col * (mask * radial), 1.0);
}
