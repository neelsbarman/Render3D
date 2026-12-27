#pragma once

#include "RenderCore/Renderer/IRenderer.h"
#include "Renderer/OpenGL/OpenGLResources.h"

#include <deque>
#include <optional>

struct GLFWwindow;

namespace RenderCore {

class OpenGLRenderer : public IRenderer {
public:
    OpenGLRenderer() = default;
    ~OpenGLRenderer() override;

    void Initialize(Window& window, bool vsync) override;
    void Shutdown() override;

    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const std::vector<Vertex>& vertices) override;
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const std::vector<uint32_t>& indices) override;
    std::shared_ptr<Shader> CreateShader(const ShaderConfig& config) override;
    std::shared_ptr<Texture> CreateTexture(const Image& image, TextureUsage usage) override;
    std::shared_ptr<Framebuffer> CreateFramebuffer(const FramebufferSettings& settings) override;

    void BeginFrame() override;
    void EndFrame() override;
    void Present() override;

    void SetRenderTarget(const Framebuffer* framebuffer) override;
    void Clear(const glm::vec4& color) override;

    void SetRenderState(const RenderState& state) override;
    void SetFrameConstants(const FrameConstants& constants) override;
    void SetObjectConstants(const ObjectConstants& constants) override;
    void BindShader(const Shader& shader) override;
    void BindVertexBuffer(const VertexBuffer& buffer) override;
    void BindIndexBuffer(const IndexBuffer& buffer) override;
    void BindTexture(TextureSlot slot, const Texture& texture) override;
    void BindTexture(TextureSlot slot, const Framebuffer& framebuffer) override;

    void DrawIndexed(uint32_t indexCount) override;

    void CopyToWindow(const Framebuffer& framebuffer) override;
    void ResizeWindow(int width, int height) override;
    Image ReadPixels(const Framebuffer& framebuffer) override;

    std::vector<GpuFrameTime> CollectGpuFrameTimes(bool waitForAll) override;

    GraphicsApi GetApi() const override { return GraphicsApi::OpenGL; }
    const DeviceInfo& GetDeviceInfo() const override { return m_deviceInfo; }
    const ResourceTracker& GetResourceTracker() const override { return m_tracker; }
    uint64_t GetFrameIndex() const override { return m_frameIndex; }
    uint32_t GetDrawCallCount() const override { return m_drawCalls; }
    bool UsesZeroToOneDepth() const override { return false; }

private:
    // A pair of timestamps around the GPU work of one frame.
    struct TimerQuery {
        uint64_t frameIndex = 0;
        GLuint begin = 0;
        GLuint end = 0;
    };

    GLFWwindow* m_window = nullptr;
    int m_windowWidth = 0;
    int m_windowHeight = 0;

    DeviceInfo m_deviceInfo;
    ResourceTracker m_tracker;
    std::optional<OpenGLUniformBuffer> m_frameConstants;
    std::optional<OpenGLUniformBuffer> m_objectConstants;

    uint64_t m_frameIndex = 0;
    uint32_t m_drawCalls = 0;
    std::deque<TimerQuery> m_pendingQueries;
    std::vector<TimerQuery> m_freeQueries;
};

} // namespace RenderCore
