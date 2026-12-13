#include "TransparencyRenderPass.h"

void TransparencyRenderPass::Initialize(std::shared_ptr<D3D12Driver> device, int width, int height)
{
    m_textureSampler = device->GetLinearWrapSampler();

    GraphicsPipelineSpecs specs;
    specs.FormatCount = 1;
    specs.Formats[0] = TextureFormat::RGBA16Float;
    specs.BlendOperation = BlendOperation::Transparency;
    specs.DepthEnabled = true;
    specs.Depth = DepthOperation::Less;
    specs.DepthFormat = TextureFormat::R32Depth;
    specs.Cull = CullMode::Back;
    specs.Fill = FillMode::Solid;
    ShaderCompiler::CompileShader("Shaders/SimpleVertex.hlsl", ShaderType::Vertex, specs.ShadersBytecodes[ShaderType::Vertex]);
    ShaderCompiler::CompileShader("Shaders/TransparentPixel.hlsl", ShaderType::Pixel, specs.ShadersBytecodes[ShaderType::Pixel]);

    m_forwardTransparencyPipeline = device->CreateGraphicsPipeline(specs);
}

void TransparencyRenderPass::OnResize(std::shared_ptr<D3D12Driver> device, int width, int height)
{
}

void TransparencyRenderPass::Pass(std::shared_ptr<D3D12Driver> device, const GlobalPassData& globalPassData, const Camera& camera, const std::vector<RenderMeshData>& renderMeshesData, RenderTargetInfo renderTargetInfo)
{
    GPUScope gpuScope(device, "Transparency");
    // Prepass to list all Opacity values
    bool foundTransparentMesh = false;
    std::vector<float> opacityData;
    for (const auto renderMeshData : renderMeshesData)
    {
        auto& material = renderMeshData.Material;

        if (!material.IsTransparent)
            continue;

        opacityData.emplace_back(material.Opacity);
        foundTransparentMesh = true;
    }

    if (!foundTransparentMesh)
        return;

    auto commandList = device->GetCurrentCommandList();
    
    commandList->SetTopology(Topology::TriangleList);
    commandList->BindGraphicsPipeline(m_forwardTransparencyPipeline);
    commandList->ImageBarrier(renderTargetInfo.RenderTexture, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ImageBarrier(renderTargetInfo.DepthBuffer, D3D12_RESOURCE_STATE_DEPTH_WRITE);
    commandList->BindRenderTargets({ renderTargetInfo.RenderTexture }, renderTargetInfo.DepthBuffer);
    commandList->BindGraphicsConstantBuffer(globalPassData.SceneConstantBufferAddress, 0);
    commandList->BindGraphicsSampler(m_textureSampler, 3);
    commandList->BindGraphicsShaderResource(globalPassData.EnviroMaps.DiffuseIrradianceMap, 7);
    commandList->BindGraphicsShaderResource(globalPassData.EnviroMaps.PrefilterEnvMap, 8);
    commandList->SetGraphicsShaderResource(device->UploadFrameData(opacityData.data(), sizeof(float) * opacityData.size()), 2);

    for(const auto renderMeshData : renderMeshesData)
    {
        auto& material = renderMeshData.Material;

        if (!material.IsTransparent)
            continue;

        commandList->SetGraphicsShaderResource(renderMeshData.InstancesDataAddress, 1);

        if(material.HasAlbedo)
            commandList->BindGraphicsShaderResource(material.Albedo, 4);
        
        if(material.HasNormal)
            commandList->BindGraphicsShaderResource(material.Normal, 5);
        
        if(material.HasMetallicRoughness)
            commandList->BindGraphicsShaderResource(material.MetallicRoughness, 6);
            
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