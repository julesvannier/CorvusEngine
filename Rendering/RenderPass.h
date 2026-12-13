#pragma once
#include "Camera.h"
#include "RenderingLayouts.h"
#include "RenderItem.h"

struct DirectionalLightInfo
{
    DirectX::XMFLOAT3 Direction = { 1.0, 1.0, 0.0 };
    float Intensity = 1.0f;
};

struct ShadowMap
{
    DirectX::XMFLOAT4X4 ShadowTransform = {};
    std::shared_ptr<Texture> DepthBuffer;
};

struct GBuffer
{
    std::shared_ptr<Texture> AlbedoRenderTarget;
    std::shared_ptr<Texture> NormalRenderTarget;
    std::shared_ptr<Texture> MetallicRoughnessRenderTarget;
    std::shared_ptr<Texture> DepthBuffer;
};

struct EnvironmentMaps
{
    std::shared_ptr<TextureCube> SkyBox;
    std::shared_ptr<TextureCube> DiffuseIrradianceMap;
    std::shared_ptr<TextureCube> PrefilterEnvMap;
    std::shared_ptr<Texture> BRDFLut;
};

struct GlobalPassData
{
    float DeltaTime;
    float ElapsedTime;
    int ViewMode;
    std::vector<PointLight> PointLights;
    DirectionalLightInfo DirectionalInfo;
    float ViewportSizeX;
    float ViewportSizeY;
    bool EnableShadows;
    ShadowMap ShadowMap;
    GBuffer GBuffer;
    WaterConstantBuffer WaterParams;
    float TerrainDisplacement;
    DirectX::XMFLOAT2 TerrainSize;
    EnvironmentMaps EnviroMaps;
    bool EnableSSAO;
    SSAOConstantBuffer SSAOParams;
    std::shared_ptr<Texture> AO;
    D3D12_GPU_VIRTUAL_ADDRESS SceneConstantBufferAddress = 0;
};

struct RenderMeshData
{
    std::string MeshIdentifier;
    std::vector<Primitive> Primitives;
    std::vector<DirectX::XMFLOAT4X4> InstancesTransforms;
    Material Material;
    D3D12_GPU_VIRTUAL_ADDRESS InstancesDataAddress = 0;
};

struct RenderTargetInfo
{
    std::shared_ptr<Texture> RenderTexture;
    std::shared_ptr<Texture> DepthBuffer;
};

class RenderPass
{
public:
    virtual ~RenderPass() = default;
    virtual void Initialize(std::shared_ptr<D3D12Driver> device, int width, int height) = 0;
    virtual void Pass(std::shared_ptr<D3D12Driver> device, const GlobalPassData& globalPassData, const Camera& camera, const std::vector<RenderMeshData>& renderMeshesData, RenderTargetInfo renderTarget) = 0;
    virtual void OnResize(std::shared_ptr<D3D12Driver> device, int width, int height) = 0;
};
