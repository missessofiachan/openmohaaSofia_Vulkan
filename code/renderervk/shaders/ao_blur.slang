// ao_blur.slang — Separable Depth-Aware Cross-Bilateral Denoiser for AO
import post_common;

[vk::binding(0, 0)] Sampler2D uSrcTex;

struct AoBlurPC
{
    float2 invSrcSize;     // 0..7   1/aoWidth, 1/aoHeight
    float2 direction;      // 8..15  (1, 0) for H, (0, 1) for V
    float  depthSharpness; // 16..19 Relative depth edge sensitivity (default 30.0)
    int    blurRadius;     // 20..23 Half-kernel taps (default 3 -> 7-tap)
    float  pad0;           // 24..27
    float  pad1;           // 28..31
};

[vk::push_constant]
ConstantBuffer<AoBlurPC> pc;

[shader("vertex")]
FullscreenVSOut vsMain(uint vid : SV_VertexID)
{
    return makeFullscreenTriangle(vid);
}

[shader("fragment")]
float4 fsBilateralBlur(FullscreenVSOut input) : SV_Target0
{
    float2 center = uSrcTex.SampleLevel(input.uv, 0.0).rg;
    float  aoSum  = center.r;
    float  wSum   = 1.0;

    int   rad    = clamp(pc.blurRadius, 1, 6);
    float sigma  = float(rad) * 0.55;
    float inv2S2 = 0.5 / max(sigma * sigma, 1e-4);

    for (int i = -rad; i <= rad; ++i)
    {
        if (i == 0) continue;

        float2 tapUV = input.uv + pc.direction * pc.invSrcSize * float(i);
        float2 tap   = uSrcTex.SampleLevel(tapUV, 0.0).rg;

        float relZ = abs(tap.g - center.g) / max(center.g, 1e-4);
        float wZ   = exp(-relZ * pc.depthSharpness);
        float wS   = exp(-float(i * i) * inv2S2);
        float w    = wZ * wS;

        aoSum += tap.r * w;
        wSum  += w;
    }

    return float4(aoSum / max(wSum, 1e-5), center.g, 0.0, 1.0);
}
