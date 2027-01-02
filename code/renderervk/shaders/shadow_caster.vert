#version 450

layout(location = 0) in vec3 inPos;

layout(std430, push_constant) uniform ShadowCasterPC {
    mat4 mvp;
} pc;

void main() {
    gl_Position = pc.mvp * vec4(inPos, 1.0);
}
