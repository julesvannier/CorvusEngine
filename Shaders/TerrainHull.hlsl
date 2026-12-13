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

static const float TessFactor = 32.0;

PatchTess ConstantHS(InputPatch<ControlPoint, 4> patch, uint patchID : SV_PrimitiveID)
{
    PatchTess output;
    output.EdgeTessFactor[0] = TessFactor;
    output.EdgeTessFactor[1] = TessFactor;
    output.EdgeTessFactor[2] = TessFactor;
    output.EdgeTessFactor[3] = TessFactor;
    output.InsideTessFactor[0] = TessFactor;
    output.InsideTessFactor[1] = TessFactor;
    return output;
}

[domain("quad")]
[partitioning("fractional_odd")]
[outputtopology("triangle_cw")]
[outputcontrolpoints(4)]
[patchconstantfunc("ConstantHS")]
[maxtessfactor(64.0)]
ControlPoint Main(InputPatch<ControlPoint, 4> patch, uint i : SV_OutputControlPointID, uint patchID : SV_PrimitiveID)
{
    return patch[i];
}
