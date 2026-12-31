#version 450

layout(push_constant) uniform Push3D {
    mat4 mvp;
    vec4 fogColor;      // rgb = fog color, a = fogStart
    vec4 fogParams;     // x = fogEnd, y = fogEnabled (0/1), z = 0, w = clipEnabled (0/1)
    vec4 clipPlane;     // object-space clip plane
    uint alphaTestMode; // 0=none, 1=GT0, 2=LT128, 3=GE128
    uint mtMode;        // 0=single tex, 1=modulate, 2=add
    float softRange;    // soft particle linear depth fade range
    uint softMode;      // 0=off, 1=alpha, 2=rgb, 3=mult-one
} pc;

layout(set = 0, binding = 0) uniform sampler2D uTex0;
layout(set = 1, binding = 0) uniform sampler2D uTex1;
layout(set = 2, binding = 0) uniform sampler2D uSceneDepth;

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
        c *= texture(uTex1, fragUV1);
    } else if (pc.mtMode == 2u) {
        vec4 secondary = texture(uTex1, fragUV1);
        c.rgb += secondary.rgb;
        c.a *= secondary.a;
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

    if (pc.softMode != 0u) {
        ivec2 coord = clamp(ivec2(gl_FragCoord.xy), ivec2(0), textureSize(uSceneDepth, 0) - ivec2(1));
        float sceneZ = texelFetch(uSceneDepth, coord, 0).r;
        float deltaZ = sceneZ - fragFogDist;
        float softFade = smoothstep(0.0, max(pc.softRange, 1e-3), max(deltaZ, 0.0));
        if (pc.softMode == 1u) {
            c.a *= softFade;
        } else if (pc.softMode == 2u) {
            c.rgb *= softFade;
        } else if (pc.softMode == 3u) {
            c.rgb = mix(vec3(1.0), c.rgb, softFade);
        }
    }

    outColor = c;
}
