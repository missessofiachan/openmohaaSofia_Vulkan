// tonemap.slang — Fullscreen HDR Composite + Bloom Mix + Blendable Multi-Mode Tonemapper
import post_common;

[vk::binding(0, 0)] Sampler2D uSceneHDR;
[vk::binding(1, 0)] Sampler2D uBloomTex;

enum TonemapMode : uint
{
    VanillaClamp = 0,
    Reinhard     = 1,
    ACESFitted   = 2,
    AgX          = 3,
    PBRNeutral   = 4,
};

struct TonemapPC
{
    uint  mode;
    float exposure;
    float whitePoint;
    float gamma;

    float contrast;
    float saturation;
    float bloomStrength;
    float lift;

    float3 tint;
    uint   flags;

    float  tonemapStrength;
    float  bloomDesat;
    float  pad0;
    float  pad1;
};

[vk::push_constant]
ConstantBuffer<TonemapPC> pc;

interface ITonemapper
{
    float3 map(float3 hdr, float whitePoint);
};

struct VanillaTonemap : ITonemapper
{
    float3 map(float3 hdr, float whitePoint) { return saturate(hdr); }
};

struct ReinhardExtTonemap : ITonemapper
{
    float3 map(float3 hdr, float whitePoint)
    {
        float luma = dot(hdr, float3(0.2126, 0.7152, 0.0722));
        float w2   = max(whitePoint * whitePoint, 1e-4);
        float num  = luma * (1.0 + luma / w2);
        float lOut = num / (1.0 + luma);
        return hdr * (lOut / max(luma, 1e-5));
    }
};

struct ACESFittedTonemap : ITonemapper
{
    float3 map(float3 hdr, float whitePoint)
    {
        static const float3x3 ACESInput = float3x3(
            0.59719, 0.35458, 0.04823,
            0.07600, 0.90834, 0.01566,
            0.02840, 0.13383, 0.83777
        );
        static const float3x3 ACESOutput = float3x3(
             1.60475, -0.53108, -0.07367,
            -0.10208,  1.10813, -0.00605,
            -0.00327, -0.07276,  1.07602
        );
        float3 v = mul(ACESInput, hdr);
        float3 a = v * (v + 0.0245786) - 0.000090537;
        float3 b = v * (0.983729 * v + 0.4329510) + 0.238081;
        return saturate(mul(ACESOutput, a / b));
    }
};

struct AgXTonemap : ITonemapper
{
    float3 map(float3 hdr, float whitePoint)
    {
        static const float3x3 AgXMat = float3x3(
            0.84247906, 0.07843360, 0.07922375,
            0.04232824, 0.87846864, 0.07916613,
            0.04237565, 0.07843360, 0.87914297
        );
        static const float3x3 AgXInv = float3x3(
             1.19687900, -0.09802088, -0.09902974,
            -0.05289685,  1.15190313, -0.09896118,
            -0.05297163, -0.09804345,  1.15107367
        );
        const float minEv = -12.47393;
        const float maxEv =   4.026069;

        float3 val = mul(AgXMat, max(hdr, 1e-10));
        val = clamp(log2(val), minEv, maxEv);
        val = (val - minEv) / (maxEv - minEv);

        float3 x2 = val * val;
        float3 x4 = x2 * x2;
        val = + 15.5     * x4 * x2
              - 40.14    * x4 * val
              + 31.96    * x4
              -  6.868   * x2 * val
              +  0.4298  * x2
              +  0.1191  * val
              -  0.00232;

        return saturate(mul(AgXInv, val));
    }
};

struct PBRNeutralTonemap : ITonemapper
{
    float3 map(float3 hdr, float whitePoint)
    {
        const float startCompression = 0.8 - 0.04;
        const float desaturation     = 0.15;

        float x = min(hdr.r, min(hdr.g, hdr.b));
        float offset = x < 0.08 ? x - 6.25 * x * x : 0.04;
        float3 c = hdr - offset;

        float peak = max(c.r, max(c.g, c.b));
        if (peak < startCompression) return c;

        const float d = 1.0 - startCompression;
        float newPeak = 1.0 - d * d / (peak + d - startCompression);
        c *= newPeak / peak;

        float g = 1.0 - 1.0 / (desaturation * (peak - newPeak) + 1.0);
        return lerp(c, float3(newPeak), g);
    }
};

float3 applyCurve<T : ITonemapper>(T tm, float3 hdr, float whitePoint)
{
    return tm.map(hdr, whitePoint);
}

[shader("vertex")]
FullscreenVSOut vsMain(uint vid : SV_VertexID)
{
    return makeFullscreenTriangle(vid);
}

[shader("fragment")]
float4 fsMain(FullscreenVSOut input) : SV_Target0
{
    float3 color = uSceneHDR.SampleLevel(input.uv, 0.0).rgb;

    bool inputIsGamma = (pc.flags & 1u) != 0u;
    if (inputIsGamma)
    {
        color = toLinear(color);
    }

    if (pc.bloomStrength > 0.0)
    {
        float3 bloom = uBloomTex.SampleLevel(input.uv, 0.0).rgb;
        if (pc.bloomDesat > 0.0)
        {
            float bLuma = luminance(bloom);
            bloom = lerp(bloom, float3(bLuma), saturate(pc.bloomDesat));
        }
        color += bloom * pc.bloomStrength;
    }

    color *= exp2(pc.exposure);
    color += pc.lift;
    color  = max(color, 0.0);
    color  = 0.18 * pow(max(color / 0.18, 1e-5), pc.contrast);

    float luma = luminance(color);
    color = lerp(float3(luma), color, pc.saturation) * pc.tint;

    float tmStrength = saturate(pc.tonemapStrength);
    if (pc.mode != TonemapMode::VanillaClamp && tmStrength > 0.0)
    {
        float3 mapped;
        switch (pc.mode)
        {
            case TonemapMode::Reinhard:
                mapped = applyCurve(ReinhardExtTonemap(), color, pc.whitePoint);
                break;
            case TonemapMode::ACESFitted:
                mapped = applyCurve(ACESFittedTonemap(), color, pc.whitePoint);
                break;
            case TonemapMode::AgX:
                mapped = applyCurve(AgXTonemap(), color, pc.whitePoint);
                break;
            case TonemapMode::PBRNeutral:
                mapped = applyCurve(PBRNeutralTonemap(), color, pc.whitePoint);
                break;
            default:
                mapped = saturate(color);
                break;
        }
        color = lerp(saturate(color), mapped, tmStrength);
    }
    else
    {
        color = saturate(color);
    }

    float outGamma = inputIsGamma ? (2.2 * pc.gamma) : pc.gamma;
    color = toGamma(saturate(color), outGamma);

    float3 outRGB = saturate(color);
    if ((pc.flags & 2u) != 0u)
    {
        outRGB = saturate(outRGB + ignDither(input.pos.xy));
    }

    return float4(outRGB, perceptualLuma(outRGB));
}
