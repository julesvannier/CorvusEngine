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

struct InstanceData
{
    row_major float4x4 WorldMat;
    bool HasAlbedo;
    bool HasNormalMap;
    bool HasMetallicRoughness;
};

StructuredBuffer<InstanceData> InstancesData : register(t1, space1);

struct VertexIn
{
    float3 position : POSITION;
    float2 texcoord : TEXCOORD;
    float3 normal : NORMAL;
};

struct VertexOut
{
    float4 Position : SV_POSITION;
    float3 PositionWS : TEXCOORD0;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD1;
};

VertexOut Main(VertexIn Input, uint InstanceID : SV_InstanceID)
{
    VertexOut Output;
    InstanceData instanceData = InstancesData[InstanceID];
    Output.PositionWS = mul(float4(Input.position, 1.0), instanceData.WorldMat).xyz;
    Output.Position = mul(mul(float4(Output.PositionWS, 1.0), View), Proj);
    Output.normal = normalize(mul(Input.normal, (float3x3)instanceData.WorldMat));
    Output.uv = Input.texcoord;
    return Output;
}
