SamplerState HeightmapSampler : register(s2);
Texture2D<float> Heightmap : register(t3);

cbuffer TerrainCBuf : register(b4)
{
    float2 TerrainSize;
    float Displacement;
    float TerrainPadding;
};

struct PixelIn
{
    float4 Position : SV_POSITION;
    float3 PositionWS : TEXCOORD0;
    float2 uv : TEXCOORD1;
};

struct PixelOut
{
    float3 Albedo : SV_TARGET0;
    float4 Normal : SV_TARGET1;
    float3 MetallicRoughness : SV_TARGET2;
};

float3 ComputeTerrainNormal(float2 uv)
{
    uint width, height;
    Heightmap.GetDimensions(width, height);
    float2 texel = 1.0 / float2(width, height);

    float hL = Heightmap.SampleLevel(HeightmapSampler, uv - float2(texel.x, 0.0), 0);
    float hR = Heightmap.SampleLevel(HeightmapSampler, uv + float2(texel.x, 0.0), 0);
    float hD = Heightmap.SampleLevel(HeightmapSampler, uv - float2(0.0, texel.y), 0);
    float hU = Heightmap.SampleLevel(HeightmapSampler, uv + float2(0.0, texel.y), 0);

    float2 worldStep = TerrainSize * texel;
    float dhdx = (hR - hL) * Displacement / (2.0 * worldStep.x);
    float dhdz = (hU - hD) * Displacement / (2.0 * worldStep.y);

    return normalize(float3(-dhdx, 1.0, -dhdz));
}

PixelOut Main(PixelIn Input)
{
    PixelOut pixelOut;
    pixelOut.Albedo = float3(0.5, 0.5, 0.5);
    pixelOut.Normal = float4(ComputeTerrainNormal(Input.uv), 1.0);
    pixelOut.MetallicRoughness = float3(0.0, 0.8, 0.0);
    return pixelOut;
}
