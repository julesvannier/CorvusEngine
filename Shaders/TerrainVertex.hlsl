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
};

struct VertexOut
{
    float3 PositionWS : POSITION;
    float2 uv : TEXCOORD;
};

VertexOut Main(VertexIn Input, uint InstanceID : SV_InstanceID)
{
    VertexOut Output;
    InstanceData instanceData = InstancesData[InstanceID];
    Output.PositionWS = mul(float4(Input.position, 1.0), instanceData.WorldMat).xyz;
    Output.uv = Input.texcoord;
    return Output;
}
