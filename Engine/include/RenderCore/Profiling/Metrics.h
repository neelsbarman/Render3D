#pragma once

#include <cstdint>
#include <optional>
#include <vector>

namespace RenderCore {

// Measurements of a single frame.
struct FrameSample {
    uint64_t frameIndex = 0;
    double frameTimeMs = 0.0;          // start of this frame to the end of its present
    double cpuTimeMs = 0.0;            // updating the scene and submitting the draws
    std::optional<double> gpuTimeMs;   // arrives a few frames later
    uint32_t drawCalls = 0;
};

// Summary of a benchmark.
struct BenchmarkMetrics {
    int frameCount = 0;
    double averageFps = 0.0;
    double averageFrameTimeMs = 0.0;
    double p95FrameTimeMs = 0.0;
    double cpuFrameTimeMs = 0.0;
    std::optional<double> gpuFrameTimeMs; // empty if the driver returned no timings
    uint32_t drawCalls = 0;
    int objectCount = 0;
    uint64_t memoryBytes = 0;
};

// Value below which the given percentage of the samples fall (nearest-rank method).
double CalculatePercentile(std::vector<double> values, double percent);

// Fills in everything except objectCount and memoryBytes. Throws if there are no samples.
BenchmarkMetrics CalculateMetrics(const std::vector<FrameSample>& samples);

} // namespace RenderCore
