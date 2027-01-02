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

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outAO;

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

bool isSkyOrViewmodel(float rawDepth) {
    float d;
    if ((pc.flags & 2u) != 0u) {
        d = (pc.zFar - (pc.zNear * pc.zFar) / max(rawDepth, pc.zNear)) / max(pc.zFar - pc.zNear, 1e-4);
    } else {
        bool revZ = (pc.flags & 1u) != 0u;
        d = revZ ? (1.0 - rawDepth) : rawDepth;
    }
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
        return;
    }

    vec3 P = reconstructViewPos(fragUV, viewZ);
    vec3 N = reconstructViewNormal(fragUV, P);
    vec3 V = normalize(-P);

    P += N * (pc.bias * 0.05 * max(viewZ * 0.01, 1.0));

    vec2 screenRadiusUV = vec2(pc.radius) / max(2.0 * viewZ * pc.tanHalfFov, vec2(1e-4));
    float maxUVRadius   = 0.16;
    float maxAxis       = max(screenRadiusUV.x, screenRadiusUV.y);
    if (maxAxis > maxUVRadius) {
        screenRadiusUV *= (maxUVRadius / maxAxis);
    }
    if (maxAxis < max(pc.invSrcSize.x, pc.invSrcSize.y) * 1.25) {
        outAO = vec4(1.0, normZ, 0.0, 1.0);
        return;
    }

    int slices = clamp(pc.sliceOrSampleCount, 1, 8);
    int steps  = clamp(pc.stepsPerSlice, 2, 10);

    float falloffFrom = pc.radius * clamp(pc.falloffStart, 0.0, 1.0);
    float falloffSpan = max(pc.radius - falloffFrom, 1e-3);
    float invFalloff  = 1.0 / falloffSpan;

    vec2 noise = spatialNoise(gl_FragCoord.xy);
    float visibilitySum = 0.0;

    for (int s = 0; s < slices; ++s) {
        float phi   = (PI / float(slices)) * (float(s) + noise.x);
        vec2  dir2  = vec2(cos(phi), sin(phi));

        vec3 directionVec  = vec3(dir2.x, dir2.y, 0.0);
        vec3 orthoDir      = directionVec - dot(directionVec, V) * V;
        vec3 axis          = normalize(cross(directionVec, V));
        vec3 projNormal    = N - axis * dot(N, axis);
        float projNormalLen = max(length(projNormal), 1e-5);

        float cosNorm  = clamp(dot(projNormal, V) / projNormalLen, -1.0, 1.0);
        float signNorm = (dot(projNormal, orthoDir) >= 0.0) ? 1.0 : -1.0;
        float n        = signNorm * fastAcos(cosNorm);

        float lowHorizonCos0 =  sin(n);
        float lowHorizonCos1 = -sin(n);
        float horizonCos0    = lowHorizonCos0;
        float horizonCos1    = lowHorizonCos1;
        vec2  stepUVBase     = dir2 * screenRadiusUV;

        for (int stepIdx = 0; stepIdx < steps; ++stepIdx) {
            float t = (float(stepIdx) + noise.y) / float(steps);
            t = max(t * t, 0.02);

            vec2 uvOffset = stepUVBase * t;

            vec2 uv0 = fragUV - uvOffset;
            if (uv0.x >= 0.0 && uv0.x <= 1.0 && uv0.y >= 0.0 && uv0.y <= 1.0) {
                float d0 = textureLod(uSrcTex, uv0, 0.0).r;
                if (!isSkyOrViewmodel(d0)) {
                    vec3  sPos0  = reconstructViewPos(uv0, linearizeDepth(d0));
                    vec3  delta0 = sPos0 - P;
                    float dist0  = length(delta0);
                    float cos0   = dot(delta0, V) / max(dist0, 1e-4);
                    float w0     = clamp(1.0 - (dist0 - falloffFrom) * invFalloff, 0.0, 1.0);
                    horizonCos0  = max(horizonCos0, mix(lowHorizonCos0, cos0, w0));
                }
            }

            vec2 uv1 = fragUV + uvOffset;
            if (uv1.x >= 0.0 && uv1.x <= 1.0 && uv1.y >= 0.0 && uv1.y <= 1.0) {
                float d1 = textureLod(uSrcTex, uv1, 0.0).r;
                if (!isSkyOrViewmodel(d1)) {
                    vec3  sPos1  = reconstructViewPos(uv1, linearizeDepth(d1));
                    vec3  delta1 = sPos1 - P;
                    float dist1  = length(delta1);
                    float cos1   = dot(delta1, V) / max(dist1, 1e-4);
                    float w1     = clamp(1.0 - (dist1 - falloffFrom) * invFalloff, 0.0, 1.0);
                    horizonCos1  = max(horizonCos1, mix(lowHorizonCos1, cos1, w1));
                }
            }
        }

        float h1 = -fastAcos(clamp(horizonCos0, -1.0, 1.0));
        float h2 =  fastAcos(clamp(horizonCos1, -1.0, 1.0));

        h1 = n + clamp(h1 - n, -HALF_PI, HALF_PI);
        h2 = n + clamp(h2 - n, -HALF_PI, HALF_PI);

        float iarc1 = (-cos(2.0 * h1 - n) + cosNorm + 2.0 * h1 * sin(n)) * 0.25;
        float iarc2 = (-cos(2.0 * h2 - n) + cosNorm + 2.0 * h2 * sin(n)) * 0.25;

        visibilitySum += projNormalLen * clamp(iarc1 + iarc2, 0.0, 1.0);
    }

    float visibility = visibilitySum / float(slices);
    outAO = vec4(applyFinalAO(visibility, viewZ), normZ, 0.0, 1.0);
}
