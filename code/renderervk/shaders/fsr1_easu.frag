#version 450

layout(std430, push_constant) uniform FsrEasuPC {
    vec4 con0;
    vec4 con1;
    vec4 con2;
    vec4 con3;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uInputTex;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

float fsrMin4(float a, float b, float c, float d) { return min(min(a, b), min(c, d)); }
float fsrMax4(float a, float b, float c, float d) { return max(max(a, b), max(c, d)); }

void fsrEasuSet(
    inout vec2 dir, inout float len, vec2 pp, bool biS, bool biT, bool biU, bool biV,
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
    lenX = clamp(abs(dirX) * lenX, 0.0, 1.0);
    lenX *= lenX;
    len += lenX * w;

    float ec = lE - lC;
    float ca = lC - lA;
    float lenY = max(abs(ec), abs(ca));
    lenY = (lenY > 1e-5) ? (1.0 / lenY) : 0.0;
    float dirY = lE - lA;
    dir.y += dirY * w;
    lenY = clamp(abs(dirY) * lenY, 0.0, 1.0);
    lenY *= lenY;
    len += lenY * w;
}

void fsrEasuTap(
    inout vec3 aC, inout float aW, vec2 off, vec2 dir, vec2 len2, float lob, float clp, vec3 c)
{
    vec2 v;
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

void main() {
    vec2 ip = floor(gl_FragCoord.xy);
    vec2 pp = ip * pc.con0.xy + pc.con0.zw;
    vec2 fp = floor(pp);
    pp -= fp;

    vec2 p0 = fp * pc.con1.xy + pc.con1.zw;
    vec2 p1 = p0 + pc.con2.xy;
    vec2 p2 = p0 + pc.con2.zw;
    vec2 p3 = p0 + pc.con3.xy;

    vec4 bczzR = textureGather(uInputTex, p0, 0);
    vec4 bczzG = textureGather(uInputTex, p0, 1);
    vec4 bczzB = textureGather(uInputTex, p0, 2);
    vec4 ijfeR = textureGather(uInputTex, p1, 0);
    vec4 ijfeG = textureGather(uInputTex, p1, 1);
    vec4 ijfeB = textureGather(uInputTex, p1, 2);
    vec4 klhgR = textureGather(uInputTex, p2, 0);
    vec4 klhgG = textureGather(uInputTex, p2, 1);
    vec4 klhgB = textureGather(uInputTex, p2, 2);
    vec4 zzonR = textureGather(uInputTex, p3, 0);
    vec4 zzonG = textureGather(uInputTex, p3, 1);
    vec4 zzonB = textureGather(uInputTex, p3, 2);

    vec4 bczzL = 0.5 * bczzB + 0.5 * bczzR + bczzG;
    vec4 ijfeL = 0.5 * ijfeB + 0.5 * ijfeR + ijfeG;
    vec4 klhgL = 0.5 * klhgB + 0.5 * klhgR + klhgG;
    vec4 zzonL = 0.5 * zzonB + 0.5 * zzonR + zzonG;

    float bL = bczzL.x, cL = bczzL.y;
    float iL = ijfeL.x, jL = ijfeL.y, fL = ijfeL.z, eL = ijfeL.w;
    float kL = klhgL.x, lL = klhgL.y, hL = klhgL.z, gL = klhgL.w;
    float oL = zzonL.z, nL = zzonL.w;

    vec2  dir = vec2(0.0, 0.0);
    float len = 0.0;
    fsrEasuSet(dir, len, pp, true,  false, false, false, bL, eL, fL, gL, jL);
    fsrEasuSet(dir, len, pp, false, true,  false, false, cL, fL, gL, hL, kL);
    fsrEasuSet(dir, len, pp, false, false, true,  false, fL, iL, jL, kL, nL);
    fsrEasuSet(dir, len, pp, false, false, false, true,  gL, jL, kL, lL, oL);

    vec2  dir2 = dir * dir;
    float dirR = dir2.x + dir2.y;
    bool  zro  = (dirR < (1.0 / 32768.0));
    dirR = zro ? 1.0 : inversesqrt(dirR);
    dir  = zro ? vec2(1.0, 0.0) : (dir * dirR);

    len = len * 0.5;
    len *= len;
    float stretch = (dir.x * dir.x + dir.y * dir.y) / max(abs(dir.x), abs(dir.y));
    vec2  len2    = vec2(1.0 + (stretch - 1.0) * len, 1.0 - 0.5 * len);
    float lob     = 0.5 + ((1.0 / 4.0 - 0.04) - 0.5) * len;
    float clp     = 1.0 / lob;

    vec3 min4 = vec3(
        fsrMin4(ijfeR.z, klhgR.w, ijfeR.y, klhgR.x),
        fsrMin4(ijfeG.z, klhgG.w, ijfeG.y, klhgG.x),
        fsrMin4(ijfeB.z, klhgB.w, ijfeB.y, klhgB.x));
    vec3 max4 = vec3(
        fsrMax4(ijfeR.z, klhgR.w, ijfeR.y, klhgR.x),
        fsrMax4(ijfeG.z, klhgG.w, ijfeG.y, klhgG.x),
        fsrMax4(ijfeB.z, klhgB.w, ijfeB.y, klhgB.x));

    vec3  aC = vec3(0.0, 0.0, 0.0);
    float aW = 0.0;
    fsrEasuTap(aC, aW, vec2( 0.0, -1.0) - pp, dir, len2, lob, clp, vec3(bczzR.x, bczzG.x, bczzB.x));
    fsrEasuTap(aC, aW, vec2( 1.0, -1.0) - pp, dir, len2, lob, clp, vec3(bczzR.y, bczzG.y, bczzB.y));
    fsrEasuTap(aC, aW, vec2(-1.0,  1.0) - pp, dir, len2, lob, clp, vec3(ijfeR.x, ijfeG.x, ijfeB.x));
    fsrEasuTap(aC, aW, vec2( 0.0,  1.0) - pp, dir, len2, lob, clp, vec3(ijfeR.y, ijfeG.y, ijfeB.y));
    fsrEasuTap(aC, aW, vec2( 0.0,  0.0) - pp, dir, len2, lob, clp, vec3(ijfeR.z, ijfeG.z, ijfeB.z));
    fsrEasuTap(aC, aW, vec2(-1.0,  0.0) - pp, dir, len2, lob, clp, vec3(ijfeR.w, ijfeG.w, ijfeB.w));
    fsrEasuTap(aC, aW, vec2( 1.0,  1.0) - pp, dir, len2, lob, clp, vec3(klhgR.x, klhgG.x, klhgB.x));
    fsrEasuTap(aC, aW, vec2( 2.0,  1.0) - pp, dir, len2, lob, clp, vec3(klhgR.y, klhgG.y, klhgB.y));
    fsrEasuTap(aC, aW, vec2( 2.0,  0.0) - pp, dir, len2, lob, clp, vec3(klhgR.z, klhgG.z, klhgB.z));
    fsrEasuTap(aC, aW, vec2( 1.0,  0.0) - pp, dir, len2, lob, clp, vec3(klhgR.w, klhgG.w, klhgB.w));
    fsrEasuTap(aC, aW, vec2( 1.0,  2.0) - pp, dir, len2, lob, clp, vec3(zzonR.z, zzonG.z, zzonB.z));
    fsrEasuTap(aC, aW, vec2( 0.0,  2.0) - pp, dir, len2, lob, clp, vec3(zzonR.w, zzonG.w, zzonB.w));

    vec3 pix = clamp(aC / max(aW, 1e-5), min4, max4);
    outColor = vec4(clamp(pix, 0.0, 1.0), 1.0);
}
