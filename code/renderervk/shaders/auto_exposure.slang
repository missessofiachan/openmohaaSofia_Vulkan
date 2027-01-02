// auto_exposure.slang — 2-Pass Log-Luminance Histogram Eye Adaptation
import post_common;

[vk::binding(0, 0)] Sampler2D uSceneHDR;

struct AutoExposureState
{
    uint  histogram[256];
    float adaptedLuminance;
    float exposureMultiplier;
    float avgLuminance;
    uint  initialized;
};

[vk::binding(0, 1)] RWStructuredBuffer<AutoExposureState> aeHistBuf;
[vk::binding(0, 0)] RWStructuredBuffer<AutoExposureState> aeAdaptBuf;

struct AutoExposurePC
{
    uint  srcWidth;
    uint  srcHeight;
    float minLogLum;
    float invLogLumRange;

    float deltaTime;
    float speedUp;
    float speedDown;
    float lowPercent;

    float highPercent;
    float keyValue;
    float minExposure;
    float maxExposure;

    uint  flags; // bit 0: inputIsGammaSpace, bit 1: snapReset
    uint  pad0;
    float pad1;
    float pad2;
};

[vk::push_constant]
ConstantBuffer<AutoExposurePC> pc;

groupshared uint localHist[256];

[shader("compute")]
[numthreads(16, 16, 1)]
void csHistogram(uint3 dtid : SV_DispatchThreadID, uint gidx : SV_GroupIndex)
{
    localHist[gidx] = 0u;
    GroupMemoryBarrierWithGroupSync();

    uint2 px = dtid.xy * 2u;
    if (px.x < pc.srcWidth && px.y < pc.srcHeight)
    {
        float2 uv = (float2(px) + 1.0) / float2(pc.srcWidth, pc.srcHeight);
        float3 col = uSceneHDR.SampleLevel(uv, 0.0).rgb;
        if ((pc.flags & 1u) != 0u)
        {
            col = toLinear(col);
        }
        float luma = luminance(col);
        uint bin = 0u;
        if (luma >= 1e-4)
        {
            float logLum = clamp((log2(luma) - pc.minLogLum) * pc.invLogLumRange, 0.0, 1.0);
            bin = clamp(uint(floor(logLum * 254.0 + 1.0)), 1u, 255u);
        }
        InterlockedAdd(localHist[bin], 1u);
    }

    GroupMemoryBarrierWithGroupSync();
    if (localHist[gidx] > 0u)
    {
        InterlockedAdd(aeHistBuf[0].histogram[gidx], localHist[gidx]);
    }
}

groupshared uint sHist[256];

[shader("compute")]
[numthreads(256, 1, 1)]
void csAdapt(uint gidx : SV_GroupIndex)
{
    sHist[gidx] = aeAdaptBuf[0].histogram[gidx];
    aeAdaptBuf[0].histogram[gidx] = 0u;
    GroupMemoryBarrierWithGroupSync();

    if (gidx == 0u)
    {
        uint totalNonBlack = 0u;
        for (uint i = 1u; i < 256u; ++i)
        {
            totalNonBlack += sHist[i];
        }

        float targetLum = 0.18;
        if (totalNonBlack > 0u)
        {
            float lowCount  = float(totalNonBlack) * saturate(pc.lowPercent);
            float highCount = float(totalNonBlack) * saturate(max(pc.highPercent, pc.lowPercent + 0.01));
            float cum       = 0.0;
            float wSum      = 0.0;
            float binSum    = 0.0;

            for (uint i = 1u; i < 256u; ++i)
            {
                float c0 = cum;
                float c1 = cum + float(sHist[i]);
                cum = c1;

                float lo = max(c0, lowCount);
                float hi = min(c1, highCount);
                if (hi > lo)
                {
                    float w = hi - lo;
                    binSum += w * float(i);
                    wSum   += w;
                }
            }

            if (wSum > 0.0)
            {
                float avgBin = binSum / wSum;
                float logLum = pc.minLogLum + ((avgBin - 1.0) / 254.0) / max(pc.invLogLumRange, 1e-5);
                targetLum = exp2(logLum);
            }
        }

        float targetExp = clamp(pc.keyValue / max(targetLum, 1e-4), pc.minExposure, pc.maxExposure);
        if (aeAdaptBuf[0].initialized == 0u || (pc.flags & 2u) != 0u)
        {
            aeAdaptBuf[0].adaptedLuminance   = targetLum;
            aeAdaptBuf[0].exposureMultiplier = targetExp;
        }
        else
        {
            float rate  = (targetLum > aeAdaptBuf[0].adaptedLuminance) ? pc.speedUp : pc.speedDown;
            float alpha = 1.0 - exp(-clamp(pc.deltaTime, 0.001, 0.1) * max(rate, 0.01));
            float adapted = lerp(aeAdaptBuf[0].adaptedLuminance, targetLum, alpha);
            aeAdaptBuf[0].adaptedLuminance   = adapted;
            aeAdaptBuf[0].exposureMultiplier = clamp(pc.keyValue / max(adapted, 1e-4), pc.minExposure, pc.maxExposure);
        }
        aeAdaptBuf[0].avgLuminance = targetLum;
        aeAdaptBuf[0].initialized  = 1u;
    }
}
