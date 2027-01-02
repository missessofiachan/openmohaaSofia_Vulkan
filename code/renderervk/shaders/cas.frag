#version 450

layout(std430, push_constant) uniform CasLensPC {
    vec2  invSrcSize;
    float casSharpness;
    float caStrength;

    float caDeadzone;
    float vignetteStrength;
    float vignetteSmoothness;
    float vignetteRoundness;

    float grainStrength;
    float grainLumaProtect;
    float frameSeed;
    uint  flags; // bit 0: enableDither, bit 1: grainColored, bit 2: casEnabled, bit 3: rcasDenoise

    uint  sharpenMode;   // 0 = Off, 1 = FidelityFX CAS, 2 = FSR 1.0 RCAS
    float rcasSharpness; // 0.0..1.0
    float pad0;
    float pad1;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uInputTex;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

float ignHash(vec2 p) {
    return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715))));
}

void main() {
    vec2 uv = fragUV;
    vec2 px = pc.invSrcSize;
    vec3 e  = textureLod(uInputTex, uv, 0.0).rgb;
    vec3 outCol = e;

    /* 1. Radial Chromatic Aberration */
    vec2  d = uv - 0.5;
    float r = length(d);
    float radial = smoothstep(pc.caDeadzone * 0.5, 0.75, r);
    radial *= radial;
    if (pc.caStrength > 0.0001 && radial > 0.0) {
        vec2 shift = d * (radial * pc.caStrength * 12.0) * px;
        outCol.r = textureLod(uInputTex, clamp(uv + shift, 0.0, 1.0), 0.0).r;
        outCol.b = textureLod(uInputTex, clamp(uv - shift, 0.0, 1.0), 0.0).b;
    }

    /* 2. Sharpening (FidelityFX CAS or FSR 1.0 RCAS) */
    if (pc.sharpenMode == 2u && pc.rcasSharpness > 0.001) {
        vec3 b  = textureLod(uInputTex, uv + vec2( 0.0,  -px.y), 0.0).rgb;
        vec3 d0 = textureLod(uInputTex, uv + vec2(-px.x,  0.0),  0.0).rgb;
        vec3 f  = textureLod(uInputTex, uv + vec2( px.x,  0.0),  0.0).rgb;
        vec3 h  = textureLod(uInputTex, uv + vec2( 0.0,   px.y), 0.0).rgb;

        float bL = 0.5 * (b.r + b.b) + b.g;
        float dL = 0.5 * (d0.r + d0.b) + d0.g;
        float eL = 0.5 * (e.r + e.b) + e.g;
        float fL = 0.5 * (f.r + f.b) + f.g;
        float hL = 0.5 * (h.r + h.b) + h.g;

        float nz = 1.0;
        if ((pc.flags & 8u) != 0u) {
            float lumaAvg = 0.25 * (bL + dL + fL + hL);
            float maxL = max(max(bL, dL), max(fL, max(hL, eL)));
            float minL = min(min(bL, dL), min(fL, min(hL, eL)));
            nz = clamp(1.0 - 0.5 * clamp(abs(lumaAvg - eL) / max(maxL - minL, 1e-5), 0.0, 1.0), 0.0, 1.0);
        }

        vec3 mn4 = min(min(b, d0), min(f, h));
        vec3 mx4 = max(max(b, d0), max(f, h));
        vec3 hitMin = mn4 / max(4.0 * mx4, vec3(1e-5));
        vec3 hitMax = (1.0 - mx4) / max(4.0 * mn4 - 4.0, vec3(-1e-5));
        vec3 lobeRGB = max(-hitMin, hitMax);
        float stops  = (1.0 - clamp(pc.rcasSharpness, 0.0, 1.0)) * 2.0;
        float sharp  = exp2(-stops);
        float lobe   = max(-0.1875, min(max(lobeRGB.r, max(lobeRGB.g, lobeRGB.b)), 0.0)) * sharp * nz;
        vec3 rcasCol = clamp((lobe * (b + d0 + f + h) + e) / (4.0 * lobe + 1.0), 0.0, 1.0);
        if (pc.caStrength > 0.0001) {
            float detail = dot(rcasCol - e, vec3(0.299, 0.587, 0.114));
            outCol = clamp(outCol + detail, 0.0, 1.0);
        } else {
            outCol = rcasCol;
        }
    } else if (pc.sharpenMode == 1u && (pc.flags & 4u) != 0u && pc.casSharpness > 0.001) {
        float sharp = clamp(pc.casSharpness, 0.0, 1.0);
        vec3 a  = textureLod(uInputTex, uv + vec2(-px.x, -px.y), 0.0).rgb;
        vec3 b  = textureLod(uInputTex, uv + vec2( 0.0,  -px.y), 0.0).rgb;
        vec3 c  = textureLod(uInputTex, uv + vec2( px.x, -px.y), 0.0).rgb;
        vec3 d0 = textureLod(uInputTex, uv + vec2(-px.x,  0.0),  0.0).rgb;
        vec3 f  = textureLod(uInputTex, uv + vec2( px.x,  0.0),  0.0).rgb;
        vec3 g  = textureLod(uInputTex, uv + vec2(-px.x,  px.y), 0.0).rgb;
        vec3 h  = textureLod(uInputTex, uv + vec2( 0.0,   px.y), 0.0).rgb;
        vec3 i  = textureLod(uInputTex, uv + vec2( px.x,  px.y), 0.0).rgb;

        vec3 mnRGB  = min(min(min(d0, e), min(f, b)), h);
        vec3 mnRGB2 = min(mnRGB, min(min(a, c), min(g, i)));
        mnRGB += mnRGB2;

        vec3 mxRGB  = max(max(max(d0, e), max(f, b)), h);
        vec3 mxRGB2 = max(mxRGB, max(max(a, c), max(g, i)));
        mxRGB += mxRGB2;

        vec3 rcpMRGB = 1.0 / max(mxRGB, vec3(1e-5));
        vec3 ampRGB  = sqrt(clamp(min(mnRGB, 2.0 - mxRGB) * rcpMRGB, 0.0, 1.0));

        float peak = -1.0 / mix(8.0, 5.0, sharp);
        vec3 wRGB  = ampRGB * peak;
        vec3 rcpW  = 1.0 / (1.0 + 4.0 * wRGB);
        vec3 casCol = clamp(((b + d0 + f + h) * wRGB + e) * rcpW, 0.0, 1.0);
        float detail = dot(casCol - e, vec3(0.299, 0.587, 0.114));
        outCol = clamp(outCol + detail, 0.0, 1.0);
    }

    /* 3. Vignette */
    if (pc.vignetteStrength > 0.0001) {
        float aspect = (px.y > 0.0) ? (px.x / px.y) : 1.0;
        vec2 vCoord = d * vec2(mix(1.0, aspect, clamp(pc.vignetteRoundness, 0.0, 1.0)), 1.0) * 2.0;
        float dist = length(vCoord);
        float sm = max(pc.vignetteSmoothness, 0.05);
        float vigMask = 1.0 - smoothstep(1.0 - sm, 1.0 + sm * 0.5, dist);
        outCol *= mix(1.0, vigMask, clamp(pc.vignetteStrength, 0.0, 1.0));
    }

    /* 4. 35mm Film Grain */
    if (pc.grainStrength > 0.0001) {
        vec2 p = gl_FragCoord.xy + pc.frameSeed * vec2(37.0, 91.0);
        float luma = dot(outCol, vec3(0.299, 0.587, 0.114));
        float response = mix(1.0, 1.0 - smoothstep(0.35, 1.0, luma), clamp(pc.grainLumaProtect, 0.0, 1.0));

        if ((pc.flags & 2u) != 0u) {
            vec3 n1 = vec3(ignHash(p), ignHash(p + 19.3), ignHash(p + 47.7));
            vec3 n2 = vec3(ignHash(p + 11.1), ignHash(p + 31.7), ignHash(p + 61.3));
            outCol = clamp(outCol + (n1 - n2) * pc.grainStrength * response, 0.0, 1.0);
        } else {
            float n = ignHash(p) - ignHash(p + 17.3);
            outCol = clamp(outCol + n * pc.grainStrength * response, 0.0, 1.0);
        }
    }

    /* 5. Final 8-bit IGN Dither */
    if ((pc.flags & 1u) != 0u) {
        outCol = clamp(outCol + (ignHash(gl_FragCoord.xy) - 0.5) / 255.0, 0.0, 1.0);
    }

    outColor = vec4(outCol, 1.0);
}
