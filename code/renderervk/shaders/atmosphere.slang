// atmosphere.slang — Shared AtmosphereUBO & Analytical Exponential Height Fog
module atmosphere;
import post_common;

public struct AtmosphereUBO
{
    public float4 camOriginAndZNear;       // xyz = world eye pos, w = zNear
    public float4 camForwardAndZFar;       // xyz = unit forward, w = zFar
    public float4 camRightAndTanX;         // xyz = unit right, w = tanHalfFovX
    public float4 camUpAndTanY;            // xyz = unit up, w = tanHalfFovY

    public float4 sunDirAndAlign;          // xyz = unit dir toward sun, w = dot(camForward, sunDir)
    public float4 sunScreenUVAndFade;      // xy = sun UV, z = facingFade, w = viewmodelCutoff

    public float4 fogColorAndDensity;      // rgb = linear fog color, w = baseDistanceDensity
    public float4 sunScatterColorAndPower; // rgb = linear Mie scatter color, w = power
    public float4 heightParams;            // x = baseHeight, y = heightFalloff, z = heightDensity, w = startDist
    public float4 fogLimits;               // x = maxOpacity, y = skyHazeStrength, z = skyHazeHeight, w = sunScatterStrength
    public float4 mistNoiseParams;         // x = noiseStrength, y = noiseScale, z = timeSec, w = windSpeed

    public float4 godrayTintAndIntensity;  // rgb = linear shaft tint, w = intensity
    public uint   atmoFlags;               // bit0:fog, bit1:godrays, bit2:revZ, bit3:fogDbg, bit4:grDbg, bit5:linearZ
    public float  pad0;
    public float  pad1;
    public float  pad2;
};

float atmoHash21(float2 p)
{
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return frac(p.x * p.y);
}

float atmoValueNoise(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = atmoHash21(i);
    float b = atmoHash21(i + float2(1.0, 0.0));
    float c = atmoHash21(i + float2(0.0, 1.0));
    float d = atmoHash21(i + float2(1.0, 1.0));
    return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
}

public float3 applyAerialHeightFog(
    float3 color, float2 uv, float rawDepth, AtmosphereUBO atmo, out float outFogFactor)
{
    outFogFactor = 0.0;
    float zNear = atmo.camOriginAndZNear.w;
    float zFar  = atmo.camForwardAndZFar.w;
    bool  linZ  = (atmo.atmoFlags & 32u) != 0u;
    bool  revZ  = (atmo.atmoFlags & 4u) != 0u;

    float d;
    float viewZ;
    if (linZ)
    {
        viewZ = max(rawDepth, zNear);
        d = (zFar - (zNear * zFar) / viewZ) / max(zFar - zNear, 1e-4);
    }
    else
    {
        d = revZ ? (1.0 - rawDepth) : rawDepth;
        viewZ = (zNear * zFar) / max(zFar - d * (zFar - zNear), 1e-4);
    }

    float viewmodelCutoff = atmo.sunScreenUVAndFade.w;
    if (d < viewmodelCutoff)
    {
        return color;
    }

    float2 ndc = uv * 2.0 - 1.0;
    float3 rayDir = normalize(
        atmo.camForwardAndZFar.xyz +
        atmo.camRightAndTanX.xyz * (ndc.x * atmo.camRightAndTanX.w) -
        atmo.camUpAndTanY.xyz    * (ndc.y * atmo.camUpAndTanY.w));

    float sunAmt = pow(saturate(dot(rayDir, atmo.sunDirAndAlign.xyz)), max(atmo.sunScatterColorAndPower.w, 1.0));
    float3 inScatter = atmo.fogColorAndDensity.rgb + atmo.sunScatterColorAndPower.rgb * (sunAmt * atmo.fogLimits.w);

    if (d >= 0.9999)
    {
        if (rayDir.z >= -0.05)
        {
            float horizon = exp(-max(rayDir.z, 0.0) / max(atmo.fogLimits.z, 0.01));
            outFogFactor = horizon * atmo.fogLimits.y * atmo.fogLimits.x;
        }
        return lerp(color, inScatter, outFogFactor);
    }

    float dist   = viewZ / max(dot(rayDir, atmo.camForwardAndZFar.xyz), 1e-4);
    float segLen = max(0.0, dist - atmo.heightParams.w);
    if (segLen <= 0.0)
    {
        return color;
    }

    float startZ = atmo.camOriginAndZNear.z + rayDir.z * min(dist, atmo.heightParams.w);
    float k      = atmo.heightParams.y;
    float x      = k * rayDir.z * segLen;
    float rayFactor = (abs(x) > 1e-4) ? ((1.0 - exp(-x)) / x) : (1.0 - 0.5 * x);
    float baseExp   = clamp(-k * (startZ - atmo.heightParams.x), -20.0, 20.0);
    float heightOpticalDepth = atmo.heightParams.z * exp(baseExp) * segLen * rayFactor;

    if (atmo.mistNoiseParams.x > 0.001)
    {
        float3 worldPos = atmo.camOriginAndZNear.xyz + rayDir * dist;
        float2 muv = worldPos.xy * atmo.mistNoiseParams.y +
                     float2(1.0, 0.6) * (atmo.mistNoiseParams.z * atmo.mistNoiseParams.w);
        float n = 0.65 * atmoValueNoise(muv) + 0.35 * atmoValueNoise(muv * 2.13 + 7.3);
        heightOpticalDepth *= lerp(1.0, 0.6 + 0.8 * n, saturate(atmo.mistNoiseParams.x));
    }

    float distOpticalDepth = atmo.fogColorAndDensity.w * segLen;
    outFogFactor = min(1.0 - exp(-(heightOpticalDepth + distOpticalDepth)), atmo.fogLimits.x);
    return lerp(color, inScatter, outFogFactor);
}
