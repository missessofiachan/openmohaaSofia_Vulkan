// godrays.slang — Quarter-Res Depth-Masked Volumetric Light Shafts
import post_common;

[vk::binding(0, 0)] Sampler2D uTex0; // Pass 1: uSceneHDR, Pass 2: uGodrayMask
[vk::binding(0, 1)] Sampler2D uSceneDepth;

struct GodrayPC
{
    float2 sunUV;
    float2 invQuarterSize;

    float  density;
    float  decay;
    float  weight;
    float  threshold;

    float  maxLuminance;
    float  radialFalloff;
    int    sampleCount;
    uint   flags; // bit0:inputIsGamma, bit1:revZ, bit2:skyOnlyMask, bit3:ignJitter, bit4:linearZ
};

[vk::push_constant]
ConstantBuffer<GodrayPC> pc;

[shader("vertex")]
FullscreenVSOut vsMain(uint vid : SV_VertexID)
{
    return makeFullscreenTriangle(vid);
}

[shader("fragment")]
float4 fsGodrayOcclusion(FullscreenVSOut input) : SV_Target0
{
    float rawDepth = uSceneDepth.SampleLevel(input.uv, 0.0).r;
    float d;
    if ((pc.flags & 16u) != 0u)
    {
        d = (rawDepth >= 2000.0) ? 1.0 : 0.5;
    }
    else
    {
        bool revZ = (pc.flags & 2u) != 0u;
        d = revZ ? (1.0 - rawDepth) : rawDepth;
    }

    if (d < 0.305)
    {
        return float4(0.0, 0.0, 0.0, 1.0);
    }

    float3 col = uTex0.SampleLevel(input.uv, 0.0).rgb;
    if ((pc.flags & 1u) != 0u)
    {
        col = toLinear(col);
    }
    float peak = max(col.r, max(col.g, col.b));
    if (peak > pc.maxLuminance && peak > 1e-5)
    {
        col *= pc.maxLuminance / peak;
    }

    float luma = luminance(col);
    float mask = 0.0;
    if (d >= 0.9999)
    {
        mask = smoothstep(pc.threshold * 0.25, max(pc.threshold, 0.05), luma);
    }
    else if ((pc.flags & 4u) == 0u)
    {
        mask = smoothstep(pc.threshold, pc.threshold * 2.0 + 0.25, luma) * 0.65;
    }

    float distToSun = length(input.uv - pc.sunUV);
    float radial    = 1.0 - smoothstep(0.0, max(pc.radialFalloff, 0.05), distToSun);
    return float4(col * (mask * radial), 1.0);
}

[shader("fragment")]
float4 fsGodrayRadialBlur(FullscreenVSOut input) : SV_Target0
{
    int   steps   = clamp(pc.sampleCount, 8, 64);
    float2 delta  = input.uv - pc.sunUV;
    float  dLen   = length(delta);
    if (dLen > 1.25)
    {
        delta *= (1.25 / dLen);
    }

    float2 stepUV   = delta * (pc.density / float(steps));
    float2 sampleUV = input.uv;
    if ((pc.flags & 8u) != 0u)
    {
        float ign = frac(52.9829189 * frac(dot(input.pos.xy, float2(0.06711056, 0.00583715))));
        sampleUV -= stepUV * ign;
    }

    float3 accum      = float3(0.0, 0.0, 0.0);
    float  illumDecay = 1.0;
    for (int i = 0; i < steps; ++i)
    {
        sampleUV -= stepUV;
        if (any(sampleUV < 0.0) || any(sampleUV > 1.0))
        {
            break;
        }
        float3 s = uTex0.SampleLevel(sampleUV, 0.0).rgb;
        accum += s * illumDecay;
        illumDecay *= pc.decay;
    }

    return float4(accum * pc.weight, 1.0);
}
