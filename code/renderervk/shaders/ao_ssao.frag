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

const float PI = 3.14159265359;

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

    vec3 up = (abs(N.z) < 0.999) ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 T  = normalize(cross(up, N));
    vec3 B  = cross(N, T);

    vec2  noise       = spatialNoise(gl_FragCoord.xy);
    float angleOffset = noise.x * (2.0 * PI);
    int   sampleCount = clamp(pc.sliceOrSampleCount, 4, 64);

    float occ = 0.0;
    for (int i = 0; i < sampleCount; ++i) {
        float u      = (float(i) + 0.5) / float(sampleCount);
        float scale  = mix(0.10, 1.0, u * u);
        float theta  = float(i) * 2.39996323 + angleOffset;
        float cosPhi = fract(u * 7.54877666 + noise.y) * 0.85 + 0.15;
        float sinPhi = sqrt(max(0.0, 1.0 - cosPhi * cosPhi));

        vec3 dir       = T * (cos(theta) * sinPhi) + B * (sin(theta) * sinPhi) + N * cosPhi;
        vec3 samplePos = P + dir * (scale * pc.radius);

        if (samplePos.z <= pc.zNear) continue;

        vec2 sampleUV = (samplePos.xy / (samplePos.z * pc.tanHalfFov)) * 0.5 + 0.5;
        if (sampleUV.x < 0.0 || sampleUV.x > 1.0 || sampleUV.y < 0.0 || sampleUV.y > 1.0) continue;

        float d = textureLod(uSrcTex, sampleUV, 0.0).r;
        if (isSkyOrViewmodel(d)) continue;

        float occluderZ  = linearizeDepth(d);
        float rangeCheck = smoothstep(0.0, 1.0, pc.radius / max(abs(P.z - occluderZ), 1e-3));
        occ += ((occluderZ < (samplePos.z - pc.bias)) ? 1.0 : 0.0) * rangeCheck;
    }

    float visibility = 1.0 - (occ / float(sampleCount));
    outAO = vec4(applyFinalAO(visibility, viewZ), normZ, 0.0, 1.0);
}
