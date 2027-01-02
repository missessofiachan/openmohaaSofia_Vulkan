// scene_mips.slang — 4-Mip Prefiltered Scene Radiance Pyramid for SSGI
import post_common;

[vk::binding(0, 0)] Sampler2D uSrcTex;

struct SceneMipPC
{
    float2 invSrcSize;
    float  maxBounceLum;
    uint   flags; // bit 0: inputIsGammaSpace (mip 0 only)
};

[vk::push_constant]
ConstantBuffer<SceneMipPC> pc;

[shader("vertex")]
FullscreenVSOut vsMain(uint vid : SV_VertexID)
{
    return makeFullscreenTriangle(vid);
}

[shader("fragment")]
float4 fsSceneMip0(FullscreenVSOut input) : SV_Target0
{
    float2 h = pc.invSrcSize * 0.5;
    float3 c0 = uSrcTex.SampleLevel(input.uv + float2(-h.x, -h.y), 0.0).rgb;
    float3 c1 = uSrcTex.SampleLevel(input.uv + float2( h.x, -h.y), 0.0).rgb;
    float3 c2 = uSrcTex.SampleLevel(input.uv + float2(-h.x,  h.y), 0.0).rgb;
    float3 c3 = uSrcTex.SampleLevel(input.uv + float2( h.x,  h.y), 0.0).rgb;

    if ((pc.flags & 1u) != 0u)
    {
        c0 = toLinear(c0);
        c1 = toLinear(c1);
        c2 = toLinear(c2);
        c3 = toLinear(c3);
    }

    float3 avg = (c0 + c1 + c2 + c3) * 0.25;
    float peak = max(avg.r, max(avg.g, avg.b));
    if (peak > pc.maxBounceLum && peak > 1e-5)
    {
        avg *= pc.maxBounceLum / peak;
    }
    return float4(max(avg, 0.0), 1.0);
}

[shader("fragment")]
float4 fsSceneMipDown(FullscreenVSOut input) : SV_Target0
{
    float2 h = pc.invSrcSize * 0.5;
    float3 c0 = uSrcTex.SampleLevel(input.uv + float2(-h.x, -h.y), 0.0).rgb;
    float3 c1 = uSrcTex.SampleLevel(input.uv + float2( h.x, -h.y), 0.0).rgb;
    float3 c2 = uSrcTex.SampleLevel(input.uv + float2(-h.x,  h.y), 0.0).rgb;
    float3 c3 = uSrcTex.SampleLevel(input.uv + float2( h.x,  h.y), 0.0).rgb;
    return float4((c0 + c1 + c2 + c3) * 0.25, 1.0);
}
