#pragma once

#include "RenderCore/Core/Config.h"
#include "RenderCore/Testing/ResultWriter.h"

namespace RenderCore {

class Application;

// Runs the engine without a user: fixed time steps, no visible window, results in files.
class TestMode {
public:
    explicit TestMode(const Config& config);

    // Returns the process exit code: 0 if everything that was requested could be executed.
    // Failed functional checks do not change it, they are reported in the result files.
    int Run();

private:
    void Probe();
    void RenderScene();
    void CaptureScreenshot(Application& application);
    void RunBenchmark(Application& application);

    Config m_config;
    TestRunResult m_result;
};

} // namespace RenderCore
