#include "RenderCore/Core/Application.h"

#include "RenderCore/Core/Logger.h"
#include "RenderCore/Renderer/RendererFactory.h"
#include "RenderCore/Scene/CameraController.h"
#include "RenderCore/Scene/SceneLoader.h"
#include "RenderCore/Testing/CaptureManager.h"
#include "RenderCore/Window/Input.h"

#include <algorithm>
#include <chrono>

namespace RenderCore {

Application::Application(const Config& config) : m_config(config) {
    WindowSettings settings;
    settings.title = "RenderCore - " + config.scene + " - " + ToString(config.api);
    settings.width = config.width;
    settings.height = config.height;
    settings.visible = !config.testMode;
    settings.api = config.api;
    m_window = std::make_unique<Window>(settings);

    m_renderer = CreateRenderer(config.api);
    m_renderer->Initialize(*m_window, config.vsync);

    m_assets = std::make_unique<AssetManager>(*m_renderer, config.resourceDirectory);
    m_scene = LoadScene(FindSceneFile(config.resourceDirectory / "scenes", config.scene), *m_assets,
                        config.objectCount);

    // Tests always render at the requested size, even if the window manager gave us a
    // smaller window because the screen is not large enough.
    const int width = config.testMode ? config.width : m_window->GetWidth();
    const int height = config.testMode ? config.height : m_window->GetHeight();
    m_sceneRenderer = std::make_unique<SceneRenderer>(*m_renderer, config.resourceDirectory / "shaders",
                                                      width, height);

    Logger::Info("Loaded " + m_scene->GetName() + " with " + std::to_string(m_scene->GetObjectCount()) +
                 " objects (" + m_renderer->GetResourceTracker().Describe() + ")");
}

void Application::Run() {
    using Clock = std::chrono::steady_clock;

    Input input(*m_window);
    CaptureManager capture(*m_renderer, std::filesystem::current_path());
    int screenshotCount = 0;

    Clock::time_point previousTime = Clock::now();
    Clock::time_point titleTime = previousTime;
    int framesSinceTitle = 0;

    while (!m_window->ShouldClose()) {
        m_window->PollEvents();
        input.Update();
        if (input.WasKeyPressed(Key::Escape)) {
            m_window->RequestClose();
        }

        HandleResize();

        const Clock::time_point now = Clock::now();
        // Limit the step so the scene does not jump after the window was dragged.
        const float deltaSeconds = std::min(std::chrono::duration<float>(now - previousTime).count(), 0.1f);
        previousTime = now;

        UpdateCameraFromInput(m_scene->GetCamera(), input, deltaSeconds);
        RenderFrame(deltaSeconds);
        PresentFrame();
        m_renderer->CollectGpuFrameTimes(false); // keeps the list of open queries short

        if (input.WasKeyPressed(Key::F12)) {
            capture.SaveScreenshot(GetOutput(), "screenshot-" + std::to_string(++screenshotCount) + ".png");
        }

        ++framesSinceTitle;
        const double titleAge = std::chrono::duration<double>(now - titleTime).count();
        if (titleAge >= 0.5) {
            const int fps = static_cast<int>(framesSinceTitle / titleAge + 0.5);
            m_window->SetTitle("RenderCore - " + m_config.scene + " - " + ToString(m_config.api) + " - " +
                               std::to_string(fps) + " FPS");
            titleTime = now;
            framesSinceTitle = 0;
        }
    }
}

void Application::HandleResize() {
    if (!m_window->ConsumeResize()) {
        return;
    }
    const int width = m_window->GetWidth();
    const int height = m_window->GetHeight();
    if (width == 0 || height == 0) {
        return; // minimized
    }
    m_renderer->ResizeWindow(width, height);
    m_sceneRenderer->Resize(width, height);
}

void Application::RenderFrame(float deltaSeconds) {
    m_scene->Update(deltaSeconds);

    m_renderer->BeginFrame();
    m_sceneRenderer->Render(*m_scene);
    m_renderer->EndFrame();
}

void Application::PresentFrame() {
    m_renderer->CopyToWindow(m_sceneRenderer->GetOutput());
    m_renderer->Present();
}

} // namespace RenderCore
