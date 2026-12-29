#version 450

layout(push_constant) uniform Push3D {
    mat4 mvp;
    vec4 fogColor;      // rgb = fog color, a = fogStart
    vec4 fogParams;     // x = fogEnd, y = fogEnabled (0/1), z = 0, w = clipEnabled (0/1)
    vec4 clipPlane;     // object-space clip plane
    uint alphaTestMode; // 0=none, 1=GT0, 2=LT128, 3=GE128
    uint mtMode;        // 0=single tex, 1=modulate, 2=add
} pc;

layout(set = 0, binding = 0) uniform sampler2D uTex0;
layout(set = 1, binding = 0) uniform sampler2D uTex1;

layout(location = 0) in vec2 fragUV0;
layout(location = 1) in vec2 fragUV1;
layout(location = 2) in vec4 fragColor;
layout(location = 3) in float fragFogDist;
layout(location = 4) in float fragClipDist;

layout(location = 0) out vec4 outColor;

void main() {
    if (pc.fogParams.w > 0.5 && fragClipDist < 0.0) discard;
    vec4 c = texture(uTex0, fragUV0) * fragColor;
    if (pc.mtMode == 1u) {
        c.rgb *= texture(uTex1, fragUV1).rgb;
    } else if (pc.mtMode == 2u) {
        c.rgb += texture(uTex1, fragUV1).rgb;
    }

    if (pc.alphaTestMode == 1u) {
        if (c.a <= 0.0) discard;
    } else if (pc.alphaTestMode == 2u) {
        if (c.a >= 0.5) discard;
    } else if (pc.alphaTestMode == 3u) {
        if (c.a < 0.5) discard;
    }

    if (pc.fogParams.y > 0.5) {
        float f = clamp((fragFogDist - pc.fogColor.a) / max(pc.fogParams.x - pc.fogColor.a, 0.001), 0.0, 1.0);
        c.rgb = mix(c.rgb, pc.fogColor.rgb, f);
    }

    outColor = c;
}
