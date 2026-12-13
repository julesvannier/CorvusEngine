cbuffer CBuf : register(b0)
{
    row_major float4x4 View;
    row_major float4x4 Proj;
    float Time;
    float3 CameraPosition;
    int Mode;
    float3 DirLightDirection;
    float DirLightIntensity;
    float3 Padding;
    row_major float4x4 InvViewProj;
    row_major float4x4 ShadowTransform;
    bool ShadowEnabled;
    bool AOEnabled;
    float2 Padding2;
};

struct ControlPoint
{
    float3 PositionWS : POSITION;
    float2 uv : TEXCOORD;
};

struct PatchTess
{
    float EdgeTessFactor[4] : SV_TessFactor;
    float InsideTessFactor[2] : SV_InsideTessFactor;
};

struct DomainOut
{
    float4 Position : SV_POSITION;
    float3 PositionWS : TEXCOORD0;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD1;
};

[domain("quad")]
DomainOut Main(PatchTess patchTess, float2 domainUV : SV_DomainLocation, const OutputPatch<ControlPoint, 4> quad)
{
    float3 p0 = lerp(quad[0].PositionWS, quad[1].PositionWS, domainUV.x);
    float3 p1 = lerp(quad[2].PositionWS, quad[3].PositionWS, domainUV.x);
    float2 uv0 = lerp(quad[0].uv, quad[1].uv, domainUV.x);
    float2 uv1 = lerp(quad[2].uv, quad[3].uv, domainUV.x);

    DomainOut output;
    output.PositionWS = lerp(p0, p1, domainUV.y);
    output.Position = mul(mul(float4(output.PositionWS, 1.0), View), Proj);
    output.normal = float3(0.0, 1.0, 0.0);
    output.uv = lerp(uv0, uv1, domainUV.y);
    return output;
}
