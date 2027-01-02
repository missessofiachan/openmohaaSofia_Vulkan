// shadow_caster.slang — Depth-Only Shadow Caster Vertex Shader
struct ShadowCasterPC
{
    float4x4 mvp;
};

[vk::push_constant]
ConstantBuffer<ShadowCasterPC> pc;

[shader("vertex")]
float4 vsShadowRigid(float3 inPos : POSITION) : SV_Position
{
    return mul(pc.mvp, float4(inPos, 1.0));
}
