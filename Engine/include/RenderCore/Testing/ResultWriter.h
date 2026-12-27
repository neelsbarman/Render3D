#pragma once

#include "RenderCore/Core/Config.h"
#include "RenderCore/Profiling/Metrics.h"
#include "RenderCore/Renderer/IRenderer.h"
#include "RenderCore/Testing/FunctionalTests.h"

#include <optional>
#include <string>
#include <vector>

namespace RenderCore {

// Everything a test run produced. Parts that were not requested stay empty.
struct TestRunResult {
    bool completed = false;
    std::string errorMessage;
    double durationMs = 0.0;
    std::optional<DeviceInfo> device;
    std::optional<BenchmarkMetrics> metrics;
    std::vector<FrameSample> samples;
    std::vector<FunctionalTestResult> functionalTests;
    bool hasScreenshot = false;
};

// Writes result.json and, depending on what was run, environment.json, metrics.json and
// functional.json into the output directory. result.json follows
// QA/Contracts/test-result.schema.json.
void WriteResultFiles(const Config& config, const TestRunResult& result);

} // namespace RenderCore
