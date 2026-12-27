#include "RenderCore/Testing/TestMode.h"

#include "RenderCore/Core/Application.h"
#include "RenderCore/Core/Logger.h"
#include "RenderCore/Profiling/Profiler.h"
#include "RenderCore/Renderer/RendererFactory.h"
#include "RenderCore/Testing/CaptureManager.h"

#include <chrono>

namespace RenderCore {

namespace {

// The scene always advances by the same amount per frame, no matter how fast the machine
// is. Frame N therefore shows exactly the same picture on every run.
constexpr float kFixedTimeStep = 1.0f / 60.0f;

} // namespace

TestMode::TestMode(const Config& config) : m_config(config) {
    m_config.vsync = false; // otherwise we would measure the display refresh rate
}

int TestMode::Run() {
    std::filesystem::create_directories(m_config.outputDirectory);
    Logger::OpenFile(m_config.outputDirectory / "engine.log");
    Logger::Info("RenderCore " RENDERCORE_VERSION " test mode, " + ToString(m_config.api) + ", scene " +
                 m_config.scene + ", " + std::to_string(m_config.width) + "x" + std::to_string(m_config.height));

    const auto start = std::chrono::steady_clock::now();
    try {
        // The functional tests create their own renderer, so read the device information first.
        if (m_config.probe || m_config.functionalTests) {
            Probe();
        }
        if (m_config.functionalTests) {
            m_result.functionalTests = RunFunctionalTests(m_config);
        }
        if (m_config.capture || m_config.benchmark) {
            RenderScene();
        }
        m_result.completed = true;
    } catch (const std::exception& error) {
        m_result.errorMessage = error.what();
        Logger::Error(error.what());
    }
    m_result.durationMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();

    WriteResultFiles(m_config, m_result);
    Logger::Info(m_result.completed ? "Test mode completed" : "Test mode failed");
    Logger::CloseFile();
    return m_result.completed ? 0 : 1;
}

void TestMode::Probe() {
    WindowSettings settings;
    settings.visible = false;
    settings.api = m_config.api;
    Window window(settings);

    const std::unique_ptr<IRenderer> renderer = CreateRenderer(m_config.api);
    renderer->Initialize(window, false);
    m_result.device = renderer->GetDeviceInfo();
}

void TestMode::RenderScene() {
    Application application(m_config);
    m_result.device = application.GetRenderer().GetDeviceInfo();

    // Capture first: the benchmark moves the scene forward.
    if (m_config.capture) {
        CaptureScreenshot(application);
    }
    if (m_config.benchmark) {
        RunBenchmark(application);
    }
}

void TestMode::CaptureScreenshot(Application& application) {
    for (int frame = 0; frame <= m_config.captureFrame; ++frame) {
        application.RenderFrame(kFixedTimeStep);
        application.PresentFrame();
    }

    CaptureManager capture(application.GetRenderer(), m_config.outputDirectory);
    capture.SaveScreenshot(application.GetOutput(), "actual.png");
    m_result.hasScreenshot = true;
}

void TestMode::RunBenchmark(Application& application) {
    IRenderer& renderer = application.GetRenderer();

    // The first frames are slower because drivers compile shaders and move memory lazily.
    Logger::Info("Warming up for " + std::to_string(m_config.warmupFrames) + " frames");
    for (int frame = 0; frame < m_config.warmupFrames; ++frame) {
        application.RenderFrame(kFixedTimeStep);
        application.PresentFrame();
    }

    Logger::Info("Measuring " + std::to_string(m_config.benchmarkFrames) + " frames");
    Profiler profiler;
    for (int frame = 0; frame < m_config.benchmarkFrames; ++frame) {
        profiler.BeginFrame();
        application.RenderFrame(kFixedTimeStep);
        profiler.EndCpuWork();
        application.PresentFrame();
        profiler.EndFrame(renderer.GetFrameIndex(), renderer.GetDrawCallCount());
        profiler.AddGpuTimes(renderer.CollectGpuFrameTimes(false));
    }
    profiler.AddGpuTimes(renderer.CollectGpuFrameTimes(true));

    m_result.samples = profiler.GetSamples();
    m_result.metrics = CalculateMetrics(m_result.samples);
    m_result.metrics->objectCount = application.GetScene().GetObjectCount();
    m_result.metrics->memoryBytes = renderer.GetResourceTracker().GetTotalBytes();

    Logger::Info("Average frame time " + std::to_string(m_result.metrics->averageFrameTimeMs) + " ms, " +
                 std::to_string(m_result.metrics->drawCalls) + " draw calls");
}

} // namespace RenderCore
