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

layout(set = 0, binding = 0) uniform sampler2D uGodrayMask;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outGodrays;

void main() {
    int  steps = clamp(pc.sampleCount, 8, 64);
    vec2 delta = fragUV - pc.sunUV;
    float dLen = length(delta);
    if (dLen > 1.25) {
        delta *= (1.25 / dLen);
    }

    vec2 stepUV   = delta * (pc.density / float(steps));
    vec2 sampleUV = fragUV;
    if ((pc.flags & 8u) != 0u) {
        float ign = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
        sampleUV -= stepUV * ign;
    }

    vec3  accum      = vec3(0.0);
    float illumDecay = 1.0;
    for (int i = 0; i < steps; ++i) {
        sampleUV -= stepUV;
        if (sampleUV.x < 0.0 || sampleUV.x > 1.0 || sampleUV.y < 0.0 || sampleUV.y > 1.0) {
            break;
        }
        vec3 s = textureLod(uGodrayMask, sampleUV, 0.0).rgb;
        accum += s * illumDecay;
        illumDecay *= pc.decay;
    }

    outGodrays = vec4(accum * pc.weight, 1.0);
}
