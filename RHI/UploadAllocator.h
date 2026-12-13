#pragma once
#include <Core.h>

#include "Buffer.h"

struct UploadAllocation
{
    void* CPU = nullptr;
    D3D12_GPU_VIRTUAL_ADDRESS GPU = 0;
    uint64_t Size = 0;
};

class UploadAllocator
{
public:
    UploadAllocator(std::shared_ptr<Allocator> allocator, uint64_t sizePerFrame, uint32_t frameCount);
    ~UploadAllocator();

    UploadAllocation Allocate(uint64_t size, uint64_t alignment = 256);
    void BeginFrame(uint64_t frameIndex);

private:
    std::shared_ptr<Buffer> m_buffer;
    uint8_t* m_cpuBase = nullptr;
    D3D12_GPU_VIRTUAL_ADDRESS m_gpuBase = 0;
    uint64_t m_sizePerFrame = 0;
    uint32_t m_frameCount = 0;
    uint64_t m_frameStart = 0;
    uint64_t m_offset = 0;
};
