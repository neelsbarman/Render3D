#include "RenderCore/Profiling/Metrics.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace RenderCore {

double CalculatePercentile(std::vector<double> values, double percent) {
    if (values.empty()) {
        throw std::invalid_argument("Cannot calculate a percentile without values");
    }
    std::sort(values.begin(), values.end());
    const double rank = std::ceil(percent / 100.0 * static_cast<double>(values.size()));
    const size_t index = static_cast<size_t>(std::max(rank, 1.0)) - 1;
    return values[std::min(index, values.size() - 1)];
}

BenchmarkMetrics CalculateMetrics(const std::vector<FrameSample>& samples) {
    if (samples.empty()) {
        throw std::invalid_argument("Cannot calculate metrics without frames");
    }

    std::vector<double> frameTimes;
    double frameTimeSum = 0.0;
    double cpuTimeSum = 0.0;
    double gpuTimeSum = 0.0;
    int gpuTimeCount = 0;

    for (const FrameSample& sample : samples) {
        frameTimes.push_back(sample.frameTimeMs);
        frameTimeSum += sample.frameTimeMs;
        cpuTimeSum += sample.cpuTimeMs;
        if (sample.gpuTimeMs) {
            gpuTimeSum += *sample.gpuTimeMs;
            ++gpuTimeCount;
        }
    }

    const double count = static_cast<double>(samples.size());
    BenchmarkMetrics metrics;
    metrics.frameCount = static_cast<int>(samples.size());
    metrics.averageFrameTimeMs = frameTimeSum / count;
    // Total frames divided by total time. Averaging the FPS of each frame would give
    // short frames too much weight.
    metrics.averageFps = frameTimeSum > 0.0 ? 1000.0 * count / frameTimeSum : 0.0;
    metrics.p95FrameTimeMs = CalculatePercentile(frameTimes, 95.0);
    metrics.cpuFrameTimeMs = cpuTimeSum / count;
    if (gpuTimeCount > 0) {
        metrics.gpuFrameTimeMs = gpuTimeSum / gpuTimeCount;
    }
    metrics.drawCalls = samples.back().drawCalls;
    return metrics;
}

} // namespace RenderCore
