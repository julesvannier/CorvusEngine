#include "GPUProfiler.h"

GPUProfiler::GPUProfiler(std::shared_ptr<Device> device, std::shared_ptr<Allocator> allocator, ID3D12CommandQueue* queue)
{
    const uint32_t queryCount = MAX_SCOPES * 2 * FRAMES_IN_FLIGHT;

    D3D12_QUERY_HEAP_DESC desc = {};
    desc.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
    desc.Count = queryCount;
    if (FAILED(device->GetDevice()->CreateQueryHeap(&desc, IID_PPV_ARGS(&m_queryHeap))))
        LOG(Error, "GPUProfiler : failed to create timestamp query heap !");

    m_readback = std::make_shared<Buffer>(allocator, queryCount * sizeof(uint64_t), sizeof(uint64_t), BufferType::Copy, true);
    m_readback->Map(0, 0, (void**)&m_readbackData);

    uint64_t frequency = 1;
    queue->GetTimestampFrequency(&frequency);
    m_frequency = (double)frequency;
}

GPUProfiler::~GPUProfiler()
{
    m_readback->Unmap(0, 0);
    if (m_queryHeap)
        m_queryHeap->Release();
}

void GPUProfiler::BeginScope(ID3D12GraphicsCommandList* cmdList, const std::string& name)
{
    auto& names = m_scopeNames[m_frameIndex];
    if (names.size() >= MAX_SCOPES)
        return;

    cmdList->EndQuery(m_queryHeap, D3D12_QUERY_TYPE_TIMESTAMP, SlotBase() + (uint32_t)names.size() * 2);
    names.push_back(name);
}

void GPUProfiler::EndScope(ID3D12GraphicsCommandList* cmdList)
{
    auto& names = m_scopeNames[m_frameIndex];
    if (names.empty())
        return;

    cmdList->EndQuery(m_queryHeap, D3D12_QUERY_TYPE_TIMESTAMP, SlotBase() + (uint32_t)(names.size() - 1) * 2 + 1);
}

void GPUProfiler::Resolve(ID3D12GraphicsCommandList* cmdList)
{
    const uint32_t count = (uint32_t)m_scopeNames[m_frameIndex].size() * 2;
    if (count == 0)
        return;

    cmdList->ResolveQueryData(m_queryHeap, D3D12_QUERY_TYPE_TIMESTAMP, SlotBase(), count, m_readback->GetResource().Resource, SlotBase() * sizeof(uint64_t));
}

void GPUProfiler::ReadResults(uint64_t frameIndex)
{
    m_frameIndex = frameIndex;
    auto& names = m_scopeNames[m_frameIndex];
    if (names.empty())
        return;

    m_timings.clear();
    const uint64_t* data = m_readbackData + SlotBase();
    uint64_t first = UINT64_MAX;
    uint64_t last = 0;

    for (size_t i = 0; i < names.size(); i++)
    {
        const uint64_t begin = data[i * 2];
        const uint64_t end = data[i * 2 + 1];
        first = (std::min)(first, begin);
        last = (std::max)(last, end);
        m_timings.push_back({ names[i], Smooth(names[i], (end - begin) * 1000.0 / m_frequency) });
    }

    m_timings.push_back({ "Total", Smooth("Total", (last - first) * 1000.0 / m_frequency) });
    names.clear();
}

double GPUProfiler::Smooth(const std::string& name, double milliseconds)
{
    auto it = m_averages.find(name);
    if (it == m_averages.end())
        return m_averages[name] = milliseconds;

    it->second += (milliseconds - it->second) * SMOOTHING;
    return it->second;
}
