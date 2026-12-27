#include "RenderCore/Profiling/Profiler.h"

#include "RenderCore/Renderer/IRenderer.h"

namespace RenderCore {

namespace {

double ToMilliseconds(std::chrono::steady_clock::duration duration) {
    return std::chrono::duration<double, std::milli>(duration).count();
}

} // namespace

void Profiler::BeginFrame() {
    m_frameStart = Clock::now();
}

void Profiler::EndCpuWork() {
    m_cpuWorkEnd = Clock::now();
}

void Profiler::EndFrame(uint64_t frameIndex, uint32_t drawCalls) {
    FrameSample sample;
    sample.frameIndex = frameIndex;
    sample.frameTimeMs = ToMilliseconds(Clock::now() - m_frameStart);
    sample.cpuTimeMs = ToMilliseconds(m_cpuWorkEnd - m_frameStart);
    sample.drawCalls = drawCalls;
    m_samples.push_back(sample);
}

void Profiler::AddGpuTimes(const std::vector<GpuFrameTime>& times) {
    if (m_samples.empty()) {
        return;
    }
    // Frames are recorded without gaps, so the index gives the position directly.
    const uint64_t firstFrame = m_samples.front().frameIndex;
    for (const GpuFrameTime& time : times) {
        if (time.frameIndex >= firstFrame && time.frameIndex - firstFrame < m_samples.size()) {
            m_samples[time.frameIndex - firstFrame].gpuTimeMs = time.milliseconds;
        }
    }
}

} // namespace RenderCore
