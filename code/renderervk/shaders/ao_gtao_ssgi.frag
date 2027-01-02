#version 450

layout(std430, push_constant) uniform AoPC {
    vec2  invSrcSize;
    vec2  tanHalfFov;

    float zNear;
    float zFar;
    float radius;
    float bias;

    float intensity;
    float power;
    float falloffStart;
    float maxDistance;

    int   sliceOrSampleCount;
    int   stepsPerSlice;
    float viewmodelCutoff;
    uint  flags;

    float ssgiRadius;
    float ssgiThickness;
    float ssgiMaxBounceLum;
    float ssgiSkyIntensity;

    float ssgiMipBias;
    float ssgiSaturation;
    vec2  ssgiPad;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uSrcTex;
layout(set = 1, binding = 0) uniform sampler2D uSceneMips;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outAO;
layout(location = 1) out vec4 outGI;

const float PI      = 3.14159265359;
const float HALF_PI = 1.57079632679;

float linearizeDepth(float rawDepth) {
    if ((pc.flags & 2u) != 0u) {
        return max(rawDepth, pc.zNear);
    }
    bool revZ = (pc.flags & 1u) != 0u;
    float d = revZ ? (1.0 - rawDepth) : rawDepth;
    return (pc.zNear * pc.zFar) / max(pc.zFar - d * (pc.zFar - pc.zNear), 1e-4);
}

float normalizedDepth01(float rawDepth) {
    if ((pc.flags & 2u) != 0u) {
        return (pc.zFar - (pc.zNear * pc.zFar) / max(rawDepth, pc.zNear)) / max(pc.zFar - pc.zNear, 1e-4);
    }
    bool revZ = (pc.flags & 1u) != 0u;
    return revZ ? (1.0 - rawDepth) : rawDepth;
}

bool isSkyOrViewmodel(float rawDepth) {
    float d = normalizedDepth01(rawDepth);
    return (d >= 0.9999) || (pc.viewmodelCutoff > 0.0 && d < pc.viewmodelCutoff);
}

vec3 reconstructViewPos(vec2 uv, float viewZ) {
    vec2 ndc = uv * 2.0 - 1.0;
    return vec3(ndc * pc.tanHalfFov * viewZ, viewZ);
}

vec3 reconstructViewNormal(vec2 uv, vec3 centerPos) {
    vec2 px = pc.invSrcSize;

    float zL = linearizeDepth(textureLod(uSrcTex, uv + vec2(-px.x,  0.0), 0.0).r);
    float zR = linearizeDepth(textureLod(uSrcTex, uv + vec2( px.x,  0.0), 0.0).r);
    float zU = linearizeDepth(textureLod(uSrcTex, uv + vec2( 0.0, -px.y), 0.0).r);
    float zD = linearizeDepth(textureLod(uSrcTex, uv + vec2( 0.0,  px.y), 0.0).r);

    vec3 pL = reconstructViewPos(uv + vec2(-px.x,  0.0), zL);
    vec3 pR = reconstructViewPos(uv + vec2( px.x,  0.0), zR);
    vec3 pU = reconstructViewPos(uv + vec2( 0.0, -px.y), zU);
    vec3 pD = reconstructViewPos(uv + vec2( 0.0,  px.y), zD);

    vec3 dPdx = (abs(zR - centerPos.z) < abs(centerPos.z - zL)) ? (pR - centerPos) : (centerPos - pL);
    vec3 dPdy = (abs(zD - centerPos.z) < abs(centerPos.z - zU)) ? (pD - centerPos) : (centerPos - pU);

    vec3 n = cross(dPdy, dPdx);
    float lenSq = dot(n, n);
    return (lenSq > 1e-10) ? (n * inversesqrt(lenSq)) : vec3(0.0, 0.0, -1.0);
}

vec2 spatialNoise(vec2 pixelPos) {
    float frame = float((pc.flags >> 8u) & 0xFFu);
    vec2 p = pixelPos + frame * vec2(5.588238, 13.719123);
    float n1 = fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715))));
    float n2 = fract(52.9829189 * fract(dot(p + 17.0, vec2(0.06711056, 0.00583715))));
    return vec2(n1, n2);
}

float fastAcos(float x) {
    float ax = abs(x);
    float res = -0.156583 * ax + HALF_PI;
    res *= sqrt(clamp(1.0 - ax, 0.0, 1.0));
    return (x >= 0.0) ? res : (PI - res);
}

float integrateSliceArc(float h, float n, float cosN, float sinN) {
    return (-cos(2.0 * h - n) + cosN + 2.0 * h * sinN) * 0.25;
}

float applyFinalAO(float visibility, float viewZ) {
    float ao = clamp(visibility, 0.0, 1.0);
    ao = pow(ao, max(pc.power, 0.1));
    ao = clamp(1.0 - (1.0 - ao) * pc.intensity, 0.0, 1.0);

    if (pc.maxDistance > 1.0) {
        float fade = smoothstep(pc.maxDistance * 0.75, pc.maxDistance, viewZ);
        ao = mix(ao, 1.0, fade);
    }
    return ao;
}

void main() {
    float rawDepth = textureLod(uSrcTex, fragUV, 0.0).r;
    float viewZ    = linearizeDepth(rawDepth);
    float normZ    = clamp(viewZ / max(pc.zFar, 1.0), 0.0, 1.0);

    if (isSkyOrViewmodel(rawDepth) || (pc.maxDistance > 1.0 && viewZ >= pc.maxDistance)) {
        outAO = vec4(1.0, normZ, 0.0, 1.0);
        outGI = vec4(0.0, 0.0, 0.0, normZ);
        return;
    }

    vec3 P = reconstructViewPos(fragUV, viewZ);
    vec3 N = reconstructViewNormal(fragUV, P);
    vec3 V = normalize(-P);

    P += N * (pc.bias * 0.05 * max(viewZ * 0.01, 1.0));

    float marchWorldRadius = max(pc.radius, pc.ssgiRadius);
    vec2  screenRadiusUV   = vec2(marchWorldRadius) / max(2.0 * viewZ * pc.tanHalfFov, vec2(1e-4));
    float maxUVRadius      = 0.24;
    float maxAxis          = max(screenRadiusUV.x, screenRadiusUV.y);
    if (maxAxis > maxUVRadius) {
        screenRadiusUV *= (maxUVRadius / maxAxis);
    }
    if (maxAxis < max(pc.invSrcSize.x, pc.invSrcSize.y) * 1.25) {
        outAO = vec4(1.0, normZ, 0.0, 1.0);
        outGI = vec4(0.0, 0.0, 0.0, normZ);
        return;
    }

    int slices = clamp(pc.sliceOrSampleCount, 1, 8);
    int steps  = clamp(pc.stepsPerSlice, 2, 10);

    float aoFalloffFrom = pc.radius * clamp(pc.falloffStart, 0.0, 1.0);
    float aoInvFalloff  = 1.0 / max(pc.radius - aoFalloffFrom, 1e-3);

    float giFalloffFrom = pc.ssgiRadius * 0.35;
    float giInvFalloff  = 1.0 / max(pc.ssgiRadius - giFalloffFrom, 1e-3);

    vec2  noise = spatialNoise(gl_FragCoord.xy);
    float visibilitySum = 0.0;
    vec3  giAccum = vec3(0.0);

    for (int s = 0; s < slices; ++s) {
        float phi  = (PI / float(slices)) * (float(s) + noise.x);
        vec2  dir2 = vec2(cos(phi), sin(phi));

        vec3  directionVec  = vec3(dir2.x, dir2.y, 0.0);
        vec3  orthoDir      = directionVec - dot(directionVec, V) * V;
        vec3  axis          = normalize(cross(directionVec, V));
        vec3  projNormal    = N - axis * dot(N, axis);
        float projNormalLen = max(length(projNormal), 1e-5);

        float cosNorm  = clamp(dot(projNormal, V) / projNormalLen, -1.0, 1.0);
        float signNorm = (dot(projNormal, orthoDir) >= 0.0) ? 1.0 : -1.0;
        float n        = signNorm * fastAcos(cosNorm);
        float sinNorm  = sin(n);

        float lowHorizonCos0 =  sinNorm;
        float lowHorizonCos1 = -sinNorm;

        float aoHorizonCos0 = lowHorizonCos0;
        float aoHorizonCos1 = lowHorizonCos1;
        float giHorizonCos0 = lowHorizonCos0;
        float giHorizonCos1 = lowHorizonCos1;

        vec2 stepUVBase = dir2 * screenRadiusUV;

        for (int stepIdx = 0; stepIdx < steps; ++stepIdx) {
            float t = (float(stepIdx) + noise.y) / float(steps);
            t = max(t * t, 0.02);

            vec2  uvOffset  = stepUVBase * t;
            float pixelStep = length(uvOffset / pc.invSrcSize);
            float mip       = clamp(log2(max(pixelStep, 1.0)) + pc.ssgiMipBias, 0.0, 3.0);

            /* Side 0 (-dir2) */
            vec2 uv0 = fragUV - uvOffset;
            if (uv0.x >= 0.0 && uv0.x <= 1.0 && uv0.y >= 0.0 && uv0.y <= 1.0) {
                float d0  = textureLod(uSrcTex, uv0, 0.0).r;
                float d0n = normalizedDepth01(d0);
                if (d0n >= 0.9999) {
                    if (pc.ssgiSkyIntensity > 0.001) {
                        vec3 skyRad = textureLod(uSceneMips, uv0, 2.0).rgb;
                        giAccum += skyRad * (pc.ssgiSkyIntensity * 0.04 * projNormalLen);
                    }
                } else if (pc.viewmodelCutoff <= 0.0 || d0n >= pc.viewmodelCutoff) {
                    vec3  sPos0  = reconstructViewPos(uv0, linearizeDepth(d0));
                    vec3  delta0 = sPos0 - P;
                    float dist0  = length(delta0);
                    vec3  dir0   = delta0 / max(dist0, 1e-4);
                    float cos0   = dot(dir0, V);

                    float wAO0 = clamp(1.0 - (dist0 - aoFalloffFrom) * aoInvFalloff, 0.0, 1.0);
                    aoHorizonCos0 = max(aoHorizonCos0, mix(lowHorizonCos0, cos0, wAO0));

                    float wGI0 = clamp(1.0 - (dist0 - giFalloffFrom) * giInvFalloff, 0.0, 1.0);
                    if (cos0 > giHorizonCos0 && wGI0 > 0.0) {
                        float prevH = clamp(-fastAcos(clamp(giHorizonCos0, -1.0, 1.0)), n - HALF_PI, n + HALF_PI);
                        float newH  = clamp(-fastAcos(clamp(cos0,          -1.0, 1.0)), n - HALF_PI, n + HALF_PI);
                        float dSolidAngle = abs(integrateSliceArc(newH, n, cosNorm, sinNorm) -
                                                integrateSliceArc(prevH, n, cosNorm, sinNorm));
                        float nDot0 = clamp(dot(N, dir0), 0.0, 1.0);
                        float thick0 = clamp(pc.ssgiThickness / max(dist0, pc.ssgiThickness), 0.25, 1.0);
                        vec3  rad0   = textureLod(uSceneMips, uv0, mip).rgb;
                        giAccum += rad0 * (dSolidAngle * projNormalLen * wGI0 * nDot0 * thick0);
                        giHorizonCos0 = mix(giHorizonCos0, cos0, wGI0);
                    }
                }
            }

            /* Side 1 (+dir2) */
            vec2 uv1 = fragUV + uvOffset;
            if (uv1.x >= 0.0 && uv1.x <= 1.0 && uv1.y >= 0.0 && uv1.y <= 1.0) {
                float d1  = textureLod(uSrcTex, uv1, 0.0).r;
                float d1n = normalizedDepth01(d1);
                if (d1n >= 0.9999) {
                    if (pc.ssgiSkyIntensity > 0.001) {
                        vec3 skyRad = textureLod(uSceneMips, uv1, 2.0).rgb;
                        giAccum += skyRad * (pc.ssgiSkyIntensity * 0.04 * projNormalLen);
                    }
                } else if (pc.viewmodelCutoff <= 0.0 || d1n >= pc.viewmodelCutoff) {
                    vec3  sPos1  = reconstructViewPos(uv1, linearizeDepth(d1));
                    vec3  delta1 = sPos1 - P;
                    float dist1  = length(delta1);
                    vec3  dir1   = delta1 / max(dist1, 1e-4);
                    float cos1   = dot(dir1, V);

                    float wAO1 = clamp(1.0 - (dist1 - aoFalloffFrom) * aoInvFalloff, 0.0, 1.0);
                    aoHorizonCos1 = max(aoHorizonCos1, mix(lowHorizonCos1, cos1, wAO1));

                    float wGI1 = clamp(1.0 - (dist1 - giFalloffFrom) * giInvFalloff, 0.0, 1.0);
                    if (cos1 > giHorizonCos1 && wGI1 > 0.0) {
                        float prevH = clamp(fastAcos(clamp(giHorizonCos1, -1.0, 1.0)), n - HALF_PI, n + HALF_PI);
                        float newH  = clamp(fastAcos(clamp(cos1,          -1.0, 1.0)), n - HALF_PI, n + HALF_PI);
                        float dSolidAngle = abs(integrateSliceArc(newH, n, cosNorm, sinNorm) -
                                                integrateSliceArc(prevH, n, cosNorm, sinNorm));
                        float nDot1 = clamp(dot(N, dir1), 0.0, 1.0);
                        float thick1 = clamp(pc.ssgiThickness / max(dist1, pc.ssgiThickness), 0.25, 1.0);
                        vec3  rad1   = textureLod(uSceneMips, uv1, mip).rgb;
                        giAccum += rad1 * (dSolidAngle * projNormalLen * wGI1 * nDot1 * thick1);
                        giHorizonCos1 = mix(giHorizonCos1, cos1, wGI1);
                    }
                }
            }
        }

        float h1 = n + clamp(-fastAcos(clamp(aoHorizonCos0, -1.0, 1.0)) - n, -HALF_PI, HALF_PI);
        float h2 = n + clamp( fastAcos(clamp(aoHorizonCos1, -1.0, 1.0)) - n, -HALF_PI, HALF_PI);

        float iarc1 = integrateSliceArc(h1, n, cosNorm, sinNorm);
        float iarc2 = integrateSliceArc(h2, n, cosNorm, sinNorm);
        visibilitySum += projNormalLen * clamp(iarc1 + iarc2, 0.0, 1.0);
    }

    float visibility = visibilitySum / float(slices);
    vec3  gi = giAccum / float(slices);
    float giLuma = dot(gi, vec3(0.2126, 0.7152, 0.0722));
    gi = max(mix(vec3(giLuma), gi, pc.ssgiSaturation), vec3(0.0));
    gi = min(gi, vec3(pc.ssgiMaxBounceLum * 2.0));

    outAO = vec4(applyFinalAO(visibility, viewZ), normZ, 0.0, 1.0);
    outGI = vec4(gi, normZ);
}
