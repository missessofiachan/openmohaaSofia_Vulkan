#version 450

layout(std430, push_constant) uniform CasPC {
    vec2  invSrcSize;
    float sharpness;
    uint  flags;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uInputTex;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

void main() {
    vec2 uv = fragUV;
    vec2 px = pc.invSrcSize;
    vec3 e  = textureLod(uInputTex, uv, 0.0).rgb;
    vec3 outCol = e;

    float sharp = clamp(pc.sharpness, 0.0, 1.0);
    if (sharp > 0.001) {
        vec3 a = textureLod(uInputTex, uv + vec2(-px.x, -px.y), 0.0).rgb;
        vec3 b = textureLod(uInputTex, uv + vec2( 0.0,  -px.y), 0.0).rgb;
        vec3 c = textureLod(uInputTex, uv + vec2( px.x, -px.y), 0.0).rgb;
        vec3 d = textureLod(uInputTex, uv + vec2(-px.x,  0.0),  0.0).rgb;
        vec3 f = textureLod(uInputTex, uv + vec2( px.x,  0.0),  0.0).rgb;
        vec3 g = textureLod(uInputTex, uv + vec2(-px.x,  px.y), 0.0).rgb;
        vec3 h = textureLod(uInputTex, uv + vec2( 0.0,   px.y), 0.0).rgb;
        vec3 i = textureLod(uInputTex, uv + vec2( px.x,  px.y), 0.0).rgb;

        vec3 mnRGB  = min(min(min(d, e), min(f, b)), h);
        vec3 mnRGB2 = min(mnRGB, min(min(a, c), min(g, i)));
        mnRGB += mnRGB2;

        vec3 mxRGB  = max(max(max(d, e), max(f, b)), h);
        vec3 mxRGB2 = max(mxRGB, max(max(a, c), max(g, i)));
        mxRGB += mxRGB2;

        vec3 rcpMRGB = 1.0 / max(mxRGB, vec3(1e-5));
        vec3 ampRGB  = sqrt(clamp(min(mnRGB, 2.0 - mxRGB) * rcpMRGB, 0.0, 1.0));

        float peak = -1.0 / mix(8.0, 5.0, sharp);
        vec3 wRGB  = ampRGB * peak;
        vec3 rcpW  = 1.0 / (1.0 + 4.0 * wRGB);
        outCol = clamp(((b + d + f + h) * wRGB + e) * rcpW, 0.0, 1.0);
    }

    if ((pc.flags & 1u) != 0u) {
        float ign = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
        outCol = clamp(outCol + (ign - 0.5) / 255.0, 0.0, 1.0);
    }

    outColor = vec4(outCol, 1.0);
}
