// ao_composite.slang — Pre-Translucent SSAO/GTAO/SSGI Composite onto Opaque SceneHDR
import post_common;

[vk::binding(0, 0)] Sampler2D uSceneOpaque;
[vk::binding(0, 1)] Sampler2D uAoTex;
[vk::binding(0, 2)] Sampler2D uGiTex;
[vk::binding(0, 3)] Sampler2D uSceneDepth;

struct AoCompositePC
{
    float aoStrength;
    float aoLightProtect;
    float ssgiStrength;
    float ssgiLightProtect;

    float ssgiAlbedoMod;
    float viewmodelCutoff;
    uint  flags; // bit0: inputIsGamma, bit1: aoMultiBounce, bit2: aoDebugView, bit3: ssgiDebugView, bit4: reversedZ, bit5: inputIsLinearZ
    float zNear;
};

[vk::push_constant]
ConstantBuffer<AoCompositePC> pc;

float3 gtaoMultiBounce(float ao, float3 albedo)
{
    float3 a =  2.0404 * albedo - 0.3324;
    float3 b = -4.7951 * albedo + 0.6417;
    float3 c =  2.7552 * albedo + 0.6903;
    return max(float3(ao), ((ao * a + b) * ao + c) * ao);
}

[shader("vertex")]
FullscreenVSOut vsMain(uint vid : SV_VertexID)
{
    return makeFullscreenTriangle(vid);
}

[shader("fragment")]
float4 fsMain(FullscreenVSOut input) : SV_Target0
{
    float4 raw = uSceneOpaque.SampleLevel(input.uv, 0.0);
    float rawDepth = uSceneDepth.SampleLevel(input.uv, 0.0).r;

    bool inputIsGamma  = (pc.flags & 1u) != 0u;
    bool aoMultiBounce = (pc.flags & 2u) != 0u;
    bool aoDebugView   = (pc.flags & 4u) != 0u;
    bool ssgiDebugView = (pc.flags & 8u) != 0u;
    bool reversedZ     = (pc.flags & 16u) != 0u;
    bool inputIsLinear = (pc.flags & 32u) != 0u;

    if (!aoDebugView && !ssgiDebugView)
    {
        bool isSky = reversedZ ? (rawDepth <= 0.0001) : (rawDepth >= 0.9999);
        if (isSky)
        {
            return raw;
        }
        if (!inputIsLinear && pc.viewmodelCutoff > 0.0)
        {
            // RF_DEPTHHACK viewmodels use [0.7, 1.0] in Reversed-Z
            bool isViewmodel = reversedZ ? (rawDepth >= 0.7) : (rawDepth < pc.viewmodelCutoff);
            if (isViewmodel)
            {
                return raw;
            }
        }
    }

    float3 col = inputIsGamma ? toLinear(raw.rgb) : max(raw.rgb, 0.0);
    float3 sceneLinear = col;

    if (aoDebugView)
    {
        float aoDbg = uAoTex.SampleLevel(input.uv, 0.0).r;
        float aoVal = lerp(1.0, aoDbg, clamp(pc.aoStrength, 0.0, 2.0));
        float3 dbg = inputIsGamma ? toGamma(saturate(float3(aoVal)), 2.2) : saturate(float3(aoVal));
        return float4(dbg, raw.a);
    }

    if (pc.aoStrength > 0.001)
    {
        float rawAo = uAoTex.SampleLevel(input.uv, 0.0).r;
        float ao = lerp(1.0, rawAo, clamp(pc.aoStrength, 0.0, 2.0));
        float sceneLuma = luminance(col);
        float lightProtect = clamp(sceneLuma * pc.aoLightProtect, 0.0, 0.85);
        ao = lerp(ao, 1.0, lightProtect);
        if (aoMultiBounce)
        {
            col *= gtaoMultiBounce(ao, saturate(col));
        }
        else
        {
            col *= ao;
        }
    }

    if (ssgiDebugView)
    {
        float3 giDbg = uGiTex.SampleLevel(input.uv, 0.0).rgb * max(pc.ssgiStrength, 0.0);
        float3 dbg = inputIsGamma ? toGamma(saturate(giDbg), 2.2) : saturate(giDbg);
        return float4(dbg, raw.a);
    }

    if (pc.ssgiStrength > 0.001)
    {
        float3 gi = uGiTex.SampleLevel(input.uv, 0.0).rgb;
        float sLuma = luminance(sceneLinear);
        float3 albedoProxy = saturate(sceneLinear / max(sLuma, 0.12));
        float3 receiverTint = lerp(float3(1.0), albedoProxy * 0.75 + 0.25, clamp(pc.ssgiAlbedoMod, 0.0, 1.0));
        float giMask = 1.0 - clamp(sLuma * pc.ssgiLightProtect, 0.0, 1.0) * 0.70;
        col += gi * receiverTint * (pc.ssgiStrength * giMask);
    }

    float3 outRGB = inputIsGamma ? toGamma(max(col, 0.0), 2.2) : max(col, 0.0);
    return float4(outRGB, raw.a);
}
