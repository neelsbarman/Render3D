#pragma once

#include "RenderCore/Assets/AssetManager.h"
#include "RenderCore/Core/Config.h"
#include "RenderCore/Renderer/IRenderer.h"
#include "RenderCore/Renderer/SceneRenderer.h"
#include "RenderCore/Scene/Scene.h"
#include "RenderCore/Window/Window.h"

#include <memory>

namespace RenderCore {

// Owns the window, the renderer and the loaded scene.
class Application {
public:
    // Creates the window and renderer and loads the scene. Throws if any step fails.
    explicit Application(const Config& config);

    // Interactive mode: runs until the window is closed.
    void Run();

    // Updates the scene and submits all draws of one frame.
    void RenderFrame(float deltaSeconds);

    // Copies the image to the window and shows it.
    void PresentFrame();

    IRenderer& GetRenderer() { return *m_renderer; }
    Scene& GetScene() { return *m_scene; }
    const Framebuffer& GetOutput() const { return m_sceneRenderer->GetOutput(); }

private:
    void HandleResize();

    Config m_config;

    // Members are destroyed from the last to the first, so all GPU resources are
    // released before the renderer, and the renderer before the window.
    std::unique_ptr<Window> m_window;
    std::unique_ptr<IRenderer> m_renderer;
    std::unique_ptr<AssetManager> m_assets;
    std::unique_ptr<Scene> m_scene;
    std::unique_ptr<SceneRenderer> m_sceneRenderer;
};

} // namespace RenderCore
