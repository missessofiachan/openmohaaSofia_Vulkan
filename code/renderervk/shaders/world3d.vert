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

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec2 inUV0;
layout(location = 2) in vec2 inUV1;
layout(location = 3) in vec4 inColor;

layout(location = 0) out vec2 fragUV0;
layout(location = 1) out vec2 fragUV1;
layout(location = 2) out vec4 fragColor;
layout(location = 3) out float fragFogDist;
layout(location = 4) out float fragClipDist;

void main() {
    vec4 clip = pc.mvp * vec4(inPos, 1.0);
    gl_Position = clip;
    fragUV0     = inUV0;
    fragUV1     = inUV1;
    fragColor   = inColor;
    fragFogDist = clip.w;
    fragClipDist = dot(vec4(inPos, 1.0), pc.clipPlane);
}
