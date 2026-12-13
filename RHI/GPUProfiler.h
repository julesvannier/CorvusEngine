#pragma once
#include <Core.h>
#include <unordered_map>

#include "Allocator.h"
#include "Buffer.h"
#include "Device.h"
#include "SwapChain.h"

struct GPUTiming
{
    std::string Name;
    double Milliseconds;
};

class GPUProfiler
{
public:
    GPUProfiler(std::shared_ptr<Device> device, std::shared_ptr<Allocator> allocator, ID3D12CommandQueue* queue);
    ~GPUProfiler();

    void BeginScope(ID3D12GraphicsCommandList* cmdList, const std::string& name);
    void EndScope(ID3D12GraphicsCommandList* cmdList);
    void Resolve(ID3D12GraphicsCommandList* cmdList);
    void ReadResults(uint64_t frameIndex);

    const std::vector<GPUTiming>& GetTimings() const { return m_timings; }

private:
    static constexpr uint32_t MAX_SCOPES = 64;
    static constexpr double SMOOTHING = 0.05;

    uint32_t SlotBase() const { return (uint32_t)m_frameIndex * MAX_SCOPES * 2; }
    double Smooth(const std::string& name, double milliseconds);

    ID3D12QueryHeap* m_queryHeap = nullptr;
    std::shared_ptr<Buffer> m_readback;
    uint64_t* m_readbackData = nullptr;
    double m_frequency = 1.0;
    uint64_t m_frameIndex = 0;
    std::vector<std::string> m_scopeNames[FRAMES_IN_FLIGHT];
    std::vector<GPUTiming> m_timings;
    std::unordered_map<std::string, double> m_averages;
};
