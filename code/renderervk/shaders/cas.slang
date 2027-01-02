// cas.slang — FidelityFX CAS + Radial CA + Vignette + 35mm Film Grain + 8-bit IGN Dither
import post_common;

[vk::binding(0, 0)] Sampler2D uInputTex;

struct CasLensPC
{
    float2 invSrcSize;
    float  casSharpness;
    float  caStrength;

    float  caDeadzone;
    float  vignetteStrength;
    float  vignetteSmoothness;
    float  vignetteRoundness;

    float  grainStrength;
    float  grainLumaProtect;
    float  frameSeed;
    uint   flags; // bit 0: enableDither, bit 1: grainColored, bit 2: casEnabled, bit 3: rcasDenoise

    uint   sharpenMode;   // 0 = Off, 1 = FidelityFX CAS, 2 = FSR 1.0 RCAS
    float  rcasSharpness; // 0.0..1.0
    float  pad0;
    float  pad1;
};

[vk::push_constant]
ConstantBuffer<CasLensPC> pc;

float ignHash(float2 p)
{
    return frac(52.9829189 * frac(dot(p, float2(0.06711056, 0.00583715))));
}

[shader("vertex")]
FullscreenVSOut vsMain(uint vid : SV_VertexID)
{
    return makeFullscreenTriangle(vid);
}

[shader("fragment")]
float4 fsMain(FullscreenVSOut input) : SV_Target0
{
    float2 uv = input.uv;
    float2 px = pc.invSrcSize;

    float3 e = uInputTex.SampleLevel(uv, 0.0).rgb;
    float3 outCol = e;

    // 1. Radial Chromatic Aberration
    float2 d = uv - 0.5;
    float r = length(d);
    float radial = smoothstep(pc.caDeadzone * 0.5, 0.75, r);
    radial *= radial;
    if (pc.caStrength > 0.0001 && radial > 0.0)
    {
        float2 shift = d * (radial * pc.caStrength * 12.0) * px;
        outCol.r = uInputTex.SampleLevel(clamp(uv + shift, 0.0, 1.0), 0.0).r;
        outCol.b = uInputTex.SampleLevel(clamp(uv - shift, 0.0, 1.0), 0.0).b;
    }

    // 2. Sharpening (FidelityFX CAS or FSR 1.0 RCAS)
    if (pc.sharpenMode == 2u && pc.rcasSharpness > 0.001)
    {
        float3 b = uInputTex.SampleLevel(uv + float2( 0.0,  -px.y), 0.0).rgb;
        float3 d0 = uInputTex.SampleLevel(uv + float2(-px.x,  0.0), 0.0).rgb;
        float3 f = uInputTex.SampleLevel(uv + float2( px.x,  0.0), 0.0).rgb;
        float3 h = uInputTex.SampleLevel(uv + float2( 0.0,   px.y), 0.0).rgb;

        float bL = 0.5 * (b.r + b.b) + b.g;
        float dL = 0.5 * (d0.r + d0.b) + d0.g;
        float eL = 0.5 * (e.r + e.b) + e.g;
        float fL = 0.5 * (f.r + f.b) + f.g;
        float hL = 0.5 * (h.r + h.b) + h.g;

        float nz = 1.0;
        if ((pc.flags & 8u) != 0u)
        {
            float lumaAvg = 0.25 * (bL + dL + fL + hL);
            float maxL = max(max(bL, dL), max(fL, max(hL, eL)));
            float minL = min(min(bL, dL), min(fL, min(hL, eL)));
            nz = saturate(1.0 - 0.5 * saturate(abs(lumaAvg - eL) / max(maxL - minL, 1e-5)));
        }

        float3 mn4 = min(min(b, d0), min(f, h));
        float3 mx4 = max(max(b, d0), max(f, h));
        float3 hitMin = mn4 / max(4.0 * mx4, 1e-5);
        float3 hitMax = (1.0 - mx4) / max(4.0 * mn4 - 4.0, -1e-5);
        float3 lobeRGB = max(-hitMin, hitMax);
        float  stops = (1.0 - saturate(pc.rcasSharpness)) * 2.0;
        float  sharp = exp2(-stops);
        float  lobe = max(-0.1875, min(max(lobeRGB.r, max(lobeRGB.g, lobeRGB.b)), 0.0)) * sharp * nz;
        float3 rcasCol = saturate((lobe * (b + d0 + f + h) + e) / (4.0 * lobe + 1.0));
        if (pc.caStrength > 0.0001)
        {
            float detail = dot(rcasCol - e, float3(0.299, 0.587, 0.114));
            outCol = saturate(outCol + detail);
        }
        else
        {
            outCol = rcasCol;
        }
    }
    else if (pc.sharpenMode == 1u && (pc.flags & 4u) != 0u && pc.casSharpness > 0.001)
    {
        float sharp = saturate(pc.casSharpness);
        float3 a = uInputTex.SampleLevel(uv + float2(-px.x, -px.y), 0.0).rgb;
        float3 b = uInputTex.SampleLevel(uv + float2( 0.0,  -px.y), 0.0).rgb;
        float3 c = uInputTex.SampleLevel(uv + float2( px.x, -px.y), 0.0).rgb;
        float3 d0 = uInputTex.SampleLevel(uv + float2(-px.x, 0.0), 0.0).rgb;
        float3 f = uInputTex.SampleLevel(uv + float2( px.x,  0.0), 0.0).rgb;
        float3 g = uInputTex.SampleLevel(uv + float2(-px.x,  px.y), 0.0).rgb;
        float3 h = uInputTex.SampleLevel(uv + float2( 0.0,   px.y), 0.0).rgb;
        float3 i = uInputTex.SampleLevel(uv + float2( px.x,  px.y), 0.0).rgb;

        float3 mnRGB  = min(min(min(d0, e), min(f, b)), h);
        float3 mnRGB2 = min(mnRGB, min(min(a, c), min(g, i)));
        mnRGB += mnRGB2;

        float3 mxRGB  = max(max(max(d0, e), max(f, b)), h);
        float3 mxRGB2 = max(mxRGB, max(max(a, c), max(g, i)));
        mxRGB += mxRGB2;

        float3 rcpMRGB = rcp(max(mxRGB, 1e-5));
        float3 ampRGB  = sqrt(saturate(min(mnRGB, 2.0 - mxRGB) * rcpMRGB));

        float peak = -1.0 / lerp(8.0, 5.0, sharp);
        float3 wRGB = ampRGB * peak;
        float3 rcpW = rcp(1.0 + 4.0 * wRGB);
        float3 casCol = saturate(((b + d0 + f + h) * wRGB + e) * rcpW);
        float detail = dot(casCol - e, float3(0.299, 0.587, 0.114));
        outCol = saturate(outCol + detail);
    }

    // 3. Vignette
    if (pc.vignetteStrength > 0.0001)
    {
        float aspect = (px.y > 0.0) ? (px.x / px.y) : 1.0;
        float2 vCoord = d * float2(lerp(1.0, aspect, saturate(pc.vignetteRoundness)), 1.0) * 2.0;
        float dist = length(vCoord);
        float sm = max(pc.vignetteSmoothness, 0.05);
        float vigMask = 1.0 - smoothstep(1.0 - sm, 1.0 + sm * 0.5, dist);
        outCol *= lerp(1.0, vigMask, saturate(pc.vignetteStrength));
    }

    // 4. 35mm Film Grain
    if (pc.grainStrength > 0.0001)
    {
        float2 p = input.pos.xy + pc.frameSeed * float2(37.0, 91.0);
        float luma = dot(outCol, float3(0.299, 0.587, 0.114));
        float response = lerp(1.0, 1.0 - smoothstep(0.35, 1.0, luma), saturate(pc.grainLumaProtect));

        if ((pc.flags & 2u) != 0u)
        {
            float3 n1 = float3(ignHash(p), ignHash(p + 19.3), ignHash(p + 47.7));
            float3 n2 = float3(ignHash(p + 11.1), ignHash(p + 31.7), ignHash(p + 61.3));
            outCol = saturate(outCol + (n1 - n2) * pc.grainStrength * response);
        }
        else
        {
            float n = ignHash(p) - ignHash(p + 17.3);
            outCol = saturate(outCol + n * pc.grainStrength * response);
        }
    }

    // 5. Final 8-bit IGN Dither
    if ((pc.flags & 1u) != 0u)
    {
        outCol = saturate(outCol + ignDither(input.pos.xy));
    }

    return float4(outCol, 1.0);
}
