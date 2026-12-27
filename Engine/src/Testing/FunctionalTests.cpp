#include "RenderCore/Testing/FunctionalTests.h"

#include "RenderCore/Assets/AssetManager.h"
#include "RenderCore/Core/Logger.h"
#include "RenderCore/Renderer/RendererFactory.h"
#include "RenderCore/Renderer/SceneRenderer.h"
#include "RenderCore/Scene/SceneLoader.h"
#include "RenderCore/Window/Window.h"

#include <chrono>
#include <functional>
#include <stdexcept>

namespace RenderCore {

namespace {

void Require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// Renders one frame of the scene off-screen and returns the image.
Image RenderSceneOnce(IRenderer& renderer, const Config& config, const std::string& sceneName, int width, int height) {
    AssetManager assets(renderer, config.resourceDirectory);
    const auto scene = LoadScene(FindSceneFile(config.resourceDirectory / "scenes", sceneName), assets);
    SceneRenderer sceneRenderer(renderer, config.resourceDirectory / "shaders", width, height);

    renderer.BeginFrame();
    sceneRenderer.Render(*scene);
    renderer.EndFrame();
    return renderer.ReadPixels(sceneRenderer.GetOutput());
}

bool PixelsEqual(const Image& image, int x1, int y1, int x2, int y2) {
    const size_t first = (static_cast<size_t>(y1) * image.width + x1) * 4;
    const size_t second = (static_cast<size_t>(y2) * image.width + x2) * 4;
    return std::equal(&image.pixels[first], &image.pixels[first] + 4, &image.pixels[second]);
}

class FunctionalTestRunner {
public:
    explicit FunctionalTestRunner(const Config& config) : m_config(config) {}

    std::vector<FunctionalTestResult> RunAll() {
        Run("CreateWindow", [this] { OpenTestWindow(); });
        Run("InitializeRenderer", [this] { InitializeRenderer(); });
        Run("LoadShader", [this] { LoadShader(); });
        Run("CreateBuffers", [this] { CreateBuffers(); });
        Run("LoadTexture", [this] { LoadTexture(); });
        Run("RenderCube", [this] { RenderCube(); });
        Run("LoadModel", [this] { LoadModel(); });
        Run("ResizeWindow", [this] { ResizeWindow(); });
        Run("RepeatedCreateDestroy", [this] { RepeatedCreateDestroy(); });
        Run("ShutdownEngine", [this] { ShutdownEngine(); });
        return m_results;
    }

private:
    void Run(const std::string& name, const std::function<void()>& test) {
        FunctionalTestResult result;
        result.name = name;

        const auto start = std::chrono::steady_clock::now();
        try {
            test();
            result.passed = true;
        } catch (const std::exception& error) {
            result.errorMessage = error.what();
        }
        result.durationMs =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();

        Logger::Info("[" + std::string(result.passed ? "PASS" : "FAIL") + "] " + name +
                     (result.passed ? "" : ": " + result.errorMessage));
        m_results.push_back(result);
    }

    IRenderer& Renderer() {
        Require(m_rendererReady, "The renderer is not available");
        return *m_renderer;
    }

    void OpenTestWindow() {
        WindowSettings settings;
        settings.width = 640;
        settings.height = 360;
        settings.visible = false;
        settings.api = m_config.api;
        m_window = std::make_unique<Window>(settings);
        Require(m_window->GetWidth() > 0 && m_window->GetHeight() > 0, "The window has no drawable area");
    }

    void InitializeRenderer() {
        Require(m_window != nullptr, "The window is not available");
        m_renderer = CreateRenderer(m_config.api);
        m_renderer->Initialize(*m_window, false);
        m_rendererReady = true;
        m_initialResources = m_renderer->GetResourceTracker().GetTotalCount();
    }

    void LoadShader() {
        const auto shader = Renderer().CreateShader({m_config.resourceDirectory / "shaders", "basic"});
        Require(shader != nullptr, "No shader was created");
    }

    void CreateBuffers() {
        const auto vertices = Renderer().CreateVertexBuffer(std::vector<Vertex>(3));
        const auto indices = Renderer().CreateIndexBuffer({0, 1, 2});
        Require(vertices->GetVertexCount() == 3, "The vertex buffer has the wrong size");
        Require(indices->GetIndexCount() == 3, "The index buffer has the wrong size");
        Require(Renderer().GetResourceTracker().GetCount(ResourceType::Buffer) >= 2, "The buffers are not tracked");
    }

    void LoadTexture() {
        AssetManager assets(Renderer(), m_config.resourceDirectory);
        const auto texture = assets.GetTexture("crate_albedo.png", TextureUsage::Color);
        Require(texture->GetWidth() > 0 && texture->GetHeight() > 0, "The texture is empty");
    }

    void RenderCube() {
        const Image image = RenderSceneOnce(Renderer(), m_config, "CubeScene", 320, 180);
        // One draw for each cube scene object plus the tone mapping pass.
        Require(m_renderer->GetDrawCallCount() >= 2, "No draw calls were submitted");
        Require(!PixelsEqual(image, 160, 90, 2, 2), "The cube is not visible in the center of the image");
    }

    void LoadModel() {
        AssetManager assets(Renderer(), m_config.resourceDirectory);
        const auto& model = assets.GetModel("pawn.obj");
        Require(!model.empty(), "The model has no meshes");
        for (const MeshInstance& part : model) {
            Require(part.mesh->indexBuffer->GetIndexCount() > 0, "A mesh of the model is empty");
        }
    }

    void ResizeWindow() {
        m_window->SetSize(500, 300);
        m_window->PollEvents();
        Require(m_window->ConsumeResize(), "No resize event was received");
        Require(m_window->GetWidth() == 500 && m_window->GetHeight() == 300, "The window has the wrong size");
        Renderer().ResizeWindow(m_window->GetWidth(), m_window->GetHeight());

        const Image image = RenderSceneOnce(Renderer(), m_config, "CubeScene", 500, 300);
        Require(image.width == 500 && image.height == 300, "The image has the wrong size after resizing");
        m_renderer->Present();
    }

    // A single leaked object is easy to miss, fifty of them are not.
    void RepeatedCreateDestroy() {
        const uint64_t bytesBefore = Renderer().GetResourceTracker().GetTotalBytes();
        for (int i = 0; i < 50; ++i) {
            const auto vertices = m_renderer->CreateVertexBuffer(std::vector<Vertex>(1000));
            const auto indices = m_renderer->CreateIndexBuffer(std::vector<uint32_t>(3000, 0));
            const auto texture =
                m_renderer->CreateTexture(Image{64, 64, std::vector<uint8_t>(64 * 64 * 4)}, TextureUsage::Color);
            const auto framebuffer = m_renderer->CreateFramebuffer({256, 256, ColorFormat::RGBA16F, true});
        }
        RequireNoLeaks();
        Require(m_renderer->GetResourceTracker().GetTotalBytes() == bytesBefore, "GPU memory was not released");
    }

    void ShutdownEngine() {
        Require(m_rendererReady, "The renderer is not available");
        RequireNoLeaks();
        m_renderer->Shutdown();
        Require(m_renderer->GetResourceTracker().GetTotalCount() == 0, "Resources were not released: " +
                m_renderer->GetResourceTracker().Describe());
        m_rendererReady = false;
        m_renderer.reset();
        m_window.reset();
    }

    void RequireNoLeaks() {
        const ResourceTracker& tracker = m_renderer->GetResourceTracker();
        Require(tracker.GetTotalCount() == m_initialResources, "GPU resources leaked: " + tracker.Describe());
    }

    Config m_config;
    std::unique_ptr<Window> m_window;
    std::unique_ptr<IRenderer> m_renderer;
    bool m_rendererReady = false;
    int m_initialResources = 0;
    std::vector<FunctionalTestResult> m_results;
};

} // namespace

std::vector<FunctionalTestResult> RunFunctionalTests(const Config& config) {
    return FunctionalTestRunner(config).RunAll();
}

} // namespace RenderCore
