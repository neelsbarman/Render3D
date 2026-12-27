// Smallest possible RenderCore program: a window, a shader from a file and one triangle.

#include "RenderCore/Core/Config.h"
#include "RenderCore/Core/Logger.h"
#include "RenderCore/Renderer/RendererFactory.h"
#include "RenderCore/Window/Window.h"

using namespace RenderCore;

int main() {
    try {
        WindowSettings settings;
        settings.title = "RenderCore - Triangle";
        Window window(settings);

        const auto renderer = CreateRenderer(settings.api);
        renderer->Initialize(window, true);

        std::vector<Vertex> corners(3);
        corners[0].position = {-0.6f, -0.5f, 0.0f};
        corners[0].color = {1.0f, 0.2f, 0.2f, 1.0f};
        corners[1].position = {0.6f, -0.5f, 0.0f};
        corners[1].color = {0.2f, 1.0f, 0.2f, 1.0f};
        corners[2].position = {0.0f, 0.6f, 0.0f};
        corners[2].color = {0.2f, 0.4f, 1.0f, 1.0f};

        const auto vertices = renderer->CreateVertexBuffer(corners);
        const auto indices = renderer->CreateIndexBuffer({0, 1, 2});
        const auto shader = renderer->CreateShader({GetExecutableDirectory() / "shaders", "triangle"});

        while (!window.ShouldClose()) {
            window.PollEvents();
            if (window.ConsumeResize() && window.GetWidth() > 0 && window.GetHeight() > 0) {
                renderer->ResizeWindow(window.GetWidth(), window.GetHeight());
            }

            renderer->BeginFrame();
            renderer->SetRenderTarget(nullptr);
            renderer->Clear({0.08f, 0.09f, 0.12f, 1.0f});
            renderer->SetRenderState({.depthTest = false});
            renderer->BindShader(*shader);
            renderer->BindVertexBuffer(*vertices);
            renderer->BindIndexBuffer(*indices);
            renderer->DrawIndexed(indices->GetIndexCount());
            renderer->EndFrame();
            renderer->Present();
            renderer->CollectGpuFrameTimes(false);
        }
        return 0;
    } catch (const std::exception& error) {
        Logger::Error(error.what());
        return 1;
    }
}
