#version 450

layout(push_constant) uniform DepthResolvePush {
    float zNear;
    float zFar;
    uint  sampleCount;
    uint  isReversedZ;
} pc;

layout(set = 0, binding = 0) uniform sampler2DMS uDepth;

layout(location = 0) out float outLinearZ;

void main() {
    ivec2 coord = clamp(ivec2(gl_FragCoord.xy), ivec2(0), textureSize(uDepth) - ivec2(1));
    int n = max(int(pc.sampleCount), 1);
    float d = (pc.isReversedZ != 0u) ? 0.0 : 1.0;
    for (int i = 0; i < n; i++) {
        float s = texelFetch(uDepth, coord, i).r;
        if (pc.isReversedZ != 0u) {
            d = max(d, s);
        } else {
            d = min(d, s);
        }
    }
    if (pc.isReversedZ != 0u) {
        outLinearZ = (pc.zNear * pc.zFar) / max(pc.zNear + d * (pc.zFar - pc.zNear), 1e-6);
    } else {
        outLinearZ = (pc.zNear * pc.zFar) / max(pc.zFar - d * (pc.zFar - pc.zNear), 1e-6);
    }
}
