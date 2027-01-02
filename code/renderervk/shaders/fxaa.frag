#version 450

layout(std430, push_constant) uniform FxaaPC {
    vec2  invSrcSize;
    float edgeThreshold;
    float edgeThresholdMin;
    float subpixQuality;
    uint  flags;
    vec2  pad;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uColorLuma;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

float fetchLuma(vec2 uv) {
    vec4 s = textureLod(uColorLuma, uv, 0.0);
    return ((pc.flags & 1u) != 0u) ? s.a : dot(s.rgb, vec3(0.299, 0.587, 0.114));
}

void main() {
    vec2 uv = fragUV;
    vec2 px = pc.invSrcSize;

    vec4 center = textureLod(uColorLuma, uv, 0.0);
    float lumaM = ((pc.flags & 1u) != 0u) ? center.a : dot(center.rgb, vec3(0.299, 0.587, 0.114));

    float lumaN = fetchLuma(uv + vec2( 0.0,  -px.y));
    float lumaS = fetchLuma(uv + vec2( 0.0,   px.y));
    float lumaW = fetchLuma(uv + vec2(-px.x,  0.0));
    float lumaE = fetchLuma(uv + vec2( px.x,  0.0));

    float rangeMin = min(lumaM, min(min(lumaN, lumaS), min(lumaW, lumaE)));
    float rangeMax = max(lumaM, max(max(lumaN, lumaS), max(lumaW, lumaE)));
    float range = rangeMax - rangeMin;

    if (range < max(pc.edgeThresholdMin, rangeMax * pc.edgeThreshold)) {
        outColor = vec4(center.rgb, lumaM);
        return;
    }

    float lumaNW = fetchLuma(uv + vec2(-px.x, -px.y));
    float lumaNE = fetchLuma(uv + vec2( px.x, -px.y));
    float lumaSW = fetchLuma(uv + vec2(-px.x,  px.y));
    float lumaSE = fetchLuma(uv + vec2( px.x,  px.y));

    float lumaNS   = lumaN + lumaS;
    float lumaWE   = lumaW + lumaE;
    float lumaNWSW = lumaNW + lumaSW;
    float lumaNENE = lumaNE + lumaSE;
    float lumaNWNE = lumaNW + lumaNE;
    float lumaSWSE = lumaSW + lumaSE;

    float subpixAvg   = (2.0 * (lumaNS + lumaWE) + (lumaNWSW + lumaNENE)) * (1.0 / 12.0);
    float subpixC     = clamp(abs(subpixAvg - lumaM) / range, 0.0, 1.0);
    float subpixBlend = (-2.0 * subpixC + 3.0) * subpixC * subpixC;
    subpixBlend       = subpixBlend * subpixBlend * clamp(pc.subpixQuality, 0.0, 1.0);

    float edgeHorz = abs(-2.0 * lumaW + lumaNWSW) + abs(-2.0 * lumaM + lumaNS) * 2.0 + abs(-2.0 * lumaE + lumaNENE);
    float edgeVert = abs(-2.0 * lumaN + lumaNWNE) + abs(-2.0 * lumaM + lumaWE) * 2.0 + abs(-2.0 * lumaS + lumaSWSE);
    bool  isHorz   = (edgeHorz >= edgeVert);

    float luma1 = isHorz ? lumaN : lumaW;
    float luma2 = isHorz ? lumaS : lumaE;
    float grad1 = abs(luma1 - lumaM);
    float grad2 = abs(luma2 - lumaM);

    float stepLen = isHorz ? px.y : px.x;
    float lumaLocalAvg;
    if (grad1 >= grad2) {
        stepLen = -stepLen;
        lumaLocalAvg = 0.5 * (luma1 + lumaM);
    } else {
        lumaLocalAvg = 0.5 * (luma2 + lumaM);
    }
    float gradScaled = 0.25 * max(grad1, grad2);

    vec2 edgeUV = uv;
    vec2 tangent;
    if (isHorz) {
        edgeUV.y += stepLen * 0.5;
        tangent = vec2(px.x, 0.0);
    } else {
        edgeUV.x += stepLen * 0.5;
        tangent = vec2(0.0, px.y);
    }

    const float kSteps[10] = float[10](1.0, 1.0, 1.0, 1.0, 1.5, 2.0, 2.0, 2.0, 4.0, 8.0);
    vec2 uvN = edgeUV - tangent;
    vec2 uvP = edgeUV + tangent;
    float endN = fetchLuma(uvN) - lumaLocalAvg;
    float endP = fetchLuma(uvP) - lumaLocalAvg;
    bool doneN = abs(endN) >= gradScaled;
    bool doneP = abs(endP) >= gradScaled;

    for (int i = 0; i < 10; ++i) {
        if (doneN && doneP) break;
        if (!doneN) {
            uvN -= tangent * kSteps[i];
            endN = fetchLuma(uvN) - lumaLocalAvg;
            doneN = abs(endN) >= gradScaled;
        }
        if (!doneP) {
            uvP += tangent * kSteps[i];
            endP = fetchLuma(uvP) - lumaLocalAvg;
            doneP = abs(endP) >= gradScaled;
        }
    }

    float dstN = isHorz ? (uv.x - uvN.x) : (uv.y - uvN.y);
    float dstP = isHorz ? (uvP.x - uv.x) : (uvP.y - uv.y);
    bool  isCloserN = dstN < dstP;
    float dst       = min(dstN, dstP);
    float spanLen   = max(dstN + dstP, 1e-5);
    bool  isCenterDarker = (lumaM - lumaLocalAvg) < 0.0;
    bool  goodSpan       = ((isCloserN ? endN : endP) < 0.0) != isCenterDarker;
    float pixelOffset    = goodSpan ? (0.5 - dst / spanLen) : 0.0;
    float finalOffset    = max(pixelOffset, subpixBlend);

    vec2 finalUV = uv;
    if (isHorz) finalUV.y += finalOffset * stepLen;
    else        finalUV.x += finalOffset * stepLen;

    vec3 aaColor = textureLod(uColorLuma, finalUV, 0.0).rgb;
    outColor = vec4(aaColor, dot(aaColor, vec3(0.299, 0.587, 0.114)));
}
