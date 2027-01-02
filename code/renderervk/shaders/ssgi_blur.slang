// ssgi_blur.slang — Depth-Aware Separable / A-Trous Cross-Bilateral GI Denoiser
import post_common;

[vk::binding(0, 0)] Sampler2D uGiTex;

struct SsgiBlurPC
{
    float2 invSrcSize;
    float2 direction;
    float  depthSharpness;
    int    blurRadius;
    float  stepScale;
    float  pad;
};

[vk::push_constant]
ConstantBuffer<SsgiBlurPC> pc;

[shader("vertex")]
FullscreenVSOut vsMain(uint vid : SV_VertexID)
{
    return makeFullscreenTriangle(vid);
}

[shader("fragment")]
float4 fsSsgiBlur(FullscreenVSOut input) : SV_Target0
{
    float4 center = uGiTex.SampleLevel(input.uv, 0.0);
    float3 giSum  = center.rgb;
    float  wSum   = 1.0;

    int   rad    = clamp(pc.blurRadius, 1, 6);
    float sigma  = float(rad) * 0.55;
    float inv2S2 = 0.5 / max(sigma * sigma, 1e-4);

    for (int i = -rad; i <= rad; ++i)
    {
        if (i == 0) continue;

        float2 tapUV = input.uv + pc.direction * pc.invSrcSize * (float(i) * pc.stepScale);
        float4 tap   = uGiTex.SampleLevel(tapUV, 0.0);

        float relZ = abs(tap.a - center.a) / max(center.a, 1e-4);
        float wZ   = exp(-pow(relZ * pc.depthSharpness, 2.0));
        float wS   = exp(-float(i * i) * inv2S2);
        float w    = wZ * wS;

        giSum += tap.rgb * w;
        wSum  += w;
    }

    return float4(giSum / max(wSum, 1e-5), center.a);
}
