// A rotating textured cube that is built in code instead of being loaded from a scene file.

#include "RenderCore/Assets/AssetManager.h"
#include "RenderCore/Core/Config.h"
#include "RenderCore/Core/Logger.h"
#include "RenderCore/Renderer/RendererFactory.h"
#include "RenderCore/Renderer/SceneRenderer.h"
#include "RenderCore/Window/Window.h"

using namespace RenderCore;

int main() {
    try {
        WindowSettings settings;
        settings.title = "RenderCore - Textured cube";
        Window window(settings);

        const auto renderer = CreateRenderer(settings.api);
        renderer->Initialize(window, true);

        const std::filesystem::path resources = GetExecutableDirectory();
        AssetManager assets(*renderer, resources);
        SceneRenderer sceneRenderer(*renderer, resources / "shaders", window.GetWidth(), window.GetHeight());

        const auto material = std::make_shared<Material>();
        material->shader = assets.GetShader("basic");
        material->albedoTexture = assets.GetTexture("crate_albedo.png", TextureUsage::Color);

        Scene scene("TexturedCube");
        scene.GetCamera().SetPosition({2.0f, 1.5f, 3.0f});
        scene.GetCamera().LookAt({0.0f, 0.0f, 0.0f});
        Light sun;
        sun.direction = {-0.5f, -1.0f, -0.7f};
        sun.intensity = 3.0f;
        scene.AddLight(sun);

        Entity& cube = scene.GetRoot().AddChild("cube");
        cube.AddMesh(assets.GetPrimitive("cube"), material);
        cube.SetRotationSpeed({20.0f, 45.0f, 0.0f});

        while (!window.ShouldClose()) {
            window.PollEvents();
            if (window.ConsumeResize() && window.GetWidth() > 0 && window.GetHeight() > 0) {
                renderer->ResizeWindow(window.GetWidth(), window.GetHeight());
                sceneRenderer.Resize(window.GetWidth(), window.GetHeight());
            }

            scene.Update(1.0f / 60.0f);

            renderer->BeginFrame();
            sceneRenderer.Render(scene);
            renderer->EndFrame();
            renderer->CopyToWindow(sceneRenderer.GetOutput());
            renderer->Present();
            renderer->CollectGpuFrameTimes(false);
        }
        return 0;
    } catch (const std::exception& error) {
        Logger::Error(error.what());
        return 1;
    }
}
