// fsr1_easu.slang — AMD FidelityFX FSR 1.0 EASU (Edge-Adaptive Spatial Upsampling)
import post_common;

[vk::binding(0, 0)] Sampler2D uInputTex;

struct FsrEasuPC
{
    float4 con0;
    float4 con1;
    float4 con2;
    float4 con3;
};

[vk::push_constant]
ConstantBuffer<FsrEasuPC> pc;

float fsrMin4(float a, float b, float c, float d) { return min(min(a, b), min(c, d)); }
float fsrMax4(float a, float b, float c, float d) { return max(max(a, b), max(c, d)); }

void fsrEasuSet(
    inout float2 dir, inout float len, float2 pp, bool biS, bool biT, bool biU, bool biV,
    float lA, float lB, float lC, float lD, float lE)
{
    float w = 0.0;
    if (biS) w = (1.0 - pp.x) * (1.0 - pp.y);
    if (biT) w =        pp.x  * (1.0 - pp.y);
    if (biU) w = (1.0 - pp.x) *        pp.y;
    if (biV) w =        pp.x  *        pp.y;

    float dc = lD - lC;
    float cb = lC - lB;
    float lenX = max(abs(dc), abs(cb));
    lenX = (lenX > 1e-5) ? (1.0 / lenX) : 0.0;
    float dirX = lD - lB;
    dir.x += dirX * w;
    lenX = saturate(abs(dirX) * lenX);
    lenX *= lenX;
    len += lenX * w;

    float ec = lE - lC;
    float ca = lC - lA;
    float lenY = max(abs(ec), abs(ca));
    lenY = (lenY > 1e-5) ? (1.0 / lenY) : 0.0;
    float dirY = lE - lA;
    dir.y += dirY * w;
    lenY = saturate(abs(dirY) * lenY);
    lenY *= lenY;
    len += lenY * w;
}

void fsrEasuTap(
    inout float3 aC, inout float aW, float2 off, float2 dir, float2 len2, float lob, float clp, float3 c)
{
    float2 v;
    v.x = (off.x *  dir.x) + (off.y * dir.y);
    v.y = (off.x * -dir.y) + (off.y *  dir.x);
    v *= len2;
    float d2 = min(dot(v, v), clp);
    float wB = 0.4 * d2 - 1.0;
    float wA = lob * d2 - 1.0;
    wB *= wB;
    wA *= wA;
    wB = 1.5625 * wB - 0.5625;
    float w = wB * wA;
    aC += c * w;
    aW += w;
}

[shader("vertex")]
FullscreenVSOut vsMain(uint vid : SV_VertexID)
{
    return makeFullscreenTriangle(vid);
}

[shader("fragment")]
float4 fsEasu(FullscreenVSOut input) : SV_Target0
{
    float2 ip = floor(input.pos.xy);
    float2 pp = ip * pc.con0.xy + pc.con0.zw;
    float2 fp = floor(pp);
    pp -= fp;

    float2 p0 = fp * pc.con1.xy + pc.con1.zw;
    float2 p1 = p0 + pc.con2.xy;
    float2 p2 = p0 + pc.con2.zw;
    float2 p3 = p0 + pc.con3.xy;

    float4 bczzR = uInputTex.GatherRed(p0);
    float4 bczzG = uInputTex.GatherGreen(p0);
    float4 bczzB = uInputTex.GatherBlue(p0);
    float4 ijfeR = uInputTex.GatherRed(p1);
    float4 ijfeG = uInputTex.GatherGreen(p1);
    float4 ijfeB = uInputTex.GatherBlue(p1);
    float4 klhgR = uInputTex.GatherRed(p2);
    float4 klhgG = uInputTex.GatherGreen(p2);
    float4 klhgB = uInputTex.GatherBlue(p2);
    float4 zzonR = uInputTex.GatherRed(p3);
    float4 zzonG = uInputTex.GatherGreen(p3);
    float4 zzonB = uInputTex.GatherBlue(p3);

    float4 bczzL = 0.5 * bczzB + 0.5 * bczzR + bczzG;
    float4 ijfeL = 0.5 * ijfeB + 0.5 * ijfeR + ijfeG;
    float4 klhgL = 0.5 * klhgB + 0.5 * klhgR + klhgG;
    float4 zzonL = 0.5 * zzonB + 0.5 * zzonR + zzonG;

    float bL = bczzL.x, cL = bczzL.y;
    float iL = ijfeL.x, jL = ijfeL.y, fL = ijfeL.z, eL = ijfeL.w;
    float kL = klhgL.x, lL = klhgL.y, hL = klhgL.z, gL = klhgL.w;
    float oL = zzonL.z, nL = zzonL.w;

    float2 dir = float2(0.0, 0.0);
    float  len = 0.0;
    fsrEasuSet(dir, len, pp, true,  false, false, false, bL, eL, fL, gL, jL);
    fsrEasuSet(dir, len, pp, false, true,  false, false, cL, fL, gL, hL, kL);
    fsrEasuSet(dir, len, pp, false, false, true,  false, fL, iL, jL, kL, nL);
    fsrEasuSet(dir, len, pp, false, false, false, true,  gL, jL, kL, lL, oL);

    float2 dir2 = dir * dir;
    float  dirR = dir2.x + dir2.y;
    bool   zro  = (dirR < (1.0 / 32768.0));
    dirR = zro ? 1.0 : rsqrt(dirR);
    dir  = zro ? float2(1.0, 0.0) : (dir * dirR);

    len = len * 0.5;
    len *= len;
    float stretch = (dir.x * dir.x + dir.y * dir.y) / max(abs(dir.x), abs(dir.y));
    float2 len2 = float2(1.0 + (stretch - 1.0) * len, 1.0 - 0.5 * len);
    float lob = 0.5 + ((1.0 / 4.0 - 0.04) - 0.5) * len;
    float clp = 1.0 / lob;

    float3 min4 = float3(
        fsrMin4(ijfeR.z, klhgR.w, ijfeR.y, klhgR.x),
        fsrMin4(ijfeG.z, klhgG.w, ijfeG.y, klhgG.x),
        fsrMin4(ijfeB.z, klhgB.w, ijfeB.y, klhgB.x));
    float3 max4 = float3(
        fsrMax4(ijfeR.z, klhgR.w, ijfeR.y, klhgR.x),
        fsrMax4(ijfeG.z, klhgG.w, ijfeG.y, klhgG.x),
        fsrMax4(ijfeB.z, klhgB.w, ijfeB.y, klhgB.x));

    float3 aC = float3(0.0, 0.0, 0.0);
    float  aW = 0.0;
    fsrEasuTap(aC, aW, float2( 0.0, -1.0) - pp, dir, len2, lob, clp, float3(bczzR.x, bczzG.x, bczzB.x));
    fsrEasuTap(aC, aW, float2( 1.0, -1.0) - pp, dir, len2, lob, clp, float3(bczzR.y, bczzG.y, bczzB.y));
    fsrEasuTap(aC, aW, float2(-1.0,  1.0) - pp, dir, len2, lob, clp, float3(ijfeR.x, ijfeG.x, ijfeB.x));
    fsrEasuTap(aC, aW, float2( 0.0,  1.0) - pp, dir, len2, lob, clp, float3(ijfeR.y, ijfeG.y, ijfeB.y));
    fsrEasuTap(aC, aW, float2( 0.0,  0.0) - pp, dir, len2, lob, clp, float3(ijfeR.z, ijfeG.z, ijfeB.z));
    fsrEasuTap(aC, aW, float2(-1.0,  0.0) - pp, dir, len2, lob, clp, float3(ijfeR.w, ijfeG.w, ijfeB.w));
    fsrEasuTap(aC, aW, float2( 1.0,  1.0) - pp, dir, len2, lob, clp, float3(klhgR.x, klhgG.x, klhgB.x));
    fsrEasuTap(aC, aW, float2( 2.0,  1.0) - pp, dir, len2, lob, clp, float3(klhgR.y, klhgG.y, klhgB.y));
    fsrEasuTap(aC, aW, float2( 2.0,  0.0) - pp, dir, len2, lob, clp, float3(klhgR.z, klhgG.z, klhgB.z));
    fsrEasuTap(aC, aW, float2( 1.0,  0.0) - pp, dir, len2, lob, clp, float3(klhgR.w, klhgG.w, klhgB.w));
    fsrEasuTap(aC, aW, float2( 1.0,  2.0) - pp, dir, len2, lob, clp, float3(zzonR.z, zzonG.z, zzonB.z));
    fsrEasuTap(aC, aW, float2( 0.0,  2.0) - pp, dir, len2, lob, clp, float3(zzonR.w, zzonG.w, zzonB.w));

    float3 pix = clamp(aC / max(aW, 1e-5), min4, max4);
    return float4(saturate(pix), 1.0);
}
