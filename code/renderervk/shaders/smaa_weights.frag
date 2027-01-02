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

layout(set = 0, binding = 0) uniform sampler2D uTex0; /* edges */
layout(set = 1, binding = 0) uniform sampler2D uTex1; /* AreaTex */
layout(set = 2, binding = 0) uniform sampler2D uTex2; /* SearchTex */

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

const float SMAA_AREATEX_MAX_DIST   = 16.0;
const vec2  SMAA_AREATEX_PIXEL_SIZE = 1.0 / vec2(160.0, 560.0);
const float SMAA_AREATEX_SUBTEX_SZ  = 1.0 / 7.0;
const vec2  SMAA_SEARCHTEX_SIZE     = vec2(66.0, 33.0);
const vec2  SMAA_SEARCHTEX_PACKED   = vec2(64.0, 16.0);

float smaaSearchLength(vec2 e, float offset) {
    vec2 scale = SMAA_SEARCHTEX_SIZE * vec2(0.5, -1.0) + vec2(-1.0, 1.0);
    vec2 bias  = SMAA_SEARCHTEX_SIZE * vec2(offset, 1.0) + vec2(0.5, -0.5);
    scale *= 1.0 / SMAA_SEARCHTEX_PACKED;
    bias  *= 1.0 / SMAA_SEARCHTEX_PACKED;
    return textureLod(uTex2, scale * e + bias, 0.0).r;
}

float smaaSearchXLeft(vec2 coord, float endX) {
    vec2 e = vec2(0.0, 1.0);
    while (coord.x > endX && e.g > 0.8281 && e.r == 0.0) {
        e = textureLod(uTex0, coord, 0.0).rg;
        coord.x -= 2.0 * pc.rtMetrics.x;
    }
    float offset = -(255.0 / 127.0) * smaaSearchLength(e, 0.0) + 3.25;
    return pc.rtMetrics.x * offset + coord.x;
}

float smaaSearchXRight(vec2 coord, float endX) {
    vec2 e = vec2(0.0, 1.0);
    while (coord.x < endX && e.g > 0.8281 && e.r == 0.0) {
        e = textureLod(uTex0, coord, 0.0).rg;
        coord.x += 2.0 * pc.rtMetrics.x;
    }
    float offset = -(255.0 / 127.0) * smaaSearchLength(e, 0.5) + 3.25;
    return -pc.rtMetrics.x * offset + coord.x;
}

float smaaSearchYUp(vec2 coord, float endY) {
    vec2 e = vec2(1.0, 0.0);
    while (coord.y > endY && e.r > 0.8281 && e.g == 0.0) {
        e = textureLod(uTex0, coord, 0.0).rg;
        coord.y -= 2.0 * pc.rtMetrics.y;
    }
    float offset = -(255.0 / 127.0) * smaaSearchLength(e.gr, 0.0) + 3.25;
    return pc.rtMetrics.y * offset + coord.y;
}

float smaaSearchYDown(vec2 coord, float endY) {
    vec2 e = vec2(1.0, 0.0);
    while (coord.y < endY && e.r > 0.8281 && e.g == 0.0) {
        e = textureLod(uTex0, coord, 0.0).rg;
        coord.y += 2.0 * pc.rtMetrics.y;
    }
    float offset = -(255.0 / 127.0) * smaaSearchLength(e.gr, 0.5) + 3.25;
    return -pc.rtMetrics.y * offset + coord.y;
}

vec2 smaaArea(vec2 dist, float e1, float e2, float subOffset) {
    vec2 uv = vec2(SMAA_AREATEX_MAX_DIST) * round(4.0 * vec2(e1, e2)) + dist;
    uv = SMAA_AREATEX_PIXEL_SIZE * uv + 0.5 * SMAA_AREATEX_PIXEL_SIZE;
    uv.y += SMAA_AREATEX_SUBTEX_SZ * subOffset;
    return textureLod(uTex1, uv, 0.0).rg;
}

void detectHorzCorner(inout vec2 weights, vec4 texcoord, vec2 d) {
    vec2 leftRight = step(d.xy, d.yx);
    vec2 rounding  = (1.0 - clamp(pc.cornerRounding, 0.0, 1.0)) * leftRight;
    rounding /= max(leftRight.x + leftRight.y, 1e-5);
    vec2 factor = vec2(1.0);
    factor.x -= rounding.x * textureLod(uTex0, texcoord.xy + vec2(0.0,  1.0) * pc.rtMetrics.xy, 0.0).r;
    factor.x -= rounding.y * textureLod(uTex0, texcoord.zw + vec2(1.0,  1.0) * pc.rtMetrics.xy, 0.0).r;
    factor.y -= rounding.x * textureLod(uTex0, texcoord.xy + vec2(0.0, -2.0) * pc.rtMetrics.xy, 0.0).r;
    factor.y -= rounding.y * textureLod(uTex0, texcoord.zw + vec2(1.0, -2.0) * pc.rtMetrics.xy, 0.0).r;
    weights *= clamp(factor, 0.0, 1.0);
}

void detectVertCorner(inout vec2 weights, vec4 texcoord, vec2 d) {
    vec2 leftRight = step(d.xy, d.yx);
    vec2 rounding  = (1.0 - clamp(pc.cornerRounding, 0.0, 1.0)) * leftRight;
    rounding /= max(leftRight.x + leftRight.y, 1e-5);
    vec2 factor = vec2(1.0);
    factor.x -= rounding.x * textureLod(uTex0, texcoord.xy + vec2( 1.0, 0.0) * pc.rtMetrics.xy, 0.0).g;
    factor.x -= rounding.y * textureLod(uTex0, texcoord.zw + vec2( 1.0, 1.0) * pc.rtMetrics.xy, 0.0).g;
    factor.y -= rounding.x * textureLod(uTex0, texcoord.xy + vec2(-2.0, 0.0) * pc.rtMetrics.xy, 0.0).g;
    factor.y -= rounding.y * textureLod(uTex0, texcoord.zw + vec2(-2.0, 1.0) * pc.rtMetrics.xy, 0.0).g;
    weights *= clamp(factor, 0.0, 1.0);
}

void main() {
    vec2 uv = fragUV;
    vec2 px = pc.rtMetrics.xy;
    vec2 pixcoord = uv * pc.rtMetrics.zw;
    vec4 weights = vec4(0.0);
    vec2 e = textureLod(uTex0, uv, 0.0).rg;
    float searchSpan = 2.0 * float(max(pc.maxSearchSteps, 1));

    if (e.g > 0.0) {
        vec2 offL = uv + vec2(-0.25, -0.125) * px;
        vec2 offR = uv + vec2( 1.25, -0.125) * px;
        vec2 d;
        d.x = smaaSearchXLeft(offL, offL.x - searchSpan * px.x);
        d.y = smaaSearchXRight(offR, offR.x + searchSpan * px.x);
        vec2 dist  = abs(round(pc.rtMetrics.zz * d - pixcoord.xx));
        vec2 sqrtD = sqrt(dist);
        float e1 = textureLod(uTex0, vec2(d.x, uv.y), 0.0).r;
        float e2 = textureLod(uTex0, vec2(d.y + px.x, uv.y), 0.0).r;
        weights.rg = smaaArea(sqrtD, e1, e2, 0.0);
        detectHorzCorner(weights.rg, vec4(d.x, uv.y, d.y, uv.y), dist);
    }

    if (e.r > 0.0) {
        vec2 offU = uv + vec2(-0.125, -0.25) * px;
        vec2 offD = uv + vec2(-0.125,  1.25) * px;
        vec2 d;
        d.x = smaaSearchYUp(offU, offU.y - searchSpan * px.y);
        d.y = smaaSearchYDown(offD, offD.y + searchSpan * px.y);
        vec2 dist  = abs(round(pc.rtMetrics.ww * d - pixcoord.yy));
        vec2 sqrtD = sqrt(dist);
        float e1 = textureLod(uTex0, vec2(uv.x, d.x), 0.0).g;
        float e2 = textureLod(uTex0, vec2(uv.x, d.y + px.y), 0.0).g;
        weights.ba = smaaArea(sqrtD, e1, e2, 0.0);
        detectVertCorner(weights.ba, vec4(uv.x, d.x, uv.x, d.y), dist);
    }

    outColor = weights;
}
