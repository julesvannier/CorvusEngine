#include "WaterRenderPass.h"
#include "Image.h"

void WaterRenderPass::Initialize(std::shared_ptr<D3D12Driver> device, int width, int height)
{
    m_textureSampler = device->GetLinearWrapSampler();
    
    GraphicsPipelineSpecs specs;
    specs.FormatCount = 1;
    specs.Formats[0] = TextureFormat::RGBA16Float;
    specs.BlendOperation = BlendOperation::Transparency;
    specs.DepthEnabled = true;
    specs.DepthWrite = false;
    specs.Depth = DepthOperation::Less;
    specs.DepthFormat = TextureFormat::R32Depth;
    specs.Cull = CullMode::Back;
    specs.Fill = FillMode::Solid;
    specs.Topology = Patch;
    specs.TessellationEnable = true;
    ShaderCompiler::CompileShader("Shaders/WaterVertex.hlsl", ShaderType::Vertex, specs.ShadersBytecodes[ShaderType::Vertex]);
    ShaderCompiler::CompileShader("Shaders/WaterHullShader.hlsl", ShaderType::Hull, specs.ShadersBytecodes[ShaderType::Hull]);
    ShaderCompiler::CompileShader("Shaders/WaterDomainShader.hlsl", ShaderType::Domain, specs.ShadersBytecodes[ShaderType::Domain]);
    ShaderCompiler::CompileShader("Shaders/WaterPixel.hlsl", ShaderType::Pixel, specs.ShadersBytecodes[ShaderType::Pixel]);

    m_waterTesselationPipeline = device->CreateGraphicsPipeline(specs);

    Image noiseImg;
    noiseImg.LoadImageFromFile("Assets/waterNoise.png");
    m_noiseTex = device->CreateTexture(noiseImg.Width, noiseImg.Height, TextureFormat::R8Norm, TextureType::ShaderResource, "WaterNoise");
    device->CreateShaderResourceView(m_noiseTex);
    device->UploadTextureData(noiseImg, m_noiseTex);

    Image normalImg;
    normalImg.LoadImageFromFile("Assets/waterNM1.png");
    m_normalMap = device->CreateTexture(normalImg.Width, normalImg.Height, TextureFormat::RGBA8, TextureType::ShaderResource, "WaterNormalMap1");
    device->CreateShaderResourceView(m_normalMap);
    device->UploadTextureData(normalImg, m_normalMap);

    Image normalImg2;
    normalImg2.LoadImageFromFile("Assets/waterNM2.png");
    m_normalMap2 = device->CreateTexture(normalImg2.Width, normalImg2.Height, TextureFormat::RGBA8, TextureType::ShaderResource, "WaterNormalMap2");
    device->CreateShaderResourceView(m_normalMap2);
    device->UploadTextureData(normalImg2, m_normalMap2);

    device->FlushUploads();
}

void WaterRenderPass::OnResize(std::shared_ptr<D3D12Driver> device, int width, int height)
{
}

void WaterRenderPass::Pass(std::shared_ptr<D3D12Driver> device, const GlobalPassData& globalPassData, const Camera& camera, const std::vector<RenderMeshData>& renderMeshesData, RenderTargetInfo renderTargetInfo)
{
    GPUScope gpuScope(device, "Water");
    bool foundWaterMesh = false;
    for (const auto renderMeshData : renderMeshesData)
    {
        auto& material = renderMeshData.Material;

        if (!material.IsWater)
            continue;

        foundWaterMesh = true;
    }

    if (!foundWaterMesh)
        return;

    auto waterParamsAddress = device->UploadFrameData(globalPassData.WaterParams);

    auto commandList = device->GetCurrentCommandList();
    
    commandList->SetTopology(Topology::QuadPatch);
    commandList->BindGraphicsPipeline(m_waterTesselationPipeline);
    commandList->ImageBarrier(renderTargetInfo.RenderTexture, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ImageBarrier(renderTargetInfo.DepthBuffer, D3D12_RESOURCE_STATES(D3D12_RESOURCE_STATE_DEPTH_READ | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE));
    commandList->BindRenderTargets({ renderTargetInfo.RenderTexture }, renderTargetInfo.DepthBuffer);
    commandList->BindGraphicsConstantBuffer(globalPassData.SceneConstantBufferAddress, 0);
    commandList->BindGraphicsConstantBuffer(waterParamsAddress, 2);
    commandList->BindGraphicsSampler(m_textureSampler, 3);
    commandList->BindGraphicsShaderResource(m_normalMap, 4);
    commandList->BindGraphicsShaderResource(m_normalMap2, 5);
    commandList->BindGraphicsShaderResource(globalPassData.GBuffer.DepthBuffer, 6);
    commandList->BindGraphicsShaderResource(globalPassData.GBuffer.AlbedoRenderTarget, 7);
    commandList->BindGraphicsShaderResource(globalPassData.GBuffer.NormalRenderTarget, 8);
    commandList->BindGraphicsShaderResource(globalPassData.EnviroMaps.SkyBox, 9);
    commandList->BindGraphicsShaderResource(m_noiseTex, 10);
    
    for(const auto renderMeshData : renderMeshesData)
    {
        auto& material = renderMeshData.Material;

        if (!material.IsWater)
            continue;

        commandList->SetGraphicsShaderResource(renderMeshData.InstancesDataAddress, 1);

        const auto primitives = renderMeshData.Primitives;
        for(const auto& primitive : primitives)
        {
            commandList->BindVertexBuffer(primitive.m_vertexBuffer);
            commandList->BindIndexBuffer(primitive.m_indicesBuffer);
            commandList->DrawIndexed(primitive.m_indexCount, renderMeshData.InstancesTransforms.size());
        }
    }

    commandList->ImageBarrier(renderTargetInfo.RenderTexture, D3D12_RESOURCE_STATE_GENERIC_READ);
    commandList->ImageBarrier(renderTargetInfo.DepthBuffer, D3D12_RESOURCE_STATE_GENERIC_READ);
}