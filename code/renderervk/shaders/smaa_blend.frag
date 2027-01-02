#version 450

layout(std430, push_constant) uniform SmaaPC {
    vec4  rtMetrics;
    float threshold;
    float localContrast;
    int   maxSearchSteps;
    float cornerRounding;
    uint  flags;
    vec3  pad;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uTex0; /* color */
layout(set = 1, binding = 0) uniform sampler2D uTex1; /* blend weights */

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

void main() {
    vec2 uv = fragUV;
    vec2 px = pc.rtMetrics.xy;

    vec4 a;
    a.x  = textureLod(uTex1, uv + vec2(px.x, 0.0), 0.0).a;
    a.y  = textureLod(uTex1, uv + vec2(0.0, px.y), 0.0).g;
    a.wz = textureLod(uTex1, uv, 0.0).xz;

    if (dot(a, vec4(1.0)) < 1e-5) {
        outColor = textureLod(uTex0, uv, 0.0);
        return;
    }

    bool h = max(a.x, a.z) > max(a.y, a.w);
    vec4 blendOffset = vec4(0.0, a.y, 0.0, a.w);
    vec2 blendWeight = a.yw;
    if (h) {
        blendOffset = vec4(a.x, 0.0, a.z, 0.0);
        blendWeight = a.xz;
    }

    blendWeight /= dot(blendWeight, vec2(1.0));
    vec4 uvPair = vec4(uv, uv) + blendOffset * vec4(px.x, px.y, -px.x, -px.y);
    outColor = blendWeight.x * textureLod(uTex0, uvPair.xy, 0.0) +
               blendWeight.y * textureLod(uTex0, uvPair.zw, 0.0);
}
