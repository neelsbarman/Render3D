#pragma once

#include "RenderCore/Profiling/Metrics.h"

#include <chrono>
#include <cstdint>
#include <vector>

namespace RenderCore {

struct GpuFrameTime;

// Records one FrameSample per frame.
class Profiler {
public:
    void BeginFrame();

    // Call after the last draw was submitted and before presenting.
    void EndCpuWork();

    void EndFrame(uint64_t frameIndex, uint32_t drawCalls);

    // Attaches GPU timings to the frames they belong to. Timings of frames that were not
    // recorded (warm-up) are ignored.
    void AddGpuTimes(const std::vector<GpuFrameTime>& times);

    void Reset() { m_samples.clear(); }
    const std::vector<FrameSample>& GetSamples() const { return m_samples; }

private:
    using Clock = std::chrono::steady_clock;

    Clock::time_point m_frameStart;
    Clock::time_point m_cpuWorkEnd;
    std::vector<FrameSample> m_samples;
};

} // namespace RenderCore
