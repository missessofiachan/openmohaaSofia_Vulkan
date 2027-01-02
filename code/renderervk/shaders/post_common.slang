// post_common.slang — Shared color-space, dithering, and fullscreen-triangle helpers
module post_common;

public struct FullscreenVSOut
{
    public float4 pos : SV_Position;
    public float2 uv  : TEXCOORD0;
};

public FullscreenVSOut makeFullscreenTriangle(uint vid)
{
    FullscreenVSOut o;
    o.uv  = float2((vid << 1) & 2, vid & 2);
    o.pos = float4(o.uv * 2.0 - 1.0, 0.0, 1.0);
    return o;
}

public float luminance(float3 c)
{
    return dot(c, float3(0.2126, 0.7152, 0.0722));
}

public float perceptualLuma(float3 srgb)
{
    return dot(srgb, float3(0.299, 0.587, 0.114));
}

public float3 toLinear(float3 c)
{
    return pow(max(c, 0.0), 2.2);
}

public float3 toGamma(float3 c, float g)
{
    return pow(max(c, 0.0), 1.0 / max(g, 0.1));
}

public float ignDither(float2 pixelPos)
{
    float3 magic = float3(0.06711056, 0.00583715, 52.9829189);
    float n = frac(magic.z * frac(dot(pixelPos, magic.xy)));
    return (n - 0.5) / 255.0;
}
