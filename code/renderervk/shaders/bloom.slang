// bloom.slang — Jimenez Dual-Filter HDR Bloom (13-tap Karis Downsample + 9-tap Tent Upsample)
import post_common;

[vk::binding(0, 0)] Sampler2D uSrcTex;

struct BloomPC
{
    float2 invSrcSize;
    float  threshold;
    float  softKnee;
    float  filterRadius;
    float  maxLuminance;
    uint   flags;
    float  mipWeight;
};

[vk::push_constant]
ConstantBuffer<BloomPC> pc;

float3 prefilterColor(float3 c)
{
    if ((pc.flags & 1u) != 0u)
    {
        c = toLinear(c);
    }

    float peak = max(c.r, max(c.g, c.b));
    if (peak > pc.maxLuminance && peak > 1e-5)
    {
        c *= pc.maxLuminance / peak;
        peak = pc.maxLuminance;
    }

    float knee = pc.threshold * pc.softKnee + 1e-5;
    float soft = clamp(peak - pc.threshold + knee, 0.0, 2.0 * knee);
    soft = (soft * soft) / (4.0 * knee);

    float contrib = max(soft, peak - pc.threshold) / max(peak, 1e-5);
    return c * max(contrib, 0.0);
}

float3 downsample13Tap(float2 uv, float2 texel, bool useKaris)
{
    float3 a = uSrcTex.SampleLevel(uv + texel * float2(-2.0, -2.0), 0.0).rgb;
    float3 b = uSrcTex.SampleLevel(uv + texel * float2( 0.0, -2.0), 0.0).rgb;
    float3 c = uSrcTex.SampleLevel(uv + texel * float2( 2.0, -2.0), 0.0).rgb;

    float3 d = uSrcTex.SampleLevel(uv + texel * float2(-1.0, -1.0), 0.0).rgb;
    float3 e = uSrcTex.SampleLevel(uv + texel * float2( 1.0, -1.0), 0.0).rgb;

    float3 f = uSrcTex.SampleLevel(uv + texel * float2(-2.0,  0.0), 0.0).rgb;
    float3 g = uSrcTex.SampleLevel(uv,                               0.0).rgb;
    float3 h = uSrcTex.SampleLevel(uv + texel * float2( 2.0,  0.0), 0.0).rgb;

    float3 i = uSrcTex.SampleLevel(uv + texel * float2(-1.0,  1.0), 0.0).rgb;
    float3 j = uSrcTex.SampleLevel(uv + texel * float2( 1.0,  1.0), 0.0).rgb;

    float3 k = uSrcTex.SampleLevel(uv + texel * float2(-2.0,  2.0), 0.0).rgb;
    float3 l = uSrcTex.SampleLevel(uv + texel * float2( 0.0,  2.0), 0.0).rgb;
    float3 m = uSrcTex.SampleLevel(uv + texel * float2( 2.0,  2.0), 0.0).rgb;

    if (useKaris)
    {
        a = prefilterColor(a); b = prefilterColor(b); c = prefilterColor(c);
        d = prefilterColor(d); e = prefilterColor(e);
        f = prefilterColor(f); g = prefilterColor(g); h = prefilterColor(h);
        i = prefilterColor(i); j = prefilterColor(j);
        k = prefilterColor(k); l = prefilterColor(l); m = prefilterColor(m);
    }

    float3 g0 = (d + e + i + j) * 0.25;
    float3 g1 = (a + b + f + g) * 0.25;
    float3 g2 = (b + c + g + h) * 0.25;
    float3 g3 = (f + g + k + l) * 0.25;
    float3 g4 = (g + h + l + m) * 0.25;

    if (!useKaris)
    {
        return g0 * 0.5 + (g1 + g2 + g3 + g4) * 0.125;
    }

    float w0 = 0.5   / (1.0 + luminance(g0));
    float w1 = 0.125 / (1.0 + luminance(g1));
    float w2 = 0.125 / (1.0 + luminance(g2));
    float w3 = 0.125 / (1.0 + luminance(g3));
    float w4 = 0.125 / (1.0 + luminance(g4));
    float wSum = max(w0 + w1 + w2 + w3 + w4, 1e-5);

    return (g0 * w0 + g1 * w1 + g2 * w2 + g3 * w3 + g4 * w4) / wSum;
}

[shader("vertex")]
FullscreenVSOut vsMain(uint vid : SV_VertexID)
{
    return makeFullscreenTriangle(vid);
}

[shader("fragment")]
float4 fsPrefilter(FullscreenVSOut input) : SV_Target0
{
    return float4(downsample13Tap(input.uv, pc.invSrcSize, true), 1.0);
}

[shader("fragment")]
float4 fsDownsample(FullscreenVSOut input) : SV_Target0
{
    return float4(downsample13Tap(input.uv, pc.invSrcSize, false), 1.0);
}

[shader("fragment")]
float4 fsUpsample(FullscreenVSOut input) : SV_Target0
{
    float2 r = pc.invSrcSize * pc.filterRadius;

    float3 a = uSrcTex.SampleLevel(input.uv + float2(-r.x, -r.y), 0.0).rgb;
    float3 b = uSrcTex.SampleLevel(input.uv + float2( 0.0, -r.y), 0.0).rgb;
    float3 c = uSrcTex.SampleLevel(input.uv + float2( r.x, -r.y), 0.0).rgb;

    float3 d = uSrcTex.SampleLevel(input.uv + float2(-r.x,  0.0), 0.0).rgb;
    float3 e = uSrcTex.SampleLevel(input.uv,                      0.0).rgb;
    float3 f = uSrcTex.SampleLevel(input.uv + float2( r.x,  0.0), 0.0).rgb;

    float3 g = uSrcTex.SampleLevel(input.uv + float2(-r.x,  r.y), 0.0).rgb;
    float3 h = uSrcTex.SampleLevel(input.uv + float2( 0.0,  r.y), 0.0).rgb;
    float3 i = uSrcTex.SampleLevel(input.uv + float2( r.x,  r.y), 0.0).rgb;

    float3 tent = (e * 4.0 + (b + d + f + h) * 2.0 + (a + c + g + i)) * (1.0 / 16.0);
    return float4(tent * pc.mipWeight, 1.0);
}
