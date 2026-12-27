#include "RenderCore/Profiling/Metrics.h"
#include "RenderCore/Profiling/Profiler.h"
#include "RenderCore/Renderer/IRenderer.h"

#include <gtest/gtest.h>

using namespace RenderCore;

namespace {

FrameSample CreateSample(double frameTimeMs, std::optional<double> gpuTimeMs = std::nullopt) {
    FrameSample sample;
    sample.frameTimeMs = frameTimeMs;
    sample.cpuTimeMs = frameTimeMs / 2;
    sample.gpuTimeMs = gpuTimeMs;
    sample.drawCalls = 7;
    return sample;
}

} // namespace

TEST(MetricsTests, PercentileUsesNearestRank) {
    std::vector<double> values;
    for (int i = 100; i >= 1; --i) {
        values.push_back(i);
    }
    EXPECT_DOUBLE_EQ(CalculatePercentile(values, 95.0), 95.0);
    EXPECT_DOUBLE_EQ(CalculatePercentile(values, 100.0), 100.0);
    EXPECT_DOUBLE_EQ(CalculatePercentile({3.0}, 95.0), 3.0);
    EXPECT_THROW(CalculatePercentile({}, 95.0), std::invalid_argument);
}

TEST(MetricsTests, FpsIsTotalFramesDividedByTotalTime) {
    // 10 ms + 30 ms = 2 frames in 40 ms = 50 FPS (averaging 100 and 33.3 FPS would be wrong)
    const BenchmarkMetrics metrics = CalculateMetrics({CreateSample(10.0), CreateSample(30.0)});

    EXPECT_DOUBLE_EQ(metrics.averageFps, 50.0);
    EXPECT_DOUBLE_EQ(metrics.averageFrameTimeMs, 20.0);
    EXPECT_DOUBLE_EQ(metrics.cpuFrameTimeMs, 10.0);
    EXPECT_EQ(metrics.drawCalls, 7u);
    EXPECT_FALSE(metrics.gpuFrameTimeMs.has_value());
}

TEST(MetricsTests, GpuAverageIgnoresFramesWithoutTiming) {
    const BenchmarkMetrics metrics = CalculateMetrics({CreateSample(10, 4.0), CreateSample(10), CreateSample(10, 6.0)});
    ASSERT_TRUE(metrics.gpuFrameTimeMs.has_value());
    EXPECT_DOUBLE_EQ(*metrics.gpuFrameTimeMs, 5.0);
}

TEST(MetricsTests, RejectsEmptyInput) {
    EXPECT_THROW(CalculateMetrics({}), std::invalid_argument);
}

TEST(ProfilerTests, AssignsGpuTimesToTheRightFrame) {
    Profiler profiler;
    for (uint64_t frame = 101; frame <= 103; ++frame) {
        profiler.BeginFrame();
        profiler.EndCpuWork();
        profiler.EndFrame(frame, 1);
    }
    // Frame 100 belongs to the warm-up and frame 104 was never recorded.
    profiler.AddGpuTimes({{100, 9.0}, {102, 2.5}, {104, 9.0}});

    const auto& samples = profiler.GetSamples();
    ASSERT_EQ(samples.size(), 3u);
    EXPECT_FALSE(samples[0].gpuTimeMs.has_value());
    EXPECT_DOUBLE_EQ(samples[1].gpuTimeMs.value(), 2.5);
    EXPECT_FALSE(samples[2].gpuTimeMs.has_value());
}
