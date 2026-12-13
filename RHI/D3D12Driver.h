#pragma once
#include "Core.h"
#include "Device.h"
#include "Allocator.h"
#include "Buffer.h"
#include "CommandList.h"
#include "CommandQueue.h"
#include "ComputePipeline.h"
#include "DescriptorHeap.h"
#include "GPUProfiler.h"
#include "GraphicsPipeline.h"
#include "SwapChain.h"
#include "Sampler.h"
#include "TextureCube.h"
#include "UploadAllocator.h"

struct Image;

struct VRAMStats
{
    uint64_t Used;
    uint64_t Total;
};

class D3D12Driver
{
public:
    D3D12Driver(HWND hwnd);
    ~D3D12Driver();

    void Resize(uint32_t width, uint32_t height);
    void EndFrame();
    void Present(bool vsync);

    void BeginImGuiFrame();
    void EndImGuiFrame();

    void ExecuteCommandBuffers(const std::vector<std::shared_ptr<CommandList>>& buffers, D3D12_COMMAND_LIST_TYPE type);

    std::shared_ptr<CommandList> GetCurrentCommandList() { return m_commandBuffers[m_frameIndex]; }
    std::shared_ptr<Texture> GetBackBuffer() { return m_swapChain->GetTexture(m_frameIndex); }
    VRAMStats GetVRAMStats() const;

    std::shared_ptr<GraphicsPipeline> CreateGraphicsPipeline(GraphicsPipelineSpecs& specs);
    std::shared_ptr<ComputePipeline> CreateComputePipeline(Shader& computeShader);
    std::shared_ptr<Buffer> CreateBuffer(uint64_t size, uint64_t stride, BufferType type, bool readback);
    void CreateConstantBuffer(std::shared_ptr<Buffer> buffer);
    void CreateDepthView(std::shared_ptr<Texture> texture);
    void CreateShaderResourceView(std::shared_ptr<Texture> texture);
    void CreateRenderTargetView(std::shared_ptr<Texture> texture);
    void CreateUnorderedAccessView(std::shared_ptr<Texture> texture);
    std::shared_ptr<Texture> CreateTexture(int width, int height, TextureFormat format, TextureType type, const char* name = nullptr);
    std::shared_ptr<Sampler> CreateSampler(D3D12_TEXTURE_ADDRESS_MODE addressMode, D3D12_FILTER filter, D3D12_COMPARISON_FUNC comparisonFunc = D3D12_COMPARISON_FUNC_NEVER);

    std::shared_ptr<Sampler> GetLinearWrapSampler() { return m_linearWrapSampler; }
    std::shared_ptr<Sampler> GetMaxLinearWrapSampler() { return m_maxLinearWrapSampler; }
    std::shared_ptr<Sampler> GetPointWrapSampler() { return m_pointWrapSampler; }
    std::shared_ptr<Sampler> GetShadowComparisonSampler() { return m_shadowComparisonSampler; }

    std::shared_ptr<TextureCube> LoadTextureCube(const std::wstring& filePath);
    std::shared_ptr<TextureCube> CreateTextureCube(uint32_t width, uint32_t height, TextureFormat format, uint32_t mipLevels = 5, const char* name = nullptr);
    std::shared_ptr<CommandList> CreateGraphicsCommandList();

    void UploadBufferData(void* pData, uint64_t size, std::shared_ptr<Buffer> destBuffer);
    void UploadTextureData(Image& image, std::shared_ptr<Texture> destTexture);
    void CopyBufferToBuffer(std::shared_ptr<Buffer> sourceBuffer, std::shared_ptr<Buffer> destBuffer);
    void CopyTextureToTexture(std::shared_ptr<Texture> sourceTexture, std::shared_ptr<Texture> destTexture);
    bool HasPendingUploads() const { return !m_uploadCommands.empty(); }
    void FlushUploads();

    UploadAllocation AllocateUpload(uint64_t size, uint64_t alignment = 256) { return m_uploadAllocator->Allocate(size, alignment); }
    D3D12_GPU_VIRTUAL_ADDRESS UploadFrameData(const void* data, uint64_t size);
    template<typename T>
    D3D12_GPU_VIRTUAL_ADDRESS UploadFrameData(const T& data) { return UploadFrameData(&data, sizeof(T)); }

    void WaitForGPU();

    void BeginGPUScope(const std::string& name) { m_profiler->BeginScope(GetCurrentCommandList()->GetCommandList(), name); }
    void EndGPUScope() { m_profiler->EndScope(GetCurrentCommandList()->GetCommandList()); }
    void ResolveGPUTimings() { m_profiler->Resolve(GetCurrentCommandList()->GetCommandList()); }
    const std::vector<GPUTiming>& GetGPUTimings() const { return m_profiler->GetTimings(); }

private:
    enum class UploadCommandType
    {
        HostToDeviceShared,
        HostToDeviceLocal,
        BufferToBuffer,
        TextureToTexture,
        BufferToTexture
    };

    struct UploadCommand
    {
        UploadCommandType type;
        void* data;
        uint64_t size;

        uint32_t rowPitchSrc = 0;
        uint32_t rowPitchDst = 0;
        uint32_t rowCount = 0;

        std::shared_ptr<Texture> sourceTexture;
        std::shared_ptr<Texture> destTexture;

        std::shared_ptr<Buffer> sourceBuffer;
        std::shared_ptr<Buffer> destBuffer;
    };

    std::shared_ptr<Device> m_device;
    std::shared_ptr<CommandQueue> m_directCommandQueue;
    std::shared_ptr<CommandQueue> m_computeCommandQueue;
    std::shared_ptr<CommandQueue> m_copyCommandQueue;
    std::shared_ptr<Allocator> m_allocator;
    std::shared_ptr<UploadAllocator> m_uploadAllocator;
    std::shared_ptr<SwapChain> m_swapChain;
    std::shared_ptr<GPUProfiler> m_profiler;
    Heaps m_heaps;

    uint64_t m_frameIndex;
    uint64_t m_frameValues[FRAMES_IN_FLIGHT];
    std::shared_ptr<CommandList> m_commandBuffers[FRAMES_IN_FLIGHT];

    std::shared_ptr<CommandList> m_uploadCommandList;
    std::vector<UploadCommand> m_uploadCommands;

    DescriptorHandle m_fontDescriptor;

    std::shared_ptr<Sampler> m_linearWrapSampler;
    std::shared_ptr<Sampler> m_maxLinearWrapSampler;
    std::shared_ptr<Sampler> m_pointWrapSampler;
    std::shared_ptr<Sampler> m_shadowComparisonSampler;
};

struct GPUScope
{
    GPUScope(const std::shared_ptr<D3D12Driver>& driver, const std::string& name) : m_driver(driver.get()) { m_driver->BeginGPUScope(name); }
    ~GPUScope() { m_driver->EndGPUScope(); }

    D3D12Driver* m_driver;
};
