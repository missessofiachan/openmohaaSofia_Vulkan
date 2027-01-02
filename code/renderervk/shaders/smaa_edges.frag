#version 450

layout(std430, push_constant) uniform SmaaPC {
    vec4  rtMetrics;
    float threshold;
    float localContrast;
    int   maxSearchSteps;
    float cornerRounding;
    uint  flags;
    vec3  pad;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uTex0;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

void main() {
    vec2 uv = fragUV;
    vec2 px = pc.rtMetrics.xy;
    vec2 edges;
    vec4 delta;

    if ((pc.flags & 1u) == 0u) {
        const vec3 w = vec3(0.2126, 0.7152, 0.0722);
        float L       = dot(textureLod(uTex0, uv, 0.0).rgb, w);
        float Lleft   = dot(textureLod(uTex0, uv + vec2(-px.x, 0.0), 0.0).rgb, w);
        float Ltop    = dot(textureLod(uTex0, uv + vec2( 0.0, -px.y), 0.0).rgb, w);
        delta.xy      = abs(L - vec2(Lleft, Ltop));
        edges         = step(vec2(pc.threshold), delta.xy);
        if (dot(edges, vec2(1.0)) == 0.0) discard;

        float Lright  = dot(textureLod(uTex0, uv + vec2( px.x, 0.0), 0.0).rgb, w);
        float Lbottom = dot(textureLod(uTex0, uv + vec2( 0.0,  px.y), 0.0).rgb, w);
        delta.zw      = abs(L - vec2(Lright, Lbottom));
        vec2 maxDelta = max(delta.xy, delta.zw);

        float Lll     = dot(textureLod(uTex0, uv + vec2(-2.0 * px.x, 0.0), 0.0).rgb, w);
        float Ltt     = dot(textureLod(uTex0, uv + vec2( 0.0, -2.0 * px.y), 0.0).rgb, w);
        delta.zw      = abs(vec2(Lleft, Ltop) - vec2(Lll, Ltt));
        maxDelta      = max(maxDelta, delta.zw);
        float finalDelta = max(maxDelta.x, maxDelta.y);
        edges *= step(vec2(finalDelta), pc.localContrast * delta.xy);
    } else {
        vec3 C     = textureLod(uTex0, uv, 0.0).rgb;
        vec3 Cleft = textureLod(uTex0, uv + vec2(-px.x, 0.0), 0.0).rgb;
        vec3 Ctop  = textureLod(uTex0, uv + vec2( 0.0, -px.y), 0.0).rgb;
        vec3 t     = abs(C - Cleft);
        delta.x    = max(max(t.r, t.g), t.b);
        t          = abs(C - Ctop);
        delta.y    = max(max(t.r, t.g), t.b);
        edges      = step(vec2(pc.threshold), delta.xy);
        if (dot(edges, vec2(1.0)) == 0.0) discard;

        vec3 Cright  = textureLod(uTex0, uv + vec2( px.x, 0.0), 0.0).rgb;
        vec3 Cbottom = textureLod(uTex0, uv + vec2( 0.0,  px.y), 0.0).rgb;
        t            = abs(C - Cright);
        delta.z      = max(max(t.r, t.g), t.b);
        t            = abs(C - Cbottom);
        delta.w      = max(max(t.r, t.g), t.b);
        vec2 maxDelta = max(delta.xy, delta.zw);

        vec3 Cll = textureLod(uTex0, uv + vec2(-2.0 * px.x, 0.0), 0.0).rgb;
        vec3 Ctt = textureLod(uTex0, uv + vec2( 0.0, -2.0 * px.y), 0.0).rgb;
        t        = abs(Cleft - Cll);
        delta.z  = max(max(t.r, t.g), t.b);
        t        = abs(Ctop - Ctt);
        delta.w  = max(max(t.r, t.g), t.b);
        maxDelta = max(maxDelta, delta.zw);
        float finalDelta = max(maxDelta.x, maxDelta.y);
        edges *= step(vec2(finalDelta), pc.localContrast * delta.xy);
    }

    outColor = vec4(edges, 0.0, 0.0);
}
