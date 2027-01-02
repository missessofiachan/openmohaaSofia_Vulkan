#version 450

layout(set = 0, binding = 0) uniform sampler2D      uSceneDepth;
layout(set = 0, binding = 1) uniform sampler2DArray uShadowCSM;
layout(set = 0, binding = 2) uniform sampler2D      uShadowAtlas;

layout(std140, set = 0, binding = 3) uniform AtmosphereUBO {
    vec4 camOriginAndZNear;
    vec4 camForwardAndZFar;
    vec4 camRightAndTanX;
    vec4 camUpAndTanY;

    vec4 sunDirAndAlign;
    vec4 sunScreenUVAndFade;

    vec4 fogColorAndDensity;
    vec4 sunScatterColorAndPower;
    vec4 heightParams;
    vec4 fogLimits;
    vec4 mistNoiseParams;

    vec4 godrayTintAndIntensity;
    uint atmoFlags;
    float pad0;
    float pad1;
    float pad2;

    vec4 shadowTintAndIntensity;
    vec4 shadowParams;
} atmo;

struct EntityShadowTile {
    mat4 lightViewProj;
    vec4 worldCenterAndRadius;
    vec4 atlasUvRect;
    vec4 lightDirAndFade;
};

layout(std140, set = 0, binding = 4) uniform ShadowUBO {
    mat4 csmViewProj[3];
    vec4 csmSplitsAndMaxDist;  // x,y,z = cascade splits, w = csmMaxDist
    vec4 csmTexelSizes;        // x,y,z = world texel size per cascade, w = normalBias
    vec4 pcssParams;           // x = pcssLightSize, y = pcfRadius, z = depthBias, w = cascadeBlend
    vec4 sscsParams;           // x = length, y = thickness, z = bias, w = strength
    vec4 sscsExtra;            // x = maxDist, y = steps, z = invResX, w = invResY
    uint shadowFlags;          // bit0:csm, bit1:atlas, bit2:sscs, bit3:pcss, bit4:hybrid, bit5:revZ, bit6:linZ
    uint activeEntityCount;
    float pad0;
    float pad1;
    EntityShadowTile tiles[16];
} sh;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outShadow;

const float PI = 3.14159265359;

float linearizeDepth(float rawDepth) {
    float zNear = atmo.camOriginAndZNear.w;
    float zFar  = atmo.camForwardAndZFar.w;
    if ((sh.shadowFlags & 64u) != 0u) {
        return max(rawDepth, zNear);
    }
    bool revZ = (sh.shadowFlags & 32u) != 0u;
    float d = revZ ? (1.0 - rawDepth) : rawDepth;
    return (zNear * zFar) / max(zFar - d * (zFar - zNear), 1e-4);
}

float normalizedDepth01(float rawDepth) {
    float zNear = atmo.camOriginAndZNear.w;
    float zFar  = atmo.camForwardAndZFar.w;
    if ((sh.shadowFlags & 64u) != 0u) {
        return (zFar - (zNear * zFar) / max(rawDepth, zNear)) / max(zFar - zNear, 1e-4);
    }
    bool revZ = (sh.shadowFlags & 32u) != 0u;
    return revZ ? (1.0 - rawDepth) : rawDepth;
}

vec3 reconstructWorldPos(vec2 uv, float viewZ, out vec3 outRayDir) {
    vec2 ndc = uv * 2.0 - 1.0;
    outRayDir = normalize(
        atmo.camForwardAndZFar.xyz +
        atmo.camRightAndTanX.xyz * (ndc.x * atmo.camRightAndTanX.w) -
        atmo.camUpAndTanY.xyz    * (ndc.y * atmo.camUpAndTanY.w));
    float dist = viewZ / max(dot(outRayDir, atmo.camForwardAndZFar.xyz), 1e-4);
    return atmo.camOriginAndZNear.xyz + outRayDir * dist;
}

vec3 reconstructWorldNormal(vec2 uv, vec3 centerWorld) {
    vec2 px = sh.sscsExtra.zw;
    vec3 rL, rR, rU, rD;
    float zL = linearizeDepth(textureLod(uSceneDepth, uv + vec2(-px.x,  0.0), 0.0).r);
    float zR = linearizeDepth(textureLod(uSceneDepth, uv + vec2( px.x,  0.0), 0.0).r);
    float zU = linearizeDepth(textureLod(uSceneDepth, uv + vec2( 0.0, -px.y), 0.0).r);
    float zD = linearizeDepth(textureLod(uSceneDepth, uv + vec2( 0.0,  px.y), 0.0).r);

    vec3 pL = reconstructWorldPos(uv + vec2(-px.x,  0.0), zL, rL);
    vec3 pR = reconstructWorldPos(uv + vec2( px.x,  0.0), zR, rR);
    vec3 pU = reconstructWorldPos(uv + vec2( 0.0, -px.y), zU, rU);
    vec3 pD = reconstructWorldPos(uv + vec2( 0.0,  px.y), zD, rD);

    vec3 dPdx = (dot(pR - centerWorld, pR - centerWorld) < dot(centerWorld - pL, centerWorld - pL))
                    ? (pR - centerWorld) : (centerWorld - pL);
    vec3 dPdy = (dot(pD - centerWorld, pD - centerWorld) < dot(centerWorld - pU, centerWorld - pU))
                    ? (pD - centerWorld) : (centerWorld - pU);

    vec3 n = cross(dPdx, dPdy);
    float len2 = dot(n, n);
    return (len2 > 1e-10) ? (n * inversesqrt(len2)) : vec3(0.0, 0.0, 1.0);
}

vec2 vogelDiskSample(int idx, int count, float phi) {
    float r = sqrt((float(idx) + 0.5) / float(count));
    float theta = float(idx) * 2.39996323 + phi;
    return vec2(cos(theta), sin(theta)) * r;
}

float evalCascade(int c, vec3 worldPos, vec3 worldNormal, float phi) {
    float texelWorld = (c == 0) ? sh.csmTexelSizes.x : ((c == 1) ? sh.csmTexelSizes.y : sh.csmTexelSizes.z);
    float ndotl = clamp(dot(worldNormal, atmo.sunDirAndAlign.xyz), 0.0, 1.0);
    vec3  posBiased = worldPos + worldNormal * (sh.csmTexelSizes.w * texelWorld * (1.0 + (1.0 - ndotl)));

    vec4 lp = sh.csmViewProj[c] * vec4(posBiased, 1.0);
    vec3 ndc = lp.xyz / max(lp.w, 1e-5);
    vec2 suv = ndc.xy * 0.5 + 0.5;
    if (suv.x <= 0.0 || suv.x >= 1.0 || suv.y <= 0.0 || suv.y >= 1.0 || ndc.z <= 0.0 || ndc.z >= 1.0) {
        return 1.0;
    }

    float receiverDepth = ndc.z - sh.pcssParams.z;
    vec2  texelUV = vec2(1.0) / vec2(textureSize(uShadowCSM, 0).xy);
    float filterRadius = sh.pcssParams.y;

    if ((sh.shadowFlags & 8u) != 0u) {
        float blockerSum = 0.0;
        int   blockerCount = 0;
        vec2  searchUV = texelUV * (sh.pcssParams.x * 4.0);
        for (int i = 0; i < 8; ++i) {
            vec2 off = vogelDiskSample(i, 8, phi) * searchUV;
            float d  = textureLod(uShadowCSM, vec3(suv + off, float(c)), 0.0).r;
            if (d < receiverDepth) {
                blockerSum += d;
                blockerCount++;
            }
        }
        if (blockerCount == 0) {
            return 1.0;
        }
        float avgBlocker = blockerSum / float(blockerCount);
        float penumbra = ((receiverDepth - avgBlocker) / max(avgBlocker, 1e-4)) * sh.pcssParams.x * 18.0;
        filterRadius = clamp(penumbra, 0.75, 6.0);
    }

    float lit = 0.0;
    vec2  pcfUV = texelUV * filterRadius;
    for (int i = 0; i < 16; ++i) {
        vec2 off = vogelDiskSample(i, 16, phi) * pcfUV;
        float d  = textureLod(uShadowCSM, vec3(suv + off, float(c)), 0.0).r;
        lit += (receiverDepth <= d) ? 1.0 : 0.0;
    }
    return lit * (1.0 / 16.0);
}

void main() {
    float rawDepth = textureLod(uSceneDepth, fragUV, 0.0).r;
    float viewZ    = linearizeDepth(rawDepth);
    float normZ    = clamp(viewZ / max(atmo.camForwardAndZFar.w, 1.0), 0.0, 1.0);
    float d01      = normalizedDepth01(rawDepth);

    if (d01 >= 0.9999 || d01 < atmo.sunScreenUVAndFade.w) {
        outShadow = vec4(1.0, normZ, 0.0, 1.0);
        return;
    }

    vec3 rayDir;
    vec3 worldPos    = reconstructWorldPos(fragUV, viewZ, rayDir);
    vec3 worldNormal = reconstructWorldNormal(fragUV, worldPos);
    float ign        = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    float phi        = ign * (2.0 * PI);

    float shadowVis = 1.0;

    /* 1. Sun Cascaded Shadow Maps */
    if ((sh.shadowFlags & 1u) != 0u && viewZ < sh.csmSplitsAndMaxDist.w) {
        int c = 2;
        if (viewZ < sh.csmSplitsAndMaxDist.x) c = 0;
        else if (viewZ < sh.csmSplitsAndMaxDist.y) c = 1;

        float csmVis = evalCascade(c, worldPos, worldNormal, phi);
        if (c < 2) {
            float splitEnd = (c == 0) ? sh.csmSplitsAndMaxDist.x : sh.csmSplitsAndMaxDist.y;
            float blendW   = splitEnd * 0.12;
            if (viewZ > splitEnd - blendW) {
                float nextVis = evalCascade(c + 1, worldPos, worldNormal, phi);
                float t = clamp((viewZ - (splitEnd - blendW)) / max(blendW, 1e-3), 0.0, 1.0);
                csmVis = mix(csmVis, nextVis, t);
            }
        }
        float farFade = smoothstep(sh.csmSplitsAndMaxDist.w * 0.85, sh.csmSplitsAndMaxDist.w, viewZ);
        csmVis = mix(csmVis, 1.0, farFade);
        shadowVis = min(shadowVis, csmVis);
    }

    /* 2. Lightgrid-Driven Dynamic Entity Shadow Atlas */
    if ((sh.shadowFlags & 2u) != 0u && sh.activeEntityCount > 0u) {
        vec2 atlasTexel = vec2(1.0) / vec2(textureSize(uShadowAtlas, 0));
        uint count = min(sh.activeEntityCount, 16u);
        for (uint i = 0u; i < count; ++i) {
            vec3 toCenter = worldPos - sh.tiles[i].worldCenterAndRadius.xyz;
            float r = sh.tiles[i].worldCenterAndRadius.w;
            if (dot(toCenter, toCenter) > r * r) {
                continue;
            }
            vec3 posBiased = worldPos + worldNormal * (sh.csmTexelSizes.w * 0.75);
            vec4 lp = sh.tiles[i].lightViewProj * vec4(posBiased, 1.0);
            vec3 ndc = lp.xyz / max(lp.w, 1e-5);
            vec2 luv = ndc.xy * 0.5 + 0.5;
            if (luv.x <= 0.0 || luv.x >= 1.0 || luv.y <= 0.0 || luv.y >= 1.0 || ndc.z <= 0.0 || ndc.z >= 1.0) {
                continue;
            }

            float edgeDist = min(min(luv.x, 1.0 - luv.x), min(luv.y, 1.0 - luv.y));
            float borderFade = smoothstep(0.0, 0.08, edgeDist);
            vec2  atlasUV = mix(sh.tiles[i].atlasUvRect.xy, sh.tiles[i].atlasUvRect.zw, luv);
            float receiverDepth = ndc.z - sh.pcssParams.z * 1.5;

            float lit = 0.0;
            for (int t = 0; t < 12; ++t) {
                vec2 off = vogelDiskSample(t, 12, phi) * atlasTexel * sh.pcssParams.y;
                float d  = textureLod(uShadowAtlas, atlasUV + off, 0.0).r;
                lit += (receiverDepth <= d) ? 1.0 : 0.0;
            }
            float tileVis = mix(1.0, lit * (1.0 / 12.0), borderFade * sh.tiles[i].lightDirAndFade.w);
            shadowVis = min(shadowVis, tileVis);
        }
    }

    /* 3. Screen-Space Contact Shadows (SSCS) */
    if ((sh.shadowFlags & 4u) != 0u && viewZ < sh.sscsExtra.x) {
        int steps = clamp(int(sh.sscsExtra.y + 0.5), 6, 20);
        vec3 stepWorld = atmo.sunDirAndAlign.xyz * (sh.sscsParams.x / float(steps));
        vec3 curWorld  = worldPos + worldNormal * 0.35 + stepWorld * ign;
        float sscsOcc  = 0.0;

        for (int s = 0; s < steps; ++s) {
            curWorld += stepWorld;
            vec3 rel = curWorld - atmo.camOriginAndZNear.xyz;
            float rayZ = dot(rel, atmo.camForwardAndZFar.xyz);
            if (rayZ <= atmo.camOriginAndZNear.w) break;

            float rx = dot(rel, atmo.camRightAndTanX.xyz) / (rayZ * atmo.camRightAndTanX.w);
            float ry = dot(rel, atmo.camUpAndTanY.xyz)    / (rayZ * atmo.camUpAndTanY.w);
            vec2  suv = vec2(0.5 + 0.5 * rx, 0.5 - 0.5 * ry);
            if (suv.x < 0.0 || suv.x > 1.0 || suv.y < 0.0 || suv.y > 1.0) break;

            float sceneZ = linearizeDepth(textureLod(uSceneDepth, suv, 0.0).r);
            float depthDiff = rayZ - sceneZ;
            if (depthDiff > sh.sscsParams.z && depthDiff < sh.sscsParams.y) {
                sscsOcc = 1.0;
                break;
            }
        }
        float distFade = 1.0 - smoothstep(sh.sscsExtra.x * 0.75, sh.sscsExtra.x, viewZ);
        float sscsVis  = 1.0 - sscsOcc * sh.sscsParams.w * distFade;
        shadowVis = min(shadowVis, sscsVis);
    }

    outShadow = vec4(shadowVis, normZ, 0.0, 1.0);
}
