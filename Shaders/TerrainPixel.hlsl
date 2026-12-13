struct PixelIn
{
    float4 Position : SV_POSITION;
    float3 PositionWS : TEXCOORD0;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD1;
};

struct PixelOut
{
    float3 Albedo : SV_TARGET0;
    float4 Normal : SV_TARGET1;
    float3 MetallicRoughness : SV_TARGET2;
};

PixelOut Main(PixelIn Input)
{
    PixelOut pixelOut;
    pixelOut.Albedo = float3(0.5, 0.5, 0.5);
    pixelOut.Normal = float4(normalize(Input.normal), 1.0);
    pixelOut.MetallicRoughness = float3(0.0, 0.8, 0.0);
    return pixelOut;
}
