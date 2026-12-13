#include "LightingRenderPass.h"

void LightingRenderPass::Initialize(std::shared_ptr<D3D12Driver> device, int width, int height)
{
    m_textureSampler = device->GetLinearWrapSampler();
    m_comparisonSampler = device->GetShadowComparisonSampler();

    GraphicsPipelineSpecs dirLightSpecs;
    dirLightSpecs.FormatCount = 1;
    dirLightSpecs.Formats[0] = TextureFormat::RGBA16Float;
    dirLightSpecs.BlendOperation = BlendOperation::None;
    dirLightSpecs.DepthEnabled = false;
    dirLightSpecs.Cull = CullMode::Back;
    dirLightSpecs.Fill = FillMode::Solid;
    ShaderCompiler::CompileShader("Shaders/ScreenQuadVertex.hlsl", ShaderType::Vertex, dirLightSpecs.ShadersBytecodes[ShaderType::Vertex]);
    ShaderCompiler::CompileShader("Shaders/DeferredLightingPixel.hlsl", ShaderType::Pixel, dirLightSpecs.ShadersBytecodes[ShaderType::Pixel]);

    m_deferredDirLightPipeline = device->CreateGraphicsPipeline(dirLightSpecs);

    GraphicsPipelineSpecs pointLightSpecs;
    pointLightSpecs.FormatCount = 1;
    pointLightSpecs.Formats[0] = TextureFormat::RGBA16Float;
    pointLightSpecs.BlendOperation = BlendOperation::Additive;
    pointLightSpecs.Cull = CullMode::Back;
    pointLightSpecs.Fill = FillMode::Solid;
    pointLightSpecs.DepthEnabled = false;
    ShaderCompiler::CompileShader("Shaders/DeferredPointLightVertex.hlsl", ShaderType::Vertex, pointLightSpecs.ShadersBytecodes[ShaderType::Vertex]);
    ShaderCompiler::CompileShader("Shaders/DeferredPointLightPixel.hlsl", ShaderType::Pixel, pointLightSpecs.ShadersBytecodes[ShaderType::Pixel]);

    m_deferredPointLightPipeline = device->CreateGraphicsPipeline(pointLightSpecs);

    OnResize(device, width, height);

    m_pointLightMesh = std::make_shared<RenderItem>();
    m_pointLightMesh->ImportMesh(device, "Assets/sphere.gltf");
}

void LightingRenderPass::OnResize(std::shared_ptr<D3D12Driver> device, int width, int height)
{
}

void LightingRenderPass::Pass(std::shared_ptr<D3D12Driver> device, const GlobalPassData& globalPassData, const Camera& camera, const std::vector<RenderMeshData>& renderMeshesData, RenderTargetInfo renderTarget)
{
    GPUScope gpuScope(device, "Lighting");
    auto GBuffer = globalPassData.GBuffer;

    auto commandList = device->GetCurrentCommandList();
    commandList->SetViewport(0, 0, globalPassData.ViewportSizeX, globalPassData.ViewportSizeY);

    // ------------------------------------------------------------- Lighting Pass (directional) --------------------------------------------------------------------

    commandList->ImageBarrier(renderTarget.RenderTexture, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->BindRenderTargets({ renderTarget.RenderTexture }, nullptr);
    
    commandList->SetTopology(Topology::TriangleList);
    commandList->BindGraphicsPipeline(m_deferredDirLightPipeline);
    commandList->BindGraphicsConstantBuffer(globalPassData.SceneConstantBufferAddress, 0);
    commandList->BindGraphicsSampler(m_textureSampler, 1);
    commandList->BindGraphicsShaderResource(GBuffer.AlbedoRenderTarget, 2);
    commandList->BindGraphicsShaderResource(GBuffer.NormalRenderTarget, 3);
    commandList->BindGraphicsShaderResource(GBuffer.MetallicRoughnessRenderTarget, 4);
    commandList->BindGraphicsShaderResource(GBuffer.DepthBuffer, 5);
    commandList->BindGraphicsShaderResource(globalPassData.EnviroMaps.DiffuseIrradianceMap, 6);
    commandList->BindGraphicsShaderResource(globalPassData.EnviroMaps.PrefilterEnvMap, 7);
    if(globalPassData.EnableShadows)
    {
        commandList->BindGraphicsShaderResource(globalPassData.ShadowMap.DepthBuffer, 8);
        commandList->BindGraphicsSampler(m_comparisonSampler, 9);
    }
    if (globalPassData.EnableSSAO)
        commandList->BindGraphicsShaderResource(globalPassData.AO, 10);
    // commandList->BindGraphicsShaderResource(globalPassData.BRDFLut, 8);
    commandList->Draw(6);

    // ------------------------------------------------------------- Lights Volumes --------------------------------------------------------------------

    if(globalPassData.PointLights.empty() /* || globalPassData.ViewMode > 0 */)
        return;

    commandList->SetTopology(Topology::TriangleList);
    commandList->BindGraphicsPipeline(m_deferredPointLightPipeline);
    commandList->BindGraphicsConstantBuffer(globalPassData.SceneConstantBufferAddress, 0);
    commandList->BindGraphicsShaderResource(GBuffer.AlbedoRenderTarget, 2);
    commandList->BindGraphicsShaderResource(GBuffer.NormalRenderTarget, 3);
    commandList->BindGraphicsShaderResource(GBuffer.MetallicRoughnessRenderTarget, 4);
    commandList->BindGraphicsShaderResource(GBuffer.DepthBuffer, 5);

    std::vector<InstanceData> instancesData;
    for(int i = 0; i < globalPassData.PointLights.size(); i++)
    {
        float radius = globalPassData.PointLights[i].Radius;

        InstanceData instanceData;
        DirectX::XMMATRIX mat = DirectX::XMMatrixIdentity();
        mat *= DirectX::XMMatrixScaling(radius, radius, radius);
        mat *= DirectX::XMMatrixTranslation(globalPassData.PointLights[i].Position.x, globalPassData.PointLights[i].Position.y, globalPassData.PointLights[i].Position.z);
        DirectX::XMStoreFloat4x4(&instanceData.WorldMat, mat);
        instancesData.emplace_back(instanceData);
    }

    auto transformsAddress = device->UploadFrameData(instancesData.data(), sizeof(InstanceData) * instancesData.size());
    auto infosAddress = device->UploadFrameData(globalPassData.PointLights.data(), sizeof(PointLight) * globalPassData.PointLights.size());

    commandList->SetGraphicsShaderResource(transformsAddress, 1);
    commandList->SetGraphicsShaderResource(infosAddress, 6);
    commandList->BindVertexBuffer(m_pointLightMesh->GetPrimitives()[0].m_vertexBuffer);
    commandList->BindIndexBuffer(m_pointLightMesh->GetPrimitives()[0].m_indicesBuffer);
    commandList->DrawIndexed(m_pointLightMesh->GetPrimitives()[0].m_indexCount, globalPassData.PointLights.size());
    
    commandList->ImageBarrier(renderTarget.RenderTexture, D3D12_RESOURCE_STATE_GENERIC_READ);
}
