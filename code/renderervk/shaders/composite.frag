#version 450

layout(push_constant) uniform CompositePush {
    float invGamma;
    float dither;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uScene;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

void main() {
    vec3 col = texture(uScene, fragUV).rgb;
    if (abs(pc.invGamma - 1.0) > 0.001) {
        col = pow(max(col, vec3(0.0)), vec3(pc.invGamma));
    }
    if (pc.dither > 0.5) {
        float ign = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
        col += (ign - 0.5) / 255.0;
    }
    outColor = vec4(clamp(col, 0.0, 1.0), 1.0);
}
