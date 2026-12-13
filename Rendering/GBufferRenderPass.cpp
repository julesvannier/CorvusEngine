#include "GBufferRenderPass.h"

void GBufferRenderPass::Initialize(std::shared_ptr<D3D12Driver> device, int width, int height)
{
    m_textureSampler = device->GetLinearWrapSampler();
    m_heightmapSampler = device->CreateSampler(D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_FILTER_MIN_MAG_MIP_LINEAR);

    GraphicsPipelineSpecs geomSpecs;
    geomSpecs.FormatCount = 4;
    geomSpecs.Formats[0] = TextureFormat::R11G11B10Float;
    geomSpecs.Formats[1] = TextureFormat::RGBA8SNorm;
    geomSpecs.Formats[2] = TextureFormat::R11G11B10Float;
    geomSpecs.Formats[3] = TextureFormat::R11G11B10Float;
    geomSpecs.DepthEnabled = true;
    geomSpecs.Depth = DepthOperation::Less;
    geomSpecs.DepthFormat = TextureFormat::R32Depth;
    geomSpecs.Cull = CullMode::Back;
    geomSpecs.Fill = FillMode::Solid;
    geomSpecs.BlendOperation = BlendOperation::None;
    ShaderCompiler::CompileShader("Shaders/SimpleVertex.hlsl", ShaderType::Vertex, geomSpecs.ShadersBytecodes[ShaderType::Vertex]);
    ShaderCompiler::CompileShader("Shaders/DeferredGBufferPixel.hlsl", ShaderType::Pixel, geomSpecs.ShadersBytecodes[ShaderType::Pixel]);

    m_deferredGeometryPipeline = device->CreateGraphicsPipeline(geomSpecs);

    GraphicsPipelineSpecs terrainSpecs = geomSpecs;
    // terrainSpecs.Fill = FillMode::Wireframe;
    terrainSpecs.Topology = Patch;
    terrainSpecs.TessellationEnable = true;
    ShaderCompiler::CompileShader("Shaders/TerrainVertex.hlsl", ShaderType::Vertex, terrainSpecs.ShadersBytecodes[ShaderType::Vertex]);
    ShaderCompiler::CompileShader("Shaders/TerrainHull.hlsl", ShaderType::Hull, terrainSpecs.ShadersBytecodes[ShaderType::Hull]);
    ShaderCompiler::CompileShader("Shaders/TerrainDomain.hlsl", ShaderType::Domain, terrainSpecs.ShadersBytecodes[ShaderType::Domain]);
    ShaderCompiler::CompileShader("Shaders/TerrainPixel.hlsl", ShaderType::Pixel, terrainSpecs.ShadersBytecodes[ShaderType::Pixel]);

    m_terrainPipeline = device->CreateGraphicsPipeline(terrainSpecs);

    OnResize(device, width, height);
}

void GBufferRenderPass::OnResize(std::shared_ptr<D3D12Driver> device, int width, int height)
{
    m_GBuffer.AlbedoRenderTarget.reset();
    m_GBuffer.NormalRenderTarget.reset();
    m_GBuffer.MetallicRoughnessRenderTarget.reset();
    m_GBuffer.DepthBuffer.reset();
    
    m_GBuffer.DepthBuffer = device->CreateTexture(width, height, TextureFormat::R32Depth, TextureType::DepthTarget, "GBuffer_Depth");
    device->CreateDepthView(m_GBuffer.DepthBuffer);
    m_GBuffer.DepthBuffer->SetFormat(TextureFormat::R32Float);
    device->CreateShaderResourceView(m_GBuffer.DepthBuffer);
    m_GBuffer.DepthBuffer->SetFormat(TextureFormat::R32Depth);
    
    m_GBuffer.AlbedoRenderTarget = device->CreateTexture(width, height, TextureFormat::R11G11B10Float, TextureType::RenderTarget, "GBuffer_Albedo");
    device->CreateRenderTargetView(m_GBuffer.AlbedoRenderTarget);
    device->CreateShaderResourceView(m_GBuffer.AlbedoRenderTarget);

    m_GBuffer.NormalRenderTarget = device->CreateTexture(width, height, TextureFormat::RGBA8SNorm, TextureType::RenderTarget, "GBuffer_Normal");
    device->CreateRenderTargetView(m_GBuffer.NormalRenderTarget);
    device->CreateShaderResourceView(m_GBuffer.NormalRenderTarget);

    m_GBuffer.MetallicRoughnessRenderTarget = device->CreateTexture(width, height, TextureFormat::R11G11B10Float, TextureType::RenderTarget, "GBuffer_MetallicRoughness");
    device->CreateRenderTargetView(m_GBuffer.MetallicRoughnessRenderTarget);
    device->CreateShaderResourceView(m_GBuffer.MetallicRoughnessRenderTarget);
}

void GBufferRenderPass::Pass(std::shared_ptr<D3D12Driver> device, const GlobalPassData& globalPassData, const Camera& camera, const std::vector<RenderMeshData>& renderMeshesData, RenderTargetInfo renderTarget)
{
    GPUScope gpuScope(device, "GBuffer");
    auto commandList = device->GetCurrentCommandList();

    commandList->SetViewport(0, 0, globalPassData.ViewportSizeX, globalPassData.ViewportSizeY);

    std::unordered_map<std::shared_ptr<Texture>, D3D12_RESOURCE_STATES> renderTargetsBatchedBarriers;
    renderTargetsBatchedBarriers.emplace(m_GBuffer.AlbedoRenderTarget, D3D12_RESOURCE_STATE_RENDER_TARGET);
    renderTargetsBatchedBarriers.emplace(m_GBuffer.NormalRenderTarget, D3D12_RESOURCE_STATE_RENDER_TARGET);
    renderTargetsBatchedBarriers.emplace(m_GBuffer.MetallicRoughnessRenderTarget, D3D12_RESOURCE_STATE_RENDER_TARGET);
    renderTargetsBatchedBarriers.emplace(m_GBuffer.DepthBuffer, D3D12_RESOURCE_STATE_DEPTH_WRITE);
    commandList->ImageBarrier(renderTargetsBatchedBarriers);

    commandList->ClearRenderTarget(m_GBuffer.AlbedoRenderTarget, 0.0f, 0.0f, 0.0f, 1.0f);
    commandList->ClearRenderTarget(m_GBuffer.NormalRenderTarget, 0.0f, 0.0f, 0.0f, 1.0f);
    commandList->ClearRenderTarget(m_GBuffer.MetallicRoughnessRenderTarget, 0.0f, 0.0f, 0.0f, 1.0f);
    commandList->ClearDepthTarget(m_GBuffer.DepthBuffer);

    commandList->BindRenderTargets({  m_GBuffer.AlbedoRenderTarget,
                                        m_GBuffer.NormalRenderTarget,
                                        m_GBuffer.MetallicRoughnessRenderTarget },
                                        m_GBuffer.DepthBuffer);

    commandList->SetTopology(Topology::TriangleList);
    commandList->BindGraphicsPipeline(m_deferredGeometryPipeline);
    commandList->BindGraphicsConstantBuffer(globalPassData.SceneConstantBufferAddress, 0);
    commandList->BindGraphicsSampler(m_textureSampler, 2);

    for(const auto renderMeshData : renderMeshesData)
    {
        auto& material = renderMeshData.Material;

        if (material.IsTransparent || material.IsWater || material.IsTerrain)
            continue;

        commandList->SetGraphicsShaderResource(renderMeshData.InstancesDataAddress, 1);

        if(material.HasAlbedo)
            commandList->BindGraphicsShaderResource(material.Albedo, 3);

        if(material.HasNormal)
            commandList->BindGraphicsShaderResource(material.Normal, 4);

        if(material.HasMetallicRoughness)
            commandList->BindGraphicsShaderResource(material.MetallicRoughness, 5);
            
        for (const auto& primitive : renderMeshData.Primitives)
        {
            commandList->BindVertexBuffer(primitive.m_vertexBuffer);
            commandList->BindIndexBuffer(primitive.m_indicesBuffer);
            commandList->DrawIndexed(primitive.m_indexCount, renderMeshData.InstancesTransforms.size());
        }
    }

    commandList->SetTopology(Topology::QuadPatch);
    commandList->BindGraphicsPipeline(m_terrainPipeline);
    commandList->BindGraphicsConstantBuffer(globalPassData.SceneConstantBufferAddress, 0);
    commandList->BindGraphicsSampler(m_heightmapSampler, 2);

    TerrainConstantBuffer terrainCbuf = {};
    terrainCbuf.Displacement = globalPassData.TerrainDisplacement;
    terrainCbuf.TerrainSize = globalPassData.TerrainSize;
    commandList->BindGraphicsConstantBuffer(device->UploadFrameData(terrainCbuf), 4);

    for(const auto& renderMeshData : renderMeshesData)
    {
        if (!renderMeshData.Material.IsTerrain || !renderMeshData.Material.Heightmap)
            continue;

        commandList->SetGraphicsShaderResource(renderMeshData.InstancesDataAddress, 1);
        commandList->BindGraphicsShaderResource(renderMeshData.Material.Heightmap, 3);

        for(const auto& primitive : renderMeshData.Primitives)
        {
            commandList->BindVertexBuffer(primitive.m_vertexBuffer);
            commandList->BindIndexBuffer(primitive.m_indicesBuffer);
            commandList->DrawIndexed(primitive.m_indexCount, renderMeshData.InstancesTransforms.size());
        }
    }

    commandList->SetTopology(Topology::TriangleList);

    std::unordered_map<std::shared_ptr<Texture>, D3D12_RESOURCE_STATES> readBatchedBarriers;
    readBatchedBarriers.emplace(m_GBuffer.AlbedoRenderTarget, D3D12_RESOURCE_STATE_GENERIC_READ);
    readBatchedBarriers.emplace(m_GBuffer.NormalRenderTarget, D3D12_RESOURCE_STATE_GENERIC_READ);
    readBatchedBarriers.emplace(m_GBuffer.MetallicRoughnessRenderTarget, D3D12_RESOURCE_STATE_GENERIC_READ);
    readBatchedBarriers.emplace(m_GBuffer.DepthBuffer, D3D12_RESOURCE_STATE_GENERIC_READ);
    commandList->ImageBarrier(readBatchedBarriers);
}