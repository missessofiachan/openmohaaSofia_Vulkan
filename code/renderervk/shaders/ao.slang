// ao.slang — GTAO (Horizon-Based) + SSAO (Hemisphere)
import post_common;

[vk::binding(0, 0)] Sampler2D uSrcTex;

static const float PI      = 3.14159265359;
static const float HALF_PI = 1.57079632679;

// 64 bytes — shared by fsGTAO and fsSSAO
struct AoPC
{
    float2 invSrcSize;         // 0..7   1/aoWidth, 1/aoHeight
    float2 tanHalfFov;         // 8..15  (1.0 / abs(proj[0][0]), 1.0 / abs(proj[1][1]))

    float  zNear;              // 16..19
    float  zFar;               // 20..23
    float  radius;             // 24..27 World units (default 36.0 = ~0.9m in Quake units)
    float  bias;               // 28..31 SSAO depth bias / GTAO normal bias (default 1.5 units)

    float  intensity;          // 32..35 Occlusion strength (default 1.15)
    float  power;              // 36..39 Final visibility exponent (default 1.8)
    float  falloffStart;       // 40..43 Fraction of radius where attenuation starts (default 0.615)
    float  maxDistance;        // 44..47 Fade AO to 1.0 before farplane fog (default 2400.0)

    int    sliceOrSampleCount; // 48..51 GTAO slices (2..4) | SSAO samples (12..32)
    int    stepsPerSlice;      // 52..55 GTAO steps per side (3..6)
    float  viewmodelCutoff;    // 56..59 Depth cutoff for RF_DEPTHHACK gun (0.305, or 0.0 if pre-gun)
    uint   flags;              // 60..63 bit 0: reversedZ, bit 1: inputIsLinearZ, bits 8..15: frameIndex
};

[vk::push_constant]
ConstantBuffer<AoPC> pc;

float linearizeDepth(float rawDepth)
{
    if ((pc.flags & 2u) != 0u)
    {
        return max(rawDepth, pc.zNear);
    }
    bool revZ = (pc.flags & 1u) != 0u;
    float d = revZ ? (1.0 - rawDepth) : rawDepth;
    return (pc.zNear * pc.zFar) / max(pc.zFar - d * (pc.zFar - pc.zNear), 1e-4);
}

bool isSkyOrViewmodel(float rawDepth)
{
    float d;
    if ((pc.flags & 2u) != 0u)
    {
        d = (pc.zFar - (pc.zNear * pc.zFar) / max(rawDepth, pc.zNear)) / max(pc.zFar - pc.zNear, 1e-4);
    }
    else
    {
        bool revZ = (pc.flags & 1u) != 0u;
        d = revZ ? (1.0 - rawDepth) : rawDepth;
    }
    return (d >= 0.9999) || (pc.viewmodelCutoff > 0.0 && d < pc.viewmodelCutoff);
}

float3 reconstructViewPos(float2 uv, float viewZ)
{
    float2 ndc = uv * 2.0 - 1.0;
    return float3(ndc * pc.tanHalfFov * viewZ, viewZ);
}

float3 reconstructViewNormal(float2 uv, float3 centerPos)
{
    float2 px = pc.invSrcSize;

    float zL = linearizeDepth(uSrcTex.SampleLevel(uv + float2(-px.x,  0.0), 0.0).r);
    float zR = linearizeDepth(uSrcTex.SampleLevel(uv + float2( px.x,  0.0), 0.0).r);
    float zU = linearizeDepth(uSrcTex.SampleLevel(uv + float2( 0.0, -px.y), 0.0).r);
    float zD = linearizeDepth(uSrcTex.SampleLevel(uv + float2( 0.0,  px.y), 0.0).r);

    float3 pL = reconstructViewPos(uv + float2(-px.x,  0.0), zL);
    float3 pR = reconstructViewPos(uv + float2( px.x,  0.0), zR);
    float3 pU = reconstructViewPos(uv + float2( 0.0, -px.y), zU);
    float3 pD = reconstructViewPos(uv + float2( 0.0,  px.y), zD);

    float3 dPdx = (abs(zR - centerPos.z) < abs(centerPos.z - zL)) ? (pR - centerPos) : (centerPos - pL);
    float3 dPdy = (abs(zD - centerPos.z) < abs(centerPos.z - zU)) ? (pD - centerPos) : (centerPos - pU);

    float3 n = cross(dPdy, dPdx);
    float lenSq = dot(n, n);
    return (lenSq > 1e-10) ? (n * rsqrt(lenSq)) : float3(0.0, 0.0, -1.0);
}

float2 spatialNoise(float2 pixelPos)
{
    float frame = float((pc.flags >> 8u) & 0xFFu);
    float2 p = pixelPos + frame * float2(5.588238, 13.719123);
    float n1 = frac(52.9829189 * frac(dot(p, float2(0.06711056, 0.00583715))));
    float n2 = frac(52.9829189 * frac(dot(p + 17.0, float2(0.06711056, 0.00583715))));
    return float2(n1, n2);
}

float fastAcos(float x)
{
    float ax = abs(x);
    float res = -0.156583 * ax + HALF_PI;
    res *= sqrt(saturate(1.0 - ax));
    return (x >= 0.0) ? res : (PI - res);
}

float applyFinalAO(float visibility, float viewZ)
{
    float ao = saturate(visibility);
    ao = pow(ao, max(pc.power, 0.1));
    ao = saturate(1.0 - (1.0 - ao) * pc.intensity);

    if (pc.maxDistance > 1.0)
    {
        float fade = smoothstep(pc.maxDistance * 0.75, pc.maxDistance, viewZ);
        ao = lerp(ao, 1.0, fade);
    }
    return ao;
}

[shader("vertex")]
FullscreenVSOut vsMain(uint vid : SV_VertexID)
{
    return makeFullscreenTriangle(vid);
}

[shader("fragment")]
float4 fsGTAO(FullscreenVSOut input) : SV_Target0
{
    float rawDepth = uSrcTex.SampleLevel(input.uv, 0.0).r;
    float viewZ    = linearizeDepth(rawDepth);
    float normZ    = saturate(viewZ / max(pc.zFar, 1.0));

    if (isSkyOrViewmodel(rawDepth) || (pc.maxDistance > 1.0 && viewZ >= pc.maxDistance))
    {
        return float4(1.0, normZ, 0.0, 1.0);
    }

    float3 P = reconstructViewPos(input.uv, viewZ);
    float3 N = reconstructViewNormal(input.uv, P);
    float3 V = normalize(-P);

    P += N * (pc.bias * 0.05 * max(viewZ * 0.01, 1.0));

    float2 screenRadiusUV = float2(pc.radius) / max(2.0 * viewZ * pc.tanHalfFov, float2(1e-4));
    float  maxUVRadius    = 0.16;
    float  maxAxis        = max(screenRadiusUV.x, screenRadiusUV.y);
    if (maxAxis > maxUVRadius)
    {
        screenRadiusUV *= (maxUVRadius / maxAxis);
    }
    if (maxAxis < max(pc.invSrcSize.x, pc.invSrcSize.y) * 1.25)
    {
        return float4(1.0, normZ, 0.0, 1.0);
    }

    int slices = clamp(pc.sliceOrSampleCount, 1, 8);
    int steps  = clamp(pc.stepsPerSlice, 2, 10);

    float  falloffFrom = pc.radius * saturate(pc.falloffStart);
    float  falloffSpan = max(pc.radius - falloffFrom, 1e-3);
    float  invFalloff  = 1.0 / falloffSpan;

    float2 noise = spatialNoise(input.pos.xy);
    float  visibilitySum = 0.0;

    for (int s = 0; s < slices; ++s)
    {
        float phi   = (PI / float(slices)) * (float(s) + noise.x);
        float2 dir2 = float2(cos(phi), sin(phi));

        float3 directionVec  = float3(dir2.x, dir2.y, 0.0);
        float3 orthoDir      = directionVec - dot(directionVec, V) * V;
        float3 axis          = normalize(cross(directionVec, V));
        float3 projNormal    = N - axis * dot(N, axis);
        float  projNormalLen = max(length(projNormal), 1e-5);

        float  cosNorm       = clamp(dot(projNormal, V) / projNormalLen, -1.0, 1.0);
        float  signNorm      = (dot(projNormal, orthoDir) >= 0.0) ? 1.0 : -1.0;
        float  n             = signNorm * fastAcos(cosNorm);

        float  lowHorizonCos0 =  sin(n);
        float  lowHorizonCos1 = -sin(n);
        float  horizonCos0    = lowHorizonCos0;
        float  horizonCos1    = lowHorizonCos1;
        float2 stepUVBase     = dir2 * screenRadiusUV;

        for (int step = 0; step < steps; ++step)
        {
            float t = (float(step) + noise.y) / float(steps);
            t = max(t * t, 0.02);

            float2 uvOffset = stepUVBase * t;

            float2 uv0 = input.uv - uvOffset;
            if (all(uv0 >= 0.0) && all(uv0 <= 1.0))
            {
                float d0 = uSrcTex.SampleLevel(uv0, 0.0).r;
                if (!isSkyOrViewmodel(d0))
                {
                    float3 sPos0  = reconstructViewPos(uv0, linearizeDepth(d0));
                    float3 delta0 = sPos0 - P;
                    float  dist0  = length(delta0);
                    float  cos0   = dot(delta0, V) / max(dist0, 1e-4);
                    float  w0     = saturate(1.0 - (dist0 - falloffFrom) * invFalloff);
                    horizonCos0   = max(horizonCos0, lerp(lowHorizonCos0, cos0, w0));
                }
            }

            float2 uv1 = input.uv + uvOffset;
            if (all(uv1 >= 0.0) && all(uv1 <= 1.0))
            {
                float d1 = uSrcTex.SampleLevel(uv1, 0.0).r;
                if (!isSkyOrViewmodel(d1))
                {
                    float3 sPos1  = reconstructViewPos(uv1, linearizeDepth(d1));
                    float3 delta1 = sPos1 - P;
                    float  dist1  = length(delta1);
                    float  cos1   = dot(delta1, V) / max(dist1, 1e-4);
                    float  w1     = saturate(1.0 - (dist1 - falloffFrom) * invFalloff);
                    horizonCos1   = max(horizonCos1, lerp(lowHorizonCos1, cos1, w1));
                }
            }
        }

        float h1 = -fastAcos(clamp(horizonCos0, -1.0, 1.0));
        float h2 =  fastAcos(clamp(horizonCos1, -1.0, 1.0));

        h1 = n + clamp(h1 - n, -HALF_PI, HALF_PI);
        h2 = n + clamp(h2 - n, -HALF_PI, HALF_PI);

        float iarc1 = (-cos(2.0 * h1 - n) + cosNorm + 2.0 * h1 * sin(n)) * 0.25;
        float iarc2 = (-cos(2.0 * h2 - n) + cosNorm + 2.0 * h2 * sin(n)) * 0.25;

        visibilitySum += projNormalLen * saturate(iarc1 + iarc2);
    }

    float visibility = visibilitySum / float(slices);
    return float4(applyFinalAO(visibility, viewZ), normZ, 0.0, 1.0);
}

[shader("fragment")]
float4 fsSSAO(FullscreenVSOut input) : SV_Target0
{
    float rawDepth = uSrcTex.SampleLevel(input.uv, 0.0).r;
    float viewZ    = linearizeDepth(rawDepth);
    float normZ    = saturate(viewZ / max(pc.zFar, 1.0));

    if (isSkyOrViewmodel(rawDepth) || (pc.maxDistance > 1.0 && viewZ >= pc.maxDistance))
    {
        return float4(1.0, normZ, 0.0, 1.0);
    }

    float3 P = reconstructViewPos(input.uv, viewZ);
    float3 N = reconstructViewNormal(input.uv, P);

    float3 up = (abs(N.z) < 0.999) ? float3(0.0, 0.0, 1.0) : float3(1.0, 0.0, 0.0);
    float3 T  = normalize(cross(up, N));
    float3 B  = cross(N, T);

    float2 noise       = spatialNoise(input.pos.xy);
    float  angleOffset = noise.x * (2.0 * PI);
    int    sampleCount = clamp(pc.sliceOrSampleCount, 4, 64);

    float occ = 0.0;
    for (int i = 0; i < sampleCount; ++i)
    {
        float u      = (float(i) + 0.5) / float(sampleCount);
        float scale  = lerp(0.10, 1.0, u * u);
        float theta  = float(i) * 2.39996323 + angleOffset;
        float cosPhi = frac(u * 7.54877666 + noise.y) * 0.85 + 0.15;
        float sinPhi = sqrt(max(0.0, 1.0 - cosPhi * cosPhi));

        float3 dir       = T * (cos(theta) * sinPhi) + B * (sin(theta) * sinPhi) + N * cosPhi;
        float3 samplePos = P + dir * (scale * pc.radius);

        if (samplePos.z <= pc.zNear) continue;

        float2 sampleUV = (samplePos.xy / (samplePos.z * pc.tanHalfFov)) * 0.5 + 0.5;
        if (any(sampleUV < 0.0) || any(sampleUV > 1.0)) continue;

        float d = uSrcTex.SampleLevel(sampleUV, 0.0).r;
        if (isSkyOrViewmodel(d)) continue;

        float occluderZ  = linearizeDepth(d);
        float rangeCheck = smoothstep(0.0, 1.0, pc.radius / max(abs(P.z - occluderZ), 1e-3));
        occ += ((occluderZ < (samplePos.z - pc.bias)) ? 1.0 : 0.0) * rangeCheck;
    }

    float visibility = 1.0 - (occ / float(sampleCount));
    return float4(applyFinalAO(visibility, viewZ), normZ, 0.0, 1.0);
}
