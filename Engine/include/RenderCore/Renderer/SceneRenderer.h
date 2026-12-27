#pragma once

#include "RenderCore/Renderer/IRenderer.h"
#include "RenderCore/Renderer/RenderCommand.h"
#include "RenderCore/Scene/Scene.h"

#include <filesystem>
#include <memory>
#include <vector>

namespace RenderCore {

// Draws a scene in two passes:
//   1. the lit scene into an HDR framebuffer
//   2. a full-screen tone mapping pass into an RGBA8 framebuffer
// The second framebuffer is what the user sees and what screenshots are taken from.
class SceneRenderer {
public:
    SceneRenderer(IRenderer& renderer, const std::filesystem::path& shaderDirectory, int width, int height);

    void Resize(int width, int height);

    // Must be called between BeginFrame and EndFrame.
    void Render(const Scene& scene);

    const Framebuffer& GetOutput() const { return *m_outputFramebuffer; }

    // Visible objects, opaque front to back followed by transparent back to front.
    static std::vector<RenderCommand> BuildCommands(const Scene& scene, const glm::mat4& viewProjection);

private:
    void DrawScene(const Scene& scene);
    void DrawObject(const RenderCommand& command);
    void DrawToneMapping();

    IRenderer& m_renderer;
    std::shared_ptr<Shader> m_toneMapShader;
    std::shared_ptr<Texture> m_whiteTexture;
    std::shared_ptr<VertexBuffer> m_fullscreenVertices;
    std::shared_ptr<IndexBuffer> m_fullscreenIndices;
    std::shared_ptr<Framebuffer> m_sceneFramebuffer;
    std::shared_ptr<Framebuffer> m_outputFramebuffer;
};

} // namespace RenderCore
