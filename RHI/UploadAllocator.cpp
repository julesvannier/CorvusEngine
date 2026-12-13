#include "UploadAllocator.h"

#include <cassert>

UploadAllocator::UploadAllocator(std::shared_ptr<Allocator> allocator, uint64_t sizePerFrame, uint32_t frameCount)
    : m_sizePerFrame(sizePerFrame), m_frameCount(frameCount)
{
    m_buffer = std::make_shared<Buffer>(allocator, sizePerFrame * frameCount, 0, BufferType::Copy, false);
    m_buffer->GetResource().Resource->SetName(L"UploadAllocator");

    void* data = nullptr;
    m_buffer->Map(0, 0, &data);
    m_cpuBase = static_cast<uint8_t*>(data);
    m_gpuBase = m_buffer->GetResource().Resource->GetGPUVirtualAddress();
}

UploadAllocator::~UploadAllocator()
{
    if(m_cpuBase)
        m_buffer->Unmap(0, 0);
}

UploadAllocation UploadAllocator::Allocate(uint64_t size, uint64_t alignment)
{
    const uint64_t alignedOffset = (m_offset + alignment - 1) & ~(alignment - 1);

    if(!m_cpuBase || alignedOffset + size > m_sizePerFrame)
    {
        LOG(Error, "UploadAllocator : out of memory for this frame (" + std::to_string(alignedOffset + size) + " / " + std::to_string(m_sizePerFrame) + " bytes)");
        assert(false);
        return {};
    }

    m_offset = alignedOffset + size;

    UploadAllocation allocation;
    allocation.CPU = m_cpuBase + m_frameStart + alignedOffset;
    allocation.GPU = m_gpuBase + m_frameStart + alignedOffset;
    allocation.Size = size;
    return allocation;
}

void UploadAllocator::BeginFrame(uint64_t frameIndex)
{
    m_frameStart = (frameIndex % m_frameCount) * m_sizePerFrame;
    m_offset = 0;
}
